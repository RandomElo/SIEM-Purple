/* Moteur de detection.
 *
 * Regle 1 : brute force SSH. On compte les echecs d'auth (EVENT_AUTH_FAIL)
 * par IP (event->actor) dans une fenetre glissante. Si une IP atteint le seuil
 * dans la fenetre, on leve une alerte, puis on repart a zero pour cette IP
 * (pour ne pas re-alerter a chaque echec suivant).
 *
 * Le temps vient toujours de event->timestamp_ms, jamais de l'horloge systeme :
 * le moteur peut ainsi rejouer de vieux logs de facon deterministe.
 */
#include "siem/detection.h"

#include <stdlib.h>
#include <string.h>

#define BRUTEFORCE_WINDOW_MS 30000 /* 30 secondes */
#define BRUTEFORCE_THRESHOLD 5     /* 5 echecs dans la fenetre -> alerte */
#define MAX_TRACKED_IPS 256        /* nombre d'IP suivies en parallele */
#define MAX_FAILS 16               /* echecs gardes par IP (> THRESHOLD) */

/* Ce qu'on retient pour une IP : ses derniers echecs (horodatage + id). */
struct ip_tracker {
    char actor[EVENT_FIELD_MAX];
    int64_t times[MAX_FAILS];
    int64_t ids[MAX_FAILS];
    size_t count;
};

struct detection_engine {
    detection_alert_cb on_alert;
    void *ctx;
    struct ip_tracker ips[MAX_TRACKED_IPS];
    size_t ip_count;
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

/* Retire les echecs trop vieux (horodatage < cutoff) en decalant le tableau. */
static void purge_old(struct ip_tracker *t, int64_t cutoff) {
    size_t keep = 0;
    while (keep < t->count && t->times[keep] < cutoff)
        keep++;
    if (keep == 0)
        return;
    for (size_t i = keep; i < t->count; i++) {
        t->times[i - keep] = t->times[i];
        t->ids[i - keep] = t->ids[i];
    }
    t->count -= keep;
}

/* Construit et emet l'alerte brute force pour une IP. */
static void raise_bruteforce(detection_engine_t *engine, const struct ip_tracker *t,
                             int64_t ts_ms) {
    alert_t a = {0};
    copy_str(a.rule, sizeof(a.rule), "ssh_bruteforce");
    a.timestamp_ms = ts_ms;
    a.severity = SEVERITY_HIGH;
    a.confidence = 0.9;

    size_t m = t->count;
    if (m > ALERT_EVENTS_MAX)
        m = ALERT_EVENTS_MAX;
    for (size_t i = 0; i < m; i++)
        a.event_ids[i] = t->ids[i];
    a.event_count = m;
    a.chain_id = 0;

    if (engine->on_alert != NULL)
        engine->on_alert(&a, engine->ctx);
}

detection_engine_t *detection_create(detection_alert_cb on_alert, void *ctx) {
    detection_engine_t *engine = calloc(1, sizeof(*engine));
    if (engine == NULL)
        return NULL;
    engine->on_alert = on_alert;
    engine->ctx = ctx;
    return engine;
}

void detection_destroy(detection_engine_t *engine) {
    free(engine);
}

int detection_process_event(detection_engine_t *engine, const event_t *event) {
    if (engine == NULL || event == NULL)
        return -1;

    /* Regle 1 : brute force SSH */
    if (event->source == SOURCE_AUTH && event->type == EVENT_AUTH_FAIL) {
        struct ip_tracker *t = tracker_for(engine, event->actor);
        if (t == NULL)
            return 0; /* trop d'IP suivies : on laisse passer sans suivre */

        purge_old(t, event->timestamp_ms - BRUTEFORCE_WINDOW_MS);

        if (t->count < MAX_FAILS) {
            t->times[t->count] = event->timestamp_ms;
            t->ids[t->count] = event->id;
            t->count++;
        }

        if (t->count >= BRUTEFORCE_THRESHOLD) {
            raise_bruteforce(engine, t, event->timestamp_ms);
            t->count = 0; /* on repart a zero pour cette IP */
        }
    }

    return 0;
}
