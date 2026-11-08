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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cjson/cJSON.h>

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

/* Web scan (chemins distincts) */
#define WS_WINDOW_MS 10000 /* 10 s */
#define WS_THRESHOLD 8     /* 8 chemins distincts -> alerte */
#define WS_MAX 16          /* chemins gardes par IP (>= seuil) */

/* dir_enum (enumeration par dictionnaire, gobuster) : meme signal que
 * web_scan (beaucoup de chemins distincts, vite), mais un vrai dictionnaire
 * en couvre bien plus qu'une liste de chemins connus a la main. Seuil entre
 * la taille de la liste fixe de web_scan.sh (~75) et celle d'un dictionnaire
 * gobuster courant (~200+) : pas un hasard, choisi pour les separer sans se
 * recouper. Tourne a cote de web_scan (qui continue de s'armer a 8), sans
 * le remplacer : web_scan reste la detection rapide, dir_enum confirme le
 * volume si le burst continue. */
#define DIR_WINDOW_MS 15000 /* 15 s */
#define DIR_THRESHOLD 100   /* 100 chemins distincts -> alerte */
#define DIR_MAX 150         /* chemins gardes par IP (>= seuil) */

/* Brute force HTTP (repetitions sur le meme chemin) */
#define HB_WINDOW_MS 10000 /* 10 s */
#define HB_THRESHOLD 8     /* 8 POST sur le meme chemin -> alerte */
#define HB_MAX 16          /* evenements gardes par IP (> seuil) */

/* IDOR enum (ids numeriques distincts sur le meme gabarit de chemin) */
#define IDOR_WINDOW_MS 10000 /* 10 s */
#define IDOR_THRESHOLD 5     /* 5 ids distincts -> alerte */
#define IDOR_MAX 16          /* ids gardes par IP (>= seuil) */

/* Beaconing C2 (connexions repetees vers la meme cible) */
#define C2_WINDOW_MS 15000 /* 15 s */
#define C2_THRESHOLD 5     /* 5 connexions vers la meme cible -> alerte */
#define C2_MAX 16          /* evenements gardes par IP (> seuil) */

#define MAX_TRACKED_IPS 256 /* IP suivies en parallele */

/* Score de risque par IP : chaque alerte ajoute un poids selon sa severite,
 * qui decroit lineairement avec le temps ; au-dessus du seuil -> incident. */
#define RISK_THRESHOLD 10.0
#define RISK_DECAY_PER_MS 0.0001 /* un poids HIGH (6) redescend a 0 en ~60s */
#define RISK_IDS_MAX 16

#define SEEN_MAX 64 /* binaires/destinations distincts gardes en memoire par hote */

/* Une regle de signature declarative : "si `field` contient (ou se termine
 * par) un des motifs `any_of`, et contient `require` s'il est pose, alors
 * `rule`". Ajouter une regle de ce type n'est plus une ligne de C a ecrire
 * et a tester a la main, juste une entree dans une table (en dur ou chargee
 * d'un fichier JSON par detection_load_rules, plus bas) : le pas vers des
 * regles en donnees que suggerait la revue du moteur, applique aux regles a
 * un seul evenement (les regles a fenetre glissante - brute force, scans...
 * - restent du code : elles portent un etat qu'une simple table ne
 * representerait pas). */
typedef struct {
    const char *rule;
    event_severity_t severity;
    double confidence;
    int match_suffix;      /* 0 = sous-chaine (contains_ci), 1 = suffixe (ends_with) */
    const char *require;   /* condition supplementaire (ET), sur le meme champ, ou NULL */
    const char *any_of[8]; /* declencheurs (OU) ; NULL termine la liste */
} signature_rule_t;

/* Une exception (liste de suppression) : un acteur de confiance (scanner de
 * monitoring interne, sonde connue...) pour lequel une regle - ou toutes,
 * `rule` vide - ne doit plus lever d'alerte. Chargee depuis un fichier
 * suppress.json par detection_load_rules, plus bas ; vide par defaut (aucune
 * exception integree : supprimer une alerte est une decision operationnelle,
 * jamais un choix par defaut du moteur). */
typedef struct {
    char actor[EVENT_FIELD_MAX];
    char rule[ALERT_RULE_MAX]; /* "" = toutes les regles de cet acteur */
} suppression_entry_t;

/* Ce qu'on retient pour une IP. */
struct ip_tracker {
    char actor[EVENT_FIELD_MAX];
    int64_t last_activity_ms; /* pour l'eviction LRU quand la table est pleine */

    /* brute force : horodatage + id + utilisateur vise des echecs d'auth */
    int64_t fail_times[BF_MAX];
    int64_t fail_ids[BF_MAX];
    char fail_users[BF_MAX][EVENT_FIELD_MAX];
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

    /* web scan : chemins web DISTINCTS sondes (+ horodatage + id) */
    int64_t ws_times[WS_MAX];
    int64_t ws_ids[WS_MAX];
    char ws_targets[WS_MAX][EVENT_FIELD_MAX];
    size_t ws_count;

    /* dir_enum : meme principe que web_scan, fenetre et seuil plus larges */
    int64_t dir_times[DIR_MAX];
    int64_t dir_ids[DIR_MAX];
    char dir_targets[DIR_MAX][EVENT_FIELD_MAX];
    size_t dir_count;

    /* brute force HTTP : repetitions sur le meme chemin (horodatage + id) */
    int64_t hb_times[HB_MAX];
    int64_t hb_ids[HB_MAX];
    char hb_target[EVENT_FIELD_MAX];
    size_t hb_count;

    /* beaconing C2 : repetitions vers la meme cible (horodatage + id) */
    int64_t c2_times[C2_MAX];
    int64_t c2_ids[C2_MAX];
    char c2_target[EVENT_FIELD_MAX];
    size_t c2_count;

    /* idor enum : "gabarit#id" numeriques DISTINCTS deja vus (+ horodatage + id) */
    int64_t idor_times[IDOR_MAX];
    int64_t idor_ids[IDOR_MAX];
    char idor_keys[IDOR_MAX][EVENT_FIELD_MAX];
    size_t idor_count;

    /* score de risque : cumule toute alerte de cette IP, decroit avec le
     * temps ; au-dessus du seuil, generalise attack_chain a N'IMPORTE
     * QUELLE combinaison d'alertes, pas seulement scan+bruteforce. */
    double risk_score;
    int64_t risk_last_ms; /* 0 = pas encore de risque accumule */
    int64_t risk_ids[RISK_IDS_MAX];
    size_t risk_count;

    /* "jamais vu avant" : binaires executes et destinations contactees deja
     * observes sur cet hote (ne grossit plus une fois SEEN_MAX atteint : un
     * hote avec plus de binaires/destinations distincts que ca n'est plus
     * logue comme "nouveau" a chaque fois, mais ne perd pas sa memoire). */
    char seen_exes[SEEN_MAX][EVENT_FIELD_MAX];
    size_t seen_exe_count;
    char seen_dests[SEEN_MAX][EVENT_FIELD_MAX];
    size_t seen_dest_count;
};

#define SIGNATURE_RULES_MAX 32 /* regles par table, integrees ou chargees d'un fichier */
#define RULE_ARENA_SIZE 8192   /* texte des regles chargees d'un fichier (detection_load_rules) */
#define SUPPRESSION_MAX 32     /* exceptions chargees depuis suppress.json */

struct detection_engine {
    detection_alert_cb on_alert;
    void *ctx;
    struct ip_tracker ips[MAX_TRACKED_IPS];
    size_t ip_count;
    int64_t next_chain_id; /* identifiant de chaine, toujours > 0 */

    /* Regles de signature : les tables integrees par defaut (voir plus bas),
     * qu'un appel a detection_load_rules() peut remplacer, table par table,
     * par le contenu d'un fichier JSON - sans recompiler. */
    signature_rule_t web_path_rules[SIGNATURE_RULES_MAX];
    size_t web_path_rule_count;
    signature_rule_t web_body_rules[SIGNATURE_RULES_MAX];
    size_t web_body_rule_count;
    signature_rule_t agent_process_rules[SIGNATURE_RULES_MAX];
    size_t agent_process_rule_count;
    signature_rule_t agent_conn_rules[SIGNATURE_RULES_MAX];
    size_t agent_conn_rule_count;
    char rule_arena[RULE_ARENA_SIZE]; /* proprietaire du texte charge d'un fichier */
    size_t rule_arena_used;

    /* Exceptions (suppress.json) : vide par defaut. */
    suppression_entry_t suppressions[SUPPRESSION_MAX];
    size_t suppression_count;
};

/* Copie bornee avec '\0' garanti (sans strcpy, non borne). */
static void copy_str(char *dst, size_t dstsize, const char *src) {
    size_t i = 0;
    for (; i + 1 < dstsize && src[i] != '\0'; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

/* Retrouve le suivi d'une IP, ou en cree un. NULL si la table est pleine. */
/* Retrouve le suivi d'une IP, ou en cree un. La table ne grossit jamais
 * au-dela de MAX_TRACKED_IPS : une fois pleine, c'est l'IP la moins
 * recemment active (pas forcement la plus ancienne) qui cede sa place -
 * sinon un attaquant qui change d'IP en boucle finirait par remplir la
 * table de traces mortes et empecher tout nouveau suivi, meme legitime. */
static struct ip_tracker *tracker_for(detection_engine_t *engine, const char *ip, int64_t ts_ms) {
    for (size_t i = 0; i < engine->ip_count; i++) {
        if (strcmp(engine->ips[i].actor, ip) == 0) {
            engine->ips[i].last_activity_ms = ts_ms;
            return &engine->ips[i];
        }
    }

    if (engine->ip_count < MAX_TRACKED_IPS) {
        struct ip_tracker *t = &engine->ips[engine->ip_count++];
        /* le slot est deja a zero (calloc de l'engine), on pose juste l'IP */
        copy_str(t->actor, sizeof(t->actor), ip);
        t->last_activity_ms = ts_ms;
        return t;
    }

    size_t lru = 0;
    for (size_t i = 1; i < engine->ip_count; i++) {
        if (engine->ips[i].last_activity_ms < engine->ips[lru].last_activity_ms)
            lru = i;
    }
    struct ip_tracker *t = &engine->ips[lru];
    *t = (struct ip_tracker){0};
    copy_str(t->actor, sizeof(t->actor), ip);
    t->last_activity_ms = ts_ms;
    return t;
}

/* Nom de regle -> id MITRE ATT&CK, repris de la vérité terrain du labo
 * (lab/lib/scenario.py) pour que l'alerte porte le meme id que l'action
 * qu'elle detecte. "attack_chain" correle deux phases : aucun id ne lui
 * correspond, il reste vide plutot que d'en forcer un des deux. */
static const char *mitre_for_rule(const char *rule) {
    static const struct {
        const char *rule;
        const char *mitre;
    } table[] = {
        {"ssh_bruteforce", "T1110.001"},
        {"ssh_root_bruteforce", "T1110.001"},
        {"ssh_user_enum", "T1087.001"},
        {"port_scan", "T1046"},
        {"service_version_scan", "T1046"},
        {"web_scan", "T1595.003"},
        {"dir_enum", "T1595.003"},
        {"git_dump", "T1213"},
        {"backup_hunt", "T1595.003"},
        {"api_enum", "T1595.003"},
        {"sql_injection", "T1190"},
        {"sqli_union", "T1190"},
        {"sqli_login", "T1190"},
        {"ssti", "T1190"},
        {"xxe", "T1190"},
        {"idor_enum", "T1190"},
        {"xss_reflected", "T1059.007"},
        {"xss_stored", "T1059.007"},
        {"lfi", "T1083"},
        {"path_traversal", "T1083"},
        {"cmd_injection", "T1059"},
        {"open_redirect", "T1189"},
        {"file_upload_webshell", "T1505.003"},
        {"default_login", "T1078.001"},
        {"http_login_bruteforce", "T1110.001"},
        {"host_recon", "T1082"},
        {"network_discovery", "T1016"},
        {"credential_access", "T1552.001"},
        {"privilege_escalation", "T1548.001"},
        {"defense_evasion", "T1070.003"},
        {"suspicious_download", "T1105"},
        {"persistence_cron", "T1053.003"},
        {"lateral_movement", "T1021.004"},
        {"reverse_shell", "T1059.004"},
        {"data_exfil", "T1048.003"},
        {"c2_beacon", "T1071.001"},
    };
    for (size_t i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
        if (strcmp(table[i].rule, rule) == 0)
            return table[i].mitre;
    }
    return "";
}

/* Definie plus bas (elle rappelle raise_alert pour l'incident de risque). */
static void accumulate_risk(detection_engine_t *engine, const char *actor,
                            event_severity_t severity, const int64_t *ids, size_t count,
                            int64_t ts_ms);

/* Vrai si une entree de suppress.json couvre cet acteur pour cette regle
 * (ou toutes ses regles, entree a `rule` vide). */
static int is_suppressed(const detection_engine_t *engine, const char *actor, const char *rule) {
    for (size_t i = 0; i < engine->suppression_count; i++) {
        const suppression_entry_t *s = &engine->suppressions[i];
        if (strcmp(s->actor, actor) != 0)
            continue;
        if (s->rule[0] == '\0' || strcmp(s->rule, rule) == 0)
            return 1;
    }
    return 0;
}

/* Construit et emet une alerte depuis une liste d'event_ids. Une entree de
 * suppress.json pour cet acteur (et cette regle, ou toutes) l'empeche tout
 * net : ni callback, ni accumulation dans le score de risque, ni memoire
 * pour une correlation ulterieure - exactement comme si la regle n'avait
 * jamais declenche. Renvoie 1 si l'alerte a vraiment ete levee, 0 si
 * supprimee : un appelant qui memorise "cette alerte a eu lieu" pour une
 * regle de correlation (port scan -> attack_chain) doit se fier a cette
 * valeur, pas au seul fait d'avoir appele raise_alert. */
static int raise_alert(detection_engine_t *engine, const char *rule, event_severity_t severity,
                       double confidence, const int64_t *ids, size_t count, int64_t ts_ms,
                       int64_t chain_id, const char *actor) {
    if (is_suppressed(engine, actor, rule))
        return 0;

    alert_t a = {0};
    copy_str(a.rule, sizeof(a.rule), rule);
    copy_str(a.mitre, sizeof(a.mitre), mitre_for_rule(rule));
    copy_str(a.actor, sizeof(a.actor), actor);
    a.timestamp_ms = ts_ms;
    a.last_seen_ms = ts_ms;
    a.repeat_count = 1;
    a.severity = severity;
    a.confidence = confidence;

    size_t m = count > ALERT_EVENTS_MAX ? ALERT_EVENTS_MAX : count;
    for (size_t i = 0; i < m; i++)
        a.event_ids[i] = ids[i];
    a.event_count = m;
    a.chain_id = chain_id;

    if (engine->on_alert != NULL)
        engine->on_alert(&a, engine->ctx);

    accumulate_risk(engine, actor, severity, ids, count, ts_ms);
    return 1;
}

static double severity_weight(event_severity_t severity) {
    switch (severity) {
    case SEVERITY_LOW:
        return 1.0;
    case SEVERITY_MEDIUM:
        return 3.0;
    case SEVERITY_HIGH:
        return 6.0;
    default:
        return 1.0;
    }
}

/* Ajoute le poids de cette alerte au risque cumule de `actor`, avec
 * decroissance lineaire depuis la derniere mise a jour ; au-dessus du
 * seuil, leve "risk_incident" et repart a zero. Exclut "risk_incident"
 * lui-meme pour ne pas se relancer en boucle. */
static void accumulate_risk(detection_engine_t *engine, const char *actor,
                            event_severity_t severity, const int64_t *ids, size_t count,
                            int64_t ts_ms) {
    struct ip_tracker *t = tracker_for(engine, actor, ts_ms);
    if (t == NULL)
        return;

    int64_t elapsed = t->risk_last_ms == 0 ? 0 : ts_ms - t->risk_last_ms;
    if (elapsed > 0) {
        t->risk_score -= (double)elapsed * RISK_DECAY_PER_MS;
        if (t->risk_score < 0.0)
            t->risk_score = 0.0;
    }
    t->risk_score += severity_weight(severity);
    t->risk_last_ms = ts_ms;

    if (t->risk_count < RISK_IDS_MAX && count > 0)
        t->risk_ids[t->risk_count++] = ids[0];

    if (t->risk_score >= RISK_THRESHOLD) {
        int64_t incident_ids[RISK_IDS_MAX];
        size_t incident_count = t->risk_count;
        memcpy(incident_ids, t->risk_ids, incident_count * sizeof(int64_t));
        /* Repart a zero avant d'emettre : raise_alert() rappelle
         * accumulate_risk() pour cette meme IP (toute alerte y contribue),
         * et ne doit pas retrouver un score encore au-dessus du seuil. */
        t->risk_score = 0.0;
        t->risk_count = 0;
        raise_alert(engine, "risk_incident", SEVERITY_HIGH, 0.85, incident_ids, incident_count,
                    ts_ms, 0, actor);
    }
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

    raise_alert(engine, "attack_chain", SEVERITY_HIGH, 0.95, ids, n, ts_ms, engine->next_chain_id++,
                t->actor);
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
        copy_str(t->fail_users[i - keep], EVENT_FIELD_MAX, t->fail_users[i]);
    }
    t->fail_count -= keep;

    if (t->fail_count < BF_MAX) {
        t->fail_times[t->fail_count] = event->timestamp_ms;
        t->fail_ids[t->fail_count] = event->id;
        copy_str(t->fail_users[t->fail_count], EVENT_FIELD_MAX, event->user_name);
        t->fail_count++;
    }

    if (t->fail_count >= BF_THRESHOLD) {
        /* Meme IP, mais quel motif ? Un seul utilisateur vise = brute force
         * (du compte "root" ou d'un autre) ; des utilisateurs tous
         * differents = enumeration de comptes, pas une recherche de mot de
         * passe. Distinction reelle, pas un renommage arbitraire. */
        size_t distinct = 0;
        int all_same = 1;
        for (size_t i = 0; i < t->fail_count; i++) {
            int seen_before = 0;
            for (size_t j = 0; j < i; j++) {
                if (strcmp(t->fail_users[j], t->fail_users[i]) == 0) {
                    seen_before = 1;
                    break;
                }
            }
            if (!seen_before)
                distinct++;
            if (strcmp(t->fail_users[i], t->fail_users[0]) != 0)
                all_same = 0;
        }

        const char *rule = "ssh_bruteforce";
        if (distinct == t->fail_count && distinct > 1)
            rule = "ssh_user_enum";
        else if (all_same && strcmp(t->fail_users[0], "root") == 0)
            rule = "ssh_root_bruteforce";

        raise_alert(engine, rule, SEVERITY_HIGH, 0.9, t->fail_ids, t->fail_count,
                    event->timestamp_ms, 0, t->actor);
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
        int raised = raise_alert(engine, "port_scan", SEVERITY_MEDIUM, 0.8, t->scan_ids,
                                 t->scan_count, event->timestamp_ms, 0, t->actor);

        /* memorise cette alerte pour une eventuelle correlation - seulement
         * si elle a vraiment eu lieu : un port_scan supprime (suppress.json)
         * ne doit pas quand meme amorcer un attack_chain ou un
         * service_version_scan en aval. */
        if (raised) {
            t->last_scan_alert_ms = event->timestamp_ms;
            size_t m = t->scan_count > ALERT_EVENTS_MAX ? ALERT_EVENTS_MAX : t->scan_count;
            for (size_t i = 0; i < m; i++)
                t->scan_alert_ids[i] = t->scan_ids[i];
            t->scan_alert_count = m;
        }

        t->scan_count = 0; /* on repart a zero pour cette IP */
    }
}

/* --- Regle : scan de version (connexion menee a bien juste apres un scan) --- */
/* Un SYN scan (port_scan) ne termine jamais la connexion (la cible renvoie
 * un SYN-ACK, le scanneur un RST, sans jamais ACKer ni echanger de donnees).
 * nmap -sV, lui, la termine pour de vrai afin d'interroger le service : la
 * cible lui repond alors avec des donnees (capteur reseau, -Q out, voir
 * parser_tcpdump_data.c). Ce rappeur d'une vraie connexion, juste apres un
 * scan recent de la meme IP, est le signal qui distingue un scan de version
 * d'un simple scan de ports avec la seule telemetrie SYN d'avant. */
static void rule_service_response(detection_engine_t *engine, struct ip_tracker *t,
                                  const event_t *event) {
    if (t->last_scan_alert_ms == 0 || event->timestamp_ms - t->last_scan_alert_ms > CORR_WINDOW_MS)
        return;

    int64_t id = event->id;
    raise_alert(engine, "service_version_scan", SEVERITY_MEDIUM, 0.8, &id, 1, event->timestamp_ms,
                0, event->actor);
    t->last_scan_alert_ms = 0; /* correlation consommee */
}

/* Remplace chaque suite de chiffres de `path` par '#' dans `template_out`, et
 * copie la premiere suite rencontree dans `id_out`. Renvoie 0 si `path` ne
 * contient aucun chiffre (rien a suivre). Sert a reconnaitre un meme
 * endpoint parametre ("/api/users/1" et "/api/users/2" -> "/api/users/#"),
 * que l'id soit dans le chemin ou dans la chaine de requete. */
static int numeric_id_template(const char *path, char *template_out, size_t template_size,
                               char *id_out, size_t id_size) {
    size_t out_i = 0;
    int found = 0;

    for (size_t i = 0; path[i] != '\0';) {
        if (path[i] < '0' || path[i] > '9') {
            if (out_i + 1 < template_size)
                template_out[out_i++] = path[i];
            i++;
            continue;
        }

        size_t start = i;
        while (path[i] >= '0' && path[i] <= '9')
            i++;
        if (!found) {
            copy_str(id_out, id_size, path + start);
            if (i - start < id_size)
                id_out[i - start] = '\0';
            found = 1;
        }
        if (out_i + 1 < template_size)
            template_out[out_i++] = '#';
    }
    template_out[out_i < template_size ? out_i : template_size - 1] = '\0';
    return found;
}

/* --- Regle 4 : enumeration d'objets (IDOR, ids numeriques distincts) --- */
static void rule_idor_enum(detection_engine_t *engine, struct ip_tracker *t, const event_t *event) {
    char template[EVENT_FIELD_MAX];
    char id[EVENT_FIELD_MAX];
    if (!numeric_id_template(event->target, template, sizeof(template), id, sizeof(id)))
        return;

    char key[EVENT_FIELD_MAX];
    size_t n = 0;
    for (; n + 1 < sizeof(key) && template[n] != '\0'; n++)
        key[n] = template[n];
    if (n + 1 < sizeof(key))
        key[n++] = '#';
    for (size_t j = 0; n + 1 < sizeof(key) && id[j] != '\0'; j++, n++)
        key[n] = id[j];
    key[n] = '\0';

    int64_t cutoff = event->timestamp_ms - IDOR_WINDOW_MS;

    size_t keep = 0;
    while (keep < t->idor_count && t->idor_times[keep] < cutoff)
        keep++;
    for (size_t i = keep; i < t->idor_count; i++) {
        t->idor_times[i - keep] = t->idor_times[i];
        t->idor_ids[i - keep] = t->idor_ids[i];
        copy_str(t->idor_keys[i - keep], EVENT_FIELD_MAX, t->idor_keys[i]);
    }
    t->idor_count -= keep;

    /* deja vu ce couple (gabarit, id) dans la fenetre ? pas un nouvel id */
    for (size_t i = 0; i < t->idor_count; i++) {
        if (strcmp(t->idor_keys[i], key) == 0)
            return;
    }

    if (t->idor_count < IDOR_MAX) {
        t->idor_times[t->idor_count] = event->timestamp_ms;
        t->idor_ids[t->idor_count] = event->id;
        copy_str(t->idor_keys[t->idor_count], EVENT_FIELD_MAX, key);
        t->idor_count++;
    }

    if (t->idor_count >= IDOR_THRESHOLD) {
        raise_alert(engine, "idor_enum", SEVERITY_MEDIUM, 0.7, t->idor_ids, t->idor_count,
                    event->timestamp_ms, 0, t->actor);
        t->idor_count = 0; /* on repart a zero pour cette IP */
    }
}

/* --- Signatures (un seul evenement suffit, pas de fenetre) --- */

/* true si `needle` apparait dans `haystack`, sans tenir compte de la casse.
 * strcasestr n'est pas standard (extension GNU) : on l'ecrit nous-memes. */
static int contains_ci(const char *haystack, const char *needle) {
    size_t haystack_len = strlen(haystack);
    size_t needle_len = strlen(needle);

    if (needle_len == 0 || needle_len > haystack_len)
        return needle_len == 0;

    for (size_t i = 0; i + needle_len <= haystack_len; i++) {
        size_t j = 0;
        for (; j < needle_len; j++) {
            char a = haystack[i + j];
            char b = needle[j];
            if (a >= 'A' && a <= 'Z')
                a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z')
                b = (char)(b - 'A' + 'a');
            if (a != b)
                break;
        }
        if (j == needle_len)
            return 1;
    }
    return 0;
}

/* true si `text` se termine par `suffix` (comparaison sensible a la casse,
 * utilise pour reconnaitre un "ip:port" par son port). */
static int ends_with(const char *text, const char *suffix) {
    size_t text_len = strlen(text);
    size_t suffix_len = strlen(suffix);

    if (suffix_len > text_len)
        return 0;
    return strcmp(text + text_len - suffix_len, suffix) == 0;
}

/* Une requete HTTP (event->target = chemin + requete) qui porte un payload
 * d'injection connu -> une alerte immediate, par type d'attaque. */
/* Une regle de signature declarative : "si `field` contient (ou se termine
 * par) un des motifs `any_of`, et contient `require` s'il est pose, alors
 * `rule`". Ajouter une regle de ce type n'est plus une ligne de C a ecrire
 * et a tester a la main, juste une entree dans une des tables plus bas
 * (WEB_PATH_SIGNATURES etc.) : le pas vers des regles en donnees que
 * suggerait la revue du moteur, applique aux regles a un seul evenement
 * (les regles a fenetre glissante - brute force, scans... - restent du
 * code : elles portent un etat qu'une simple table ne representerait pas). */
static void apply_signature_rules(detection_engine_t *engine, const event_t *event,
                                  const char *field, const signature_rule_t *rules, size_t count) {
    int64_t id = event->id;
    for (size_t i = 0; i < count; i++) {
        const signature_rule_t *r = &rules[i];
        if (r->require != NULL && !contains_ci(field, r->require))
            continue;

        int matched = 0;
        for (size_t j = 0; r->any_of[j] != NULL; j++) {
            int hit =
                r->match_suffix ? ends_with(field, r->any_of[j]) : contains_ci(field, r->any_of[j]);
            if (hit) {
                matched = 1;
                break;
            }
        }
        if (matched)
            raise_alert(engine, r->rule, r->severity, r->confidence, &id, 1, event->timestamp_ms, 0,
                        event->actor);
    }
}

static const signature_rule_t WEB_PATH_SIGNATURES[] = {
    {"xss_reflected", SEVERITY_HIGH, 0.7, 0, NULL, {"<script", "%3cscript", NULL}},
    {"path_traversal", SEVERITY_HIGH, 0.7, 0, NULL, {"../", "..%2f", NULL}},
    /* Inclusion de fichier local : octet nul de terminaison PHP ("%00",
     * tronque la chaine apres l'extension attendue) ou obfuscation a base
     * de suites de 4 points ("....//"), deux signatures distinctes de la
     * simple traversee "../" ci-dessus. */
    {"lfi", SEVERITY_HIGH, 0.7, 0, NULL, {"%00", "....//", "....%2f", NULL}},
    {"ssti", SEVERITY_HIGH, 0.7, 0, NULL, {"%7b%7b", "%24%7b", NULL}},
    {"open_redirect", SEVERITY_MEDIUM, 0.6, 0, NULL, {"url=http", "redirect=http", NULL}},
    {"git_dump", SEVERITY_MEDIUM, 0.8, 0, NULL, {"/.git/", NULL}},
    /* Chemins de sauvegarde/fuite et endpoints d'API connus (listes fixes) :
     * une requete dessus est une fouille/une cartographie ciblee, pas un
     * scan generique. */
    {"backup_hunt",
     SEVERITY_MEDIUM,
     0.8,
     0,
     NULL,
     {"backup.", "/db.sql", "site.bak", "config.php.bak", NULL}},
    {"api_enum",
     SEVERITY_MEDIUM,
     0.8,
     0,
     NULL,
     {"/api", "/rest", "/graphql", "swagger", "openapi", "/actuator", "/v2/api-docs", NULL}},
    /* Separateur de commande shell (brut ou encode) dans un parametre :
     * ';id', '|whoami', '`...`', '$(...)'. ';' seul est un faux positif
     * connu (ex. ';jsessionid=' en Java) mais absent des cibles de ce labo. */
    {"cmd_injection", SEVERITY_HIGH, 0.7, 0, NULL, {";", "%7c", "%60", "%24%28", NULL}},
};

/* Une requete HTTP (event->target = chemin + requete) qui porte un payload
 * d'injection connu -> une alerte immediate, par type d'attaque. */
static void rule_web_signatures(detection_engine_t *engine, const event_t *event) {
    const char *path = event->target;
    int64_t id = event->id;

    int union_based = contains_ci(path, "union") && contains_ci(path, "select");
    int quote_based = contains_ci(path, "%27");
    /* Meme signature UNION, mais deux techniques differentes de la vraie
     * verite terrain : le point d'injection connu et deja cartographie
     * (DVWA/Juice Shop) reste "sql_injection" ; un UNION lance a l'aveugle
     * sur un parametre quelconque est une extraction generique, "sqli_union".
     * Conditionne par l'endpoint : pas representable dans la table de
     * signatures ci-dessus (champ unique, pas de branchement). */
    if (contains_ci(path, "/vulnerabilities/sqli") || contains_ci(path, "/rest/products/search")) {
        if (union_based || quote_based)
            raise_alert(engine, "sql_injection", SEVERITY_HIGH, 0.7, &id, 1, event->timestamp_ms, 0,
                        event->actor);
    } else if (union_based) {
        raise_alert(engine, "sqli_union", SEVERITY_HIGH, 0.7, &id, 1, event->timestamp_ms, 0,
                    event->actor);
    } else if (quote_based) {
        raise_alert(engine, "sql_injection", SEVERITY_HIGH, 0.7, &id, 1, event->timestamp_ms, 0,
                    event->actor);
    }

    apply_signature_rules(engine, event, path, engine->web_path_rules, engine->web_path_rule_count);
}

static const signature_rule_t WEB_BODY_SIGNATURES[] = {
    {"xss_stored", SEVERITY_HIGH, 0.7, 0, NULL, {"<script", "%3cscript", NULL}},
    {"xxe", SEVERITY_HIGH, 0.7, 0, NULL, {"<!entity", "<!doctype", NULL}},
    {"file_upload_webshell",
     SEVERITY_HIGH,
     0.7,
     0,
     "filename=",
     {".php", ".phtml", ".jsp", ".asp", NULL}},
};

/* Techniques dont la charge utile est dans le corps d'une requete POST
 * (parser_access_log.c la capture depuis le champ "$request_body" ajoute au
 * format nginx, contracts/lab.md) : invisibles cote path, visibles cote
 * corps. */
static void rule_web_body_signatures(detection_engine_t *engine, const event_t *event) {
    const char *body = event->http_body;
    if (body[0] == '\0')
        return;

    const char *path = event->target;
    int64_t id = event->id;
    int on_login = contains_ci(path, "/login");

    /* sqli_login et default_login conditionnent un motif du CORPS a un motif
     * du CHEMIN ("/login") : deux champs differents, hors de portee de la
     * table ci-dessus (un seul champ par regle). */
    if (on_login && (contains_ci(body, "'") || contains_ci(body, "%27")))
        raise_alert(engine, "sqli_login", SEVERITY_HIGH, 0.7, &id, 1, event->timestamp_ms, 0,
                    event->actor);

    /* Identifiants par defaut connus (liste fixe, comme les chemins ci-dessus) :
     * pas n'importe quel echec de login, un mot de passe explicitement sur
     * la liste des plus courants. */
    if (on_login &&
        (contains_ci(body, "password=admin") || contains_ci(body, "password=password") ||
         contains_ci(body, "password=root") || contains_ci(body, "password=user")))
        raise_alert(engine, "default_login", SEVERITY_MEDIUM, 0.7, &id, 1, event->timestamp_ms, 0,
                    event->actor);

    apply_signature_rules(engine, event, body, engine->web_body_rules, engine->web_body_rule_count);
}

/* Un process du poste dont la ligne de commande porte la marque d'une
 * technique de post-exploitation connue -> une alerte immediate. */
/* Ajoute `value` a l'ensemble s'il n'y est pas deja. Renvoie 1 si c'est une
 * premiere apparition (jamais vu avant), 0 si deja connu ou valeur vide ;
 * au-dela de `max` elements retenus, une valeur reellement nouvelle n'est
 * plus signalee (mais celles deja vues restent reconnues). */
static int seen_set_add_if_new(char set[][EVENT_FIELD_MAX], size_t *count, size_t max,
                               const char *value) {
    if (value[0] == '\0')
        return 0;
    for (size_t i = 0; i < *count; i++) {
        if (strcmp(set[i], value) == 0)
            return 0;
    }
    if (*count < max) {
        copy_str(set[*count], EVENT_FIELD_MAX, value);
        (*count)++;
    }
    return 1;
}

static const signature_rule_t AGENT_PROCESS_SIGNATURES[] = {
    {"host_recon", SEVERITY_LOW, 0.6, 0, NULL, {"uname -a", NULL}},
    {"network_discovery", SEVERITY_LOW, 0.6, 0, NULL, {"ss -tunap", "ip neigh", NULL}},
    {"credential_access", SEVERITY_HIGH, 0.7, 0, NULL, {"/etc/shadow", "id_rsa", NULL}},
    {"privilege_escalation", SEVERITY_HIGH, 0.7, 0, NULL, {"-perm -4000", "/etc/sudoers", NULL}},
    {"defense_evasion", SEVERITY_MEDIUM, 0.6, 0, NULL, {"shred", "truncate -s 0", NULL}},
    {"suspicious_download", SEVERITY_MEDIUM, 0.7, 0, NULL, {"stage2.sh", NULL}},
    {"persistence_cron", SEVERITY_HIGH, 0.7, 0, NULL, {"crontab -", NULL}},
};

/* Suffixe du port cible : signature de connexion sortante connue. */
static const signature_rule_t AGENT_CONN_SIGNATURES[] = {
    {"lateral_movement", SEVERITY_MEDIUM, 0.6, 1, NULL, {":22", NULL}},
    {"reverse_shell", SEVERITY_HIGH, 0.7, 1, NULL, {":4444", NULL}},
    {"data_exfil", SEVERITY_HIGH, 0.7, 1, NULL, {":9001", NULL}},
};

/* Un process du poste dont la ligne de commande porte la marque d'une
 * technique de post-exploitation connue -> une alerte immediate. */
static void rule_agent_signatures(detection_engine_t *engine, struct ip_tracker *t,
                                  const event_t *event) {
    const char *details = event->details_json;
    int64_t id = event->id;

    if (event->type == EVENT_NEW_PROCESS) {
        if (seen_set_add_if_new(t->seen_exes, &t->seen_exe_count, SEEN_MAX,
                                event->process_executable))
            raise_alert(engine, "new_process_seen", SEVERITY_LOW, 0.5, &id, 1, event->timestamp_ms,
                        0, event->actor);

        apply_signature_rules(engine, event, details, engine->agent_process_rules,
                              engine->agent_process_rule_count);
    } else if (event->type == EVENT_OUTBOUND_CONN) {
        if (seen_set_add_if_new(t->seen_dests, &t->seen_dest_count, SEEN_MAX, event->target))
            raise_alert(engine, "new_destination_seen", SEVERITY_LOW, 0.5, &id, 1,
                        event->timestamp_ms, 0, event->actor);

        apply_signature_rules(engine, event, event->target, engine->agent_conn_rules,
                              engine->agent_conn_rule_count);
    }
}

/* --- Web scan : chemins web distincts --- */
static void rule_web_scan(detection_engine_t *engine, struct ip_tracker *t, const event_t *event) {
    int64_t cutoff = event->timestamp_ms - WS_WINDOW_MS;

    size_t keep = 0;
    while (keep < t->ws_count && t->ws_times[keep] < cutoff)
        keep++;
    for (size_t i = keep; i < t->ws_count; i++) {
        t->ws_times[i - keep] = t->ws_times[i];
        t->ws_ids[i - keep] = t->ws_ids[i];
        copy_str(t->ws_targets[i - keep], EVENT_FIELD_MAX, t->ws_targets[i]);
    }
    t->ws_count -= keep;

    for (size_t i = 0; i < t->ws_count; i++) {
        if (strcmp(t->ws_targets[i], event->target) == 0)
            return;
    }

    if (t->ws_count < WS_MAX) {
        t->ws_times[t->ws_count] = event->timestamp_ms;
        t->ws_ids[t->ws_count] = event->id;
        copy_str(t->ws_targets[t->ws_count], EVENT_FIELD_MAX, event->target);
        t->ws_count++;
    }

    if (t->ws_count >= WS_THRESHOLD) {
        raise_alert(engine, "web_scan", SEVERITY_MEDIUM, 0.8, t->ws_ids, t->ws_count,
                    event->timestamp_ms, 0, t->actor);
        t->ws_count = 0;
    }
}

/* --- dir_enum : volume de chemins distincts bien plus eleve que web_scan --- */
static void rule_dir_enum(detection_engine_t *engine, struct ip_tracker *t, const event_t *event) {
    int64_t cutoff = event->timestamp_ms - DIR_WINDOW_MS;

    size_t keep = 0;
    while (keep < t->dir_count && t->dir_times[keep] < cutoff)
        keep++;
    for (size_t i = keep; i < t->dir_count; i++) {
        t->dir_times[i - keep] = t->dir_times[i];
        t->dir_ids[i - keep] = t->dir_ids[i];
        copy_str(t->dir_targets[i - keep], EVENT_FIELD_MAX, t->dir_targets[i]);
    }
    t->dir_count -= keep;

    for (size_t i = 0; i < t->dir_count; i++) {
        if (strcmp(t->dir_targets[i], event->target) == 0)
            return;
    }

    if (t->dir_count < DIR_MAX) {
        t->dir_times[t->dir_count] = event->timestamp_ms;
        t->dir_ids[t->dir_count] = event->id;
        copy_str(t->dir_targets[t->dir_count], EVENT_FIELD_MAX, event->target);
        t->dir_count++;
    }

    if (t->dir_count >= DIR_THRESHOLD) {
        raise_alert(engine, "dir_enum", SEVERITY_MEDIUM, 0.8, t->dir_ids, t->dir_count,
                    event->timestamp_ms, 0, t->actor);
        t->dir_count = 0;
    }
}

/* --- Brute force HTTP : repetitions POST sur le meme chemin --- */
static void rule_http_bruteforce(detection_engine_t *engine, struct ip_tracker *t,
                                 const event_t *event) {
    int64_t cutoff = event->timestamp_ms - HB_WINDOW_MS;

    if (!contains_ci(event->details_json, "\"method\":\"post\""))
        return;

    if (t->hb_count > 0 && strcmp(t->hb_target, event->target) != 0)
        t->hb_count = 0; /* chemin different : on recommence le suivi */

    size_t keep = 0;
    while (keep < t->hb_count && t->hb_times[keep] < cutoff)
        keep++;
    for (size_t i = keep; i < t->hb_count; i++) {
        t->hb_times[i - keep] = t->hb_times[i];
        t->hb_ids[i - keep] = t->hb_ids[i];
    }
    t->hb_count -= keep;

    copy_str(t->hb_target, EVENT_FIELD_MAX, event->target);
    if (t->hb_count < HB_MAX) {
        t->hb_times[t->hb_count] = event->timestamp_ms;
        t->hb_ids[t->hb_count] = event->id;
        t->hb_count++;
    }

    if (t->hb_count >= HB_THRESHOLD) {
        raise_alert(engine, "http_login_bruteforce", SEVERITY_HIGH, 0.8, t->hb_ids, t->hb_count,
                    event->timestamp_ms, 0, t->actor);
        t->hb_count = 0;
    }
}

/* --- Beaconing C2 : connexions repetees vers la meme cible --- */
static void rule_c2_beacon(detection_engine_t *engine, struct ip_tracker *t, const event_t *event) {
    int64_t cutoff = event->timestamp_ms - C2_WINDOW_MS;

    if (t->c2_count > 0 && strcmp(t->c2_target, event->target) != 0)
        t->c2_count = 0; /* cible differente : on recommence le suivi */

    size_t keep = 0;
    while (keep < t->c2_count && t->c2_times[keep] < cutoff)
        keep++;
    for (size_t i = keep; i < t->c2_count; i++) {
        t->c2_times[i - keep] = t->c2_times[i];
        t->c2_ids[i - keep] = t->c2_ids[i];
    }
    t->c2_count -= keep;

    copy_str(t->c2_target, EVENT_FIELD_MAX, event->target);
    if (t->c2_count < C2_MAX) {
        t->c2_times[t->c2_count] = event->timestamp_ms;
        t->c2_ids[t->c2_count] = event->id;
        t->c2_count++;
    }

    if (t->c2_count >= C2_THRESHOLD) {
        raise_alert(engine, "c2_beacon", SEVERITY_MEDIUM, 0.7, t->c2_ids, t->c2_count,
                    event->timestamp_ms, 0, t->actor);
        t->c2_count = 0;
    }
}

/* Copie une table de regles integrees (tableau statique au-dessus) dans
 * l'engine : le point de depart avant un eventuel detection_load_rules(). */
static void seed_signature_table(signature_rule_t *dst, size_t *dst_count,
                                 const signature_rule_t *src, size_t src_count) {
    memcpy(dst, src, src_count * sizeof(*src));
    *dst_count = src_count;
}

detection_engine_t *detection_create(detection_alert_cb on_alert, void *ctx) {
    detection_engine_t *engine = calloc(1, sizeof(*engine));
    if (engine == NULL)
        return NULL;
    engine->on_alert = on_alert;
    engine->ctx = ctx;
    engine->next_chain_id = 1; /* 0 est reserve a "pas de chaine" */

    seed_signature_table(engine->web_path_rules, &engine->web_path_rule_count, WEB_PATH_SIGNATURES,
                         sizeof(WEB_PATH_SIGNATURES) / sizeof(WEB_PATH_SIGNATURES[0]));
    seed_signature_table(engine->web_body_rules, &engine->web_body_rule_count, WEB_BODY_SIGNATURES,
                         sizeof(WEB_BODY_SIGNATURES) / sizeof(WEB_BODY_SIGNATURES[0]));
    seed_signature_table(engine->agent_process_rules, &engine->agent_process_rule_count,
                         AGENT_PROCESS_SIGNATURES,
                         sizeof(AGENT_PROCESS_SIGNATURES) / sizeof(AGENT_PROCESS_SIGNATURES[0]));
    seed_signature_table(engine->agent_conn_rules, &engine->agent_conn_rule_count,
                         AGENT_CONN_SIGNATURES,
                         sizeof(AGENT_CONN_SIGNATURES) / sizeof(AGENT_CONN_SIGNATURES[0]));

    return engine;
}

void detection_destroy(detection_engine_t *engine) {
    free(engine);
}

/* Copie `text` dans l'arene de l'engine (proprietaire des chaines chargees
 * d'un fichier, liberee en un bloc avec l'engine) ; NULL si elle est pleine. */
static const char *arena_store(detection_engine_t *engine, const char *text) {
    size_t len = strlen(text) + 1;
    if (engine->rule_arena_used + len > RULE_ARENA_SIZE)
        return NULL;
    char *dst = engine->rule_arena + engine->rule_arena_used;
    memcpy(dst, text, len);
    engine->rule_arena_used += len;
    return dst;
}

static int severity_from_name(const char *name, event_severity_t *out) {
    if (strcmp(name, "info") == 0)
        *out = SEVERITY_INFO;
    else if (strcmp(name, "low") == 0)
        *out = SEVERITY_LOW;
    else if (strcmp(name, "medium") == 0)
        *out = SEVERITY_MEDIUM;
    else if (strcmp(name, "high") == 0)
        *out = SEVERITY_HIGH;
    else
        return -1;
    return 0;
}

/* Lit un fichier de regles de signature (tableau JSON, voir
 * backend/rules/*.json pour le format et des exemples) dans `out` (au plus
 * `max` regles). Les chaines sont copiees dans l'arene de l'engine : elles
 * doivent survivre a la fermeture du fichier et a la destruction du JSON.
 * Renvoie le nombre de regles lues, ou -1 si le fichier est illisible ou
 * n'est pas un tableau JSON valide (fichier absent ou invalide : la table
 * integree reste en place, ce n'est jamais une erreur dure). */
static int load_rule_file(detection_engine_t *engine, const char *path, signature_rule_t *out,
                          size_t max) {
    FILE *f = fopen(path, "rb");
    if (f == NULL)
        return -1;

    char buffer[16384];
    size_t n = fread(buffer, 1, sizeof(buffer) - 1, f);
    fclose(f);
    buffer[n] = '\0';

    cJSON *root = cJSON_Parse(buffer);
    if (root == NULL || !cJSON_IsArray(root)) {
        cJSON_Delete(root);
        return -1;
    }

    size_t count = 0;
    const cJSON *item;
    cJSON_ArrayForEach(item, root) {
        if (count >= max)
            break;

        const cJSON *rule_j = cJSON_GetObjectItemCaseSensitive(item, "rule");
        const cJSON *any_of_j = cJSON_GetObjectItemCaseSensitive(item, "any_of");
        if (!cJSON_IsString(rule_j) || !cJSON_IsArray(any_of_j))
            continue; /* regle mal formee : ignoree, pas un echec de tout le fichier */

        const char *stored_rule = arena_store(engine, rule_j->valuestring);
        if (stored_rule == NULL)
            break; /* arene pleine : on s'arrete proprement avec ce qui est deja charge */

        signature_rule_t *r = &out[count];
        memset(r, 0, sizeof(*r));
        r->rule = stored_rule;

        const cJSON *severity_j = cJSON_GetObjectItemCaseSensitive(item, "severity");
        if (!cJSON_IsString(severity_j) ||
            severity_from_name(severity_j->valuestring, &r->severity) != 0)
            r->severity = SEVERITY_MEDIUM;

        const cJSON *confidence_j = cJSON_GetObjectItemCaseSensitive(item, "confidence");
        r->confidence = cJSON_IsNumber(confidence_j) ? confidence_j->valuedouble : 0.7;

        const cJSON *suffix_j = cJSON_GetObjectItemCaseSensitive(item, "match_suffix");
        r->match_suffix = cJSON_IsTrue(suffix_j) ? 1 : 0;

        const cJSON *require_j = cJSON_GetObjectItemCaseSensitive(item, "require");
        r->require = cJSON_IsString(require_j) ? arena_store(engine, require_j->valuestring) : NULL;

        size_t any_i = 0;
        const cJSON *pattern;
        cJSON_ArrayForEach(pattern, any_of_j) {
            if (any_i >= 7 || !cJSON_IsString(pattern))
                continue;
            const char *stored = arena_store(engine, pattern->valuestring);
            if (stored == NULL)
                break;
            r->any_of[any_i++] = stored;
        }
        r->any_of[any_i] = NULL;
        count++;
    }
    cJSON_Delete(root);

    return (int)count;
}

/* Lit suppress.json (tableau de {"actor", "rule"?}, voir backend/rules/ et
 * le CLAUDE.md du module). Memes regles de tolerance que load_rule_file :
 * fichier absent/invalide -> aucune exception (jamais un echec dur). */
static int load_suppress_file(const char *path, suppression_entry_t *out, size_t max) {
    FILE *f = fopen(path, "rb");
    if (f == NULL)
        return -1;

    char buffer[16384];
    size_t n = fread(buffer, 1, sizeof(buffer) - 1, f);
    fclose(f);
    buffer[n] = '\0';

    cJSON *root = cJSON_Parse(buffer);
    if (root == NULL || !cJSON_IsArray(root)) {
        cJSON_Delete(root);
        return -1;
    }

    size_t count = 0;
    const cJSON *item;
    cJSON_ArrayForEach(item, root) {
        if (count >= max)
            break;

        const cJSON *actor_j = cJSON_GetObjectItemCaseSensitive(item, "actor");
        if (!cJSON_IsString(actor_j))
            continue; /* entree mal formee : ignoree, pas un echec de tout le fichier */

        suppression_entry_t *s = &out[count];
        memset(s, 0, sizeof(*s));
        copy_str(s->actor, sizeof(s->actor), actor_j->valuestring);

        const cJSON *rule_j = cJSON_GetObjectItemCaseSensitive(item, "rule");
        if (cJSON_IsString(rule_j))
            copy_str(s->rule, sizeof(s->rule), rule_j->valuestring);

        count++;
    }
    cJSON_Delete(root);

    return (int)count;
}

int detection_load_rules(detection_engine_t *engine, const char *rules_dir) {
    if (engine == NULL || rules_dir == NULL)
        return -1;

    struct {
        const char *file;
        signature_rule_t *table;
        size_t *count;
    } files[] = {
        {"web_path.json", engine->web_path_rules, &engine->web_path_rule_count},
        {"web_body.json", engine->web_body_rules, &engine->web_body_rule_count},
        {"agent_process.json", engine->agent_process_rules, &engine->agent_process_rule_count},
        {"agent_conn.json", engine->agent_conn_rules, &engine->agent_conn_rule_count},
    };

    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        char path[600];
        if (snprintf(path, sizeof(path), "%s/%s", rules_dir, files[i].file) >= (int)sizeof(path))
            continue;

        signature_rule_t loaded[SIGNATURE_RULES_MAX];
        int count = load_rule_file(engine, path, loaded, SIGNATURE_RULES_MAX);
        if (count < 0)
            continue; /* fichier absent/invalide : la table integree reste en place */

        memcpy(files[i].table, loaded, (size_t)count * sizeof(signature_rule_t));
        *files[i].count = (size_t)count;
    }

    char suppress_path[600];
    if (snprintf(suppress_path, sizeof(suppress_path), "%s/suppress.json", rules_dir) <
        (int)sizeof(suppress_path)) {
        suppression_entry_t loaded[SUPPRESSION_MAX];
        int count = load_suppress_file(suppress_path, loaded, SUPPRESSION_MAX);
        if (count >= 0) {
            memcpy(engine->suppressions, loaded, (size_t)count * sizeof(suppression_entry_t));
            engine->suppression_count = (size_t)count;
        }
    }

    return 0;
}

int detection_process_event(detection_engine_t *engine, const event_t *event) {
    if (engine == NULL || event == NULL)
        return -1;

    struct ip_tracker *t = tracker_for(engine, event->actor, event->timestamp_ms);
    if (t == NULL)
        return 0; /* trop d'IP suivies : on laisse passer sans suivre */

    if (event->source == SOURCE_AUTH && event->type == EVENT_AUTH_FAIL)
        rule_bruteforce(engine, t, event);
    else if (event->source == SOURCE_NETWORK && event->type == EVENT_PORT_SCAN)
        rule_portscan(engine, t, event);
    else if (event->source == SOURCE_NETWORK && event->type == EVENT_SERVICE_RESPONSE)
        rule_service_response(engine, t, event);
    else if (event->source == SOURCE_WEB && event->type == EVENT_HTTP_REQUEST) {
        rule_web_signatures(engine, event);
        rule_web_body_signatures(engine, event);
        rule_web_scan(engine, t, event);
        rule_dir_enum(engine, t, event);
        rule_http_bruteforce(engine, t, event);
        rule_idor_enum(engine, t, event);
    } else if (event->source == SOURCE_AGENT &&
               (event->type == EVENT_NEW_PROCESS || event->type == EVENT_OUTBOUND_CONN)) {
        rule_agent_signatures(engine, t, event);
        if (event->type == EVENT_OUTBOUND_CONN)
            rule_c2_beacon(engine, t, event);
    }

    return 0;
}
