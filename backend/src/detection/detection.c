/* Moteur de detection.
 *
 * Regle 1 : brute force SSH  -> N echecs d'auth d'une meme IP dans une fenetre.
 * Regle 2 : port scan        -> N cibles (host:port) DISTINCTES sondees par une
 *           meme IP dans une fenetre (balayage de ports).
 * Regle 3 : correlation      -> un port scan PUIS un brute force depuis la meme
 *           IP, rapproches dans le temps = une chaine d'attaque (le pirate
 *           repere les ports, puis force l'acces). Scoree plus haut.
 *
 * Chaque regle compte dans une fenetre glissante, par IP (event->actor). Le
 * temps vient toujours de event->timestamp_ms, jamais de l'horloge systeme :
 * le moteur peut ainsi rejouer de vieux logs de facon deterministe.
 */
#include "siem/detection.h"

#include <stdlib.h>
#include <string.h>

/* Brute force SSH */
#define BF_WINDOW_MS 30000 /* 30 s */
#define BF_THRESHOLD 5     /* 5 echecs -> alerte */
#define BF_MAX 16          /* echecs gardes par IP (> seuil) */

/* Port scan */
#define PS_WINDOW_MS 10000 /* 10 s */
#define PS_THRESHOLD 10    /* 10 ports distincts -> alerte */
#define PS_MAX 16          /* cibles gardees par IP (>= seuil) */

/* Correlation : delai max entre l'alerte port scan et le brute force */
#define CORR_WINDOW_MS 120000 /* 2 min */

#define MAX_TRACKED_IPS 256 /* IP suivies en parallele */

/* Ce qu'on retient pour une IP. */
struct ip_tracker {
    char actor[EVENT_FIELD_MAX];

    /* brute force : horodatage + id des echecs d'auth */
    int64_t fail_times[BF_MAX];
    int64_t fail_ids[BF_MAX];
    size_t fail_count;

    /* port scan : cibles DISTINCTES sondees (+ horodatage + id) */
    int64_t scan_times[PS_MAX];
    int64_t scan_ids[PS_MAX];
    char scan_targets[PS_MAX][EVENT_FIELD_MAX];
    size_t scan_count;

    /* correlation : trace de la derniere alerte port scan de cette IP */
    int64_t last_scan_alert_ms; /* 0 = aucune alerte scan recente */
    int64_t scan_alert_ids[ALERT_EVENTS_MAX];
    size_t scan_alert_count;
};

struct detection_engine {
    detection_alert_cb on_alert;
    void *ctx;
    struct ip_tracker ips[MAX_TRACKED_IPS];
    size_t ip_count;
    int64_t next_chain_id; /* identifiant de chaine, toujours > 0 */
};

/* Copie bornee avec '\0' garanti (sans strcpy, non borne). */
static void copy_str(char *dst, size_t dstsize, const char *src) {
    size_t i = 0;
    for (; i + 1 < dstsize && src[i] != '\0'; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

/* Retrouve le suivi d'une IP, ou en cree un. NULL si la table est pleine. */
static struct ip_tracker *tracker_for(detection_engine_t *engine, const char *ip) {
    for (size_t i = 0; i < engine->ip_count; i++) {
        if (strcmp(engine->ips[i].actor, ip) == 0)
            return &engine->ips[i];
    }
    if (engine->ip_count >= MAX_TRACKED_IPS)
        return NULL;
    struct ip_tracker *t = &engine->ips[engine->ip_count++];
    /* le slot est deja a zero (calloc de l'engine), on pose juste l'IP */
    copy_str(t->actor, sizeof(t->actor), ip);
    return t;
}

/* Construit et emet une alerte depuis une liste d'event_ids. */
static void raise_alert(detection_engine_t *engine, const char *rule, event_severity_t severity,
                        double confidence, const int64_t *ids, size_t count, int64_t ts_ms,
                        int64_t chain_id) {
    alert_t a = {0};
    copy_str(a.rule, sizeof(a.rule), rule);
    a.timestamp_ms = ts_ms;
    a.severity = severity;
    a.confidence = confidence;

    size_t m = count > ALERT_EVENTS_MAX ? ALERT_EVENTS_MAX : count;
    for (size_t i = 0; i < m; i++)
        a.event_ids[i] = ids[i];
    a.event_count = m;
    a.chain_id = chain_id;

    if (engine->on_alert != NULL)
        engine->on_alert(&a, engine->ctx);
}

/* Si un port scan a alerte peu avant ce brute force, emet la chaine d'attaque. */
static void maybe_chain(detection_engine_t *engine, struct ip_tracker *t, int64_t ts_ms) {
    if (t->last_scan_alert_ms == 0 || ts_ms - t->last_scan_alert_ms > CORR_WINDOW_MS)
        return;

    /* event_ids de la chaine = phase 1 (scan) puis phase 2 (brute force) */
    int64_t ids[ALERT_EVENTS_MAX];
    size_t n = 0;
    for (size_t i = 0; i < t->scan_alert_count && n < ALERT_EVENTS_MAX; i++)
        ids[n++] = t->scan_alert_ids[i];
    for (size_t i = 0; i < t->fail_count && n < ALERT_EVENTS_MAX; i++)
        ids[n++] = t->fail_ids[i];

    raise_alert(engine, "attack_chain", SEVERITY_HIGH, 0.95, ids, n, ts_ms,
                engine->next_chain_id++);
    t->last_scan_alert_ms = 0; /* chaine consommee */
}

/* --- Regle 1 : brute force SSH --- */
static void rule_bruteforce(detection_engine_t *engine, struct ip_tracker *t,
                            const event_t *event) {
    int64_t cutoff = event->timestamp_ms - BF_WINDOW_MS;

    size_t keep = 0;
    while (keep < t->fail_count && t->fail_times[keep] < cutoff)
        keep++;
    for (size_t i = keep; i < t->fail_count; i++) {
        t->fail_times[i - keep] = t->fail_times[i];
        t->fail_ids[i - keep] = t->fail_ids[i];
    }
    t->fail_count -= keep;

    if (t->fail_count < BF_MAX) {
        t->fail_times[t->fail_count] = event->timestamp_ms;
        t->fail_ids[t->fail_count] = event->id;
        t->fail_count++;
    }

    if (t->fail_count >= BF_THRESHOLD) {
        raise_alert(engine, "ssh_bruteforce", SEVERITY_HIGH, 0.9, t->fail_ids, t->fail_count,
                    event->timestamp_ms, 0);
        maybe_chain(engine, t, event->timestamp_ms); /* scan -> brute force ? */
        t->fail_count = 0;                           /* on repart a zero pour cette IP */
    }
}

/* --- Regle 2 : port scan (cibles distinctes) --- */
static void rule_portscan(detection_engine_t *engine, struct ip_tracker *t, const event_t *event) {
    int64_t cutoff = event->timestamp_ms - PS_WINDOW_MS;

    size_t keep = 0;
    while (keep < t->scan_count && t->scan_times[keep] < cutoff)
        keep++;
    for (size_t i = keep; i < t->scan_count; i++) {
        t->scan_times[i - keep] = t->scan_times[i];
        t->scan_ids[i - keep] = t->scan_ids[i];
        copy_str(t->scan_targets[i - keep], EVENT_FIELD_MAX, t->scan_targets[i]);
    }
    t->scan_count -= keep;

    /* deja vu cette cible dans la fenetre ? alors ce n'est pas un nouveau port */
    for (size_t i = 0; i < t->scan_count; i++) {
        if (strcmp(t->scan_targets[i], event->target) == 0)
            return;
    }

    if (t->scan_count < PS_MAX) {
        t->scan_times[t->scan_count] = event->timestamp_ms;
        t->scan_ids[t->scan_count] = event->id;
        copy_str(t->scan_targets[t->scan_count], EVENT_FIELD_MAX, event->target);
        t->scan_count++;
    }

    if (t->scan_count >= PS_THRESHOLD) {
        raise_alert(engine, "port_scan", SEVERITY_MEDIUM, 0.8, t->scan_ids, t->scan_count,
                    event->timestamp_ms, 0);

        /* memorise cette alerte pour une eventuelle correlation */
        t->last_scan_alert_ms = event->timestamp_ms;
        size_t m = t->scan_count > ALERT_EVENTS_MAX ? ALERT_EVENTS_MAX : t->scan_count;
        for (size_t i = 0; i < m; i++)
            t->scan_alert_ids[i] = t->scan_ids[i];
        t->scan_alert_count = m;

        t->scan_count = 0; /* on repart a zero pour cette IP */
    }
}

detection_engine_t *detection_create(detection_alert_cb on_alert, void *ctx) {
    detection_engine_t *engine = calloc(1, sizeof(*engine));
    if (engine == NULL)
        return NULL;
    engine->on_alert = on_alert;
    engine->ctx = ctx;
    engine->next_chain_id = 1; /* 0 est reserve a "pas de chaine" */
    return engine;
}

void detection_destroy(detection_engine_t *engine) {
    free(engine);
}

int detection_process_event(detection_engine_t *engine, const event_t *event) {
    if (engine == NULL || event == NULL)
        return -1;

    struct ip_tracker *t = tracker_for(engine, event->actor);
    if (t == NULL)
        return 0; /* trop d'IP suivies : on laisse passer sans suivre */

    if (event->source == SOURCE_AUTH && event->type == EVENT_AUTH_FAIL)
        rule_bruteforce(engine, t, event);
    else if (event->source == SOURCE_NETWORK && event->type == EVENT_PORT_SCAN)
        rule_portscan(engine, t, event);

    return 0;
}
