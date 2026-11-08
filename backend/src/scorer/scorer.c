/* Scoreur : confronte la verite terrain (JSONL) aux alertes du SIEM.
 *
 * Deux calculs independants, sur la meme verite terrain :
 *
 * 1. Matrice de confusion (inchangee) : une alerte matche une action si meme
 *    technique (alert.rule == technique) ET l'alerte tombe dans
 *    [start_ms, end_ms + tolerance]. On ne matche pas sur l'IP (alert_t ne
 *    la contenait pas a l'origine ; elle y est maintenant, mais la matrice
 *    garde son comportement d'origine pour ne rien casser).
 *    - action appariee            -> vrai positif
 *    - action non appariee        -> faux negatif (technique furtive)
 *    - alerte appariee a aucune   -> faux positif
 *
 * 2. Detectabilite (0 a 100) par action, puis agregee par technique : voir
 *    backend/src/scorer/CLAUDE.md pour la formule complete et sa
 *    justification (conception validee par Eloi). Resume : une action est
 *    "rattachee" aux alertes qui tombent dans sa fenetre (large, -1s/+5s) ET
 *    dont soit la regle, soit l'acteur correspond ; 5 facteurs (identification,
 *    rapidite, profondeur, confiance du signal, escalade) ponderes 30/20/20/15/15.
 */
#include "siem/scorer.h"

#include <cjson/cJSON.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "siem/event.h"

#define SCORER_MATCH_TOLERANCE_MS                                                                  \
    5000                             /* marge apres la fin de l'action (matrice ET detectabilite) */
#define SCORER_PRE_TOLERANCE_MS 1000 /* marge avant le debut (detectabilite seulement) */
#define SCORER_ESC_WINDOW_MS 120000  /* fenetre d'escalade, reprend CORR_WINDOW_MS du moteur */
#define SCORER_SPEED_GRACE_MS 1000   /* latence consideree instantanee */
#define SCORER_SPEED_HALFLIFE_MS                                                                   \
    15000.0                     /* demi-vie de la rapidite, reprend les fenetres du moteur */
#define SCORER_MITRE_CREDIT 0.6 /* identification par famille MITRE plutot que regle exacte */
#define SCORER_UNSTABLE_SPREAD                                                                     \
    30.0 /* ecart d_max - d_min a partir duquel une technique est "instable" */
#define SCORER_LINE_MAX 8192
#define SCORER_SEEN_RULES_MAX                                                                      \
    8 /* regles distinctes suivies par action, au-dela la profondeur sature deja a ~1 */
#define SCORER_EVENT_SET_MAX (ALERT_EVENTS_MAX * 4)

/* Copie bornee avec '\0' garanti (sans strcpy, non borne). */
static void copy_str(char *dst, size_t dstsize, const char *src) {
    size_t i = 0;
    for (; i + 1 < dstsize && src[i] != '\0'; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

typedef struct {
    char technique[SCORER_TECHNIQUE_MAX];
    char mitre[ALERT_MITRE_MAX];
    char attacker[EVENT_FIELD_MAX];
    int64_t start_ms;
    int64_t end_ms;
} gt_action_t;

/* --- Chargement de la verite terrain en memoire (une entree par ligne JSON valide) --- */

static int load_actions(const char *path, gt_action_t *actions, size_t max, size_t *out_count,
                        uint8_t *out_truncated) {
    FILE *f = fopen(path, "r");
    if (f == NULL)
        return -1;

    char line[SCORER_LINE_MAX];
    size_t count = 0;
    uint8_t truncated = 0;

    while (fgets(line, sizeof(line), f) != NULL) {
        cJSON *json = cJSON_Parse(line);
        if (json == NULL)
            continue; /* ligne vide ou illisible : on saute */

        const cJSON *technique = cJSON_GetObjectItemCaseSensitive(json, "technique");
        const cJSON *start = cJSON_GetObjectItemCaseSensitive(json, "start_ms");
        const cJSON *end = cJSON_GetObjectItemCaseSensitive(json, "end_ms");

        if (!cJSON_IsString(technique) || !cJSON_IsNumber(start) || !cJSON_IsNumber(end)) {
            cJSON_Delete(json);
            continue;
        }

        if (count >= max) {
            truncated = 1;
            cJSON_Delete(json);
            continue;
        }

        gt_action_t *a = &actions[count++];
        memset(a, 0, sizeof(*a));
        copy_str(a->technique, sizeof(a->technique), technique->valuestring);

        const cJSON *mitre = cJSON_GetObjectItemCaseSensitive(json, "mitre");
        if (cJSON_IsString(mitre))
            copy_str(a->mitre, sizeof(a->mitre), mitre->valuestring);

        const cJSON *attacker = cJSON_GetObjectItemCaseSensitive(json, "attacker");
        if (cJSON_IsString(attacker))
            copy_str(a->attacker, sizeof(a->attacker), attacker->valuestring);

        a->start_ms = (int64_t)start->valuedouble;
        a->end_ms = (int64_t)end->valuedouble;

        cJSON_Delete(json);
    }
    fclose(f);

    *out_count = count;
    *out_truncated = truncated;
    return 0;
}

/* --- Matrice de confusion (comportement d'origine, inchange) --- */

static int find_matching_alert(const char *technique, int64_t start_ms, int64_t end_ms,
                               const alert_t *alerts, size_t alert_count, const char *used) {
    for (size_t i = 0; i < alert_count; i++) {
        if (used[i])
            continue;
        if (strcmp(alerts[i].rule, technique) != 0)
            continue;
        int64_t ts = alerts[i].timestamp_ms;
        if (ts >= start_ms && ts <= end_ms + SCORER_MATCH_TOLERANCE_MS)
            return (int)i;
    }
    return -1;
}

/* --- Detectabilite --- */

static int is_meta_rule(const char *rule) {
    return strcmp(rule, "risk_incident") == 0 || strcmp(rule, "attack_chain") == 0;
}

static int actor_matches(const char *a, const char *b) {
    return a[0] != '\0' && b[0] != '\0' && strcmp(a, b) == 0;
}

static int window_contains(int64_t start_ms, int64_t end_ms, int64_t ts_ms) {
    return ts_ms >= start_ms - SCORER_PRE_TOLERANCE_MS &&
           ts_ms <= end_ms + SCORER_MATCH_TOLERANCE_MS;
}

/* Vrai si `rule` est le nom exact d'une AUTRE action dont la fenetre contient
 * ts_ms : empeche une alerte de "deborder" sur une action voisine dont elle
 * n'est pas vraiment la preuve (ex: un port_scan juste avant un
 * ssh_bruteforce de la meme IP). Ne s'applique qu'au rattachement indirect
 * (par acteur) ; un rattachement par regle exacte n'est jamais exclu. */
static int rule_claimed_elsewhere(const gt_action_t *actions, size_t action_count, size_t gi,
                                  const char *rule, int64_t ts_ms) {
    for (size_t i = 0; i < action_count; i++) {
        if (i == gi)
            continue;
        if (strcmp(actions[i].technique, rule) != 0)
            continue;
        if (window_contains(actions[i].start_ms, actions[i].end_ms, ts_ms))
            return 1;
    }
    return 0;
}

static double severity_scale(event_severity_t severity) {
    switch (severity) {
    case SEVERITY_HIGH:
        return 1.0;
    case SEVERITY_MEDIUM:
        return 0.75;
    case SEVERITY_LOW:
        return 0.5;
    case SEVERITY_INFO:
    default:
        return 0.25;
    }
}

static void compute_detectability(const gt_action_t *actions, size_t action_count, size_t gi,
                                  const alert_t *alerts, size_t alert_count, scorer_result_t *r) {
    const gt_action_t *g = &actions[gi];

    int64_t best_signal_ms = -1;
    scorer_match_kind_t match_kind = SCORER_MATCH_NONE;
    double best_conf_sig = 0.0;
    char seen_rules[SCORER_SEEN_RULES_MAX][SCORER_TECHNIQUE_MAX];
    size_t seen_count = 0;
    int64_t eset[SCORER_EVENT_SET_MAX];
    size_t eset_n = 0;
    int64_t linked[SCORER_LINKED_MAX];
    size_t linked_n = 0;

    for (size_t i = 0; i < alert_count; i++) {
        const alert_t *a = &alerts[i];
        if (!window_contains(g->start_ms, g->end_ms, a->timestamp_ms))
            continue;
        if (is_meta_rule(a->rule))
            continue; /* traitees a part, dans la passe d'escalade plus bas */

        int rule_exact = strcmp(a->rule, g->technique) == 0;
        int actor_ok = actor_matches(a->actor, g->attacker);
        if (!rule_exact && !actor_ok)
            continue; /* pas rattachee */
        if (!rule_exact &&
            rule_claimed_elsewhere(actions, action_count, gi, a->rule, a->timestamp_ms))
            continue; /* appartient a une autre action (regle d'exclusivite) */

        if (best_signal_ms < 0 || a->timestamp_ms < best_signal_ms)
            best_signal_ms = a->timestamp_ms;

        if (rule_exact) {
            match_kind = SCORER_MATCH_EXACT;
        } else if (a->mitre[0] != '\0' && g->mitre[0] != '\0' && strcmp(a->mitre, g->mitre) == 0) {
            if (match_kind < SCORER_MATCH_MITRE)
                match_kind = SCORER_MATCH_MITRE;
        } else if (match_kind < SCORER_MATCH_INDIRECT) {
            match_kind = SCORER_MATCH_INDIRECT;
        }

        double sig = a->confidence * severity_scale(a->severity);
        if (sig > best_conf_sig)
            best_conf_sig = sig;

        int known = 0;
        for (size_t j = 0; j < seen_count; j++) {
            if (strcmp(seen_rules[j], a->rule) == 0) {
                known = 1;
                break;
            }
        }
        if (!known && seen_count < SCORER_SEEN_RULES_MAX)
            copy_str(seen_rules[seen_count++], SCORER_TECHNIQUE_MAX, a->rule);

        if (linked_n < SCORER_LINKED_MAX)
            linked[linked_n++] = a->id;
        for (size_t k = 0; k < a->event_count && k < ALERT_EVENTS_MAX; k++) {
            if (eset_n < SCORER_EVENT_SET_MAX)
                eset[eset_n++] = a->event_ids[k];
        }
    }

    /* Escalade : un risk_incident/attack_chain du meme acteur, dans une
     * fenetre plus large (il peut arriver bien apres), qui partage au moins
     * un event_id avec les alertes de detection ci-dessus - pas juste le
     * meme acteur au meme moment, une vraie preuve commune. */
    int escalated = 0;
    for (size_t i = 0; i < alert_count && !escalated; i++) {
        const alert_t *a = &alerts[i];
        if (!is_meta_rule(a->rule))
            continue;
        if (!actor_matches(a->actor, g->attacker))
            continue;
        int64_t w_start = g->start_ms - SCORER_PRE_TOLERANCE_MS;
        int64_t w_end = g->end_ms + SCORER_ESC_WINDOW_MS;
        if (a->timestamp_ms < w_start || a->timestamp_ms > w_end)
            continue;
        for (size_t k = 0; k < a->event_count && k < ALERT_EVENTS_MAX && !escalated; k++) {
            for (size_t m = 0; m < eset_n; m++) {
                if (a->event_ids[k] == eset[m]) {
                    escalated = 1;
                    if (linked_n < SCORER_LINKED_MAX)
                        linked[linked_n++] = a->id;
                    break;
                }
            }
        }
    }

    double f_id = match_kind == SCORER_MATCH_EXACT   ? 1.0
                  : match_kind == SCORER_MATCH_MITRE ? SCORER_MITRE_CREDIT
                                                     : 0.0;

    int64_t first_signal_ms = -1;
    double f_speed = 0.0;
    if (best_signal_ms >= 0) {
        int64_t l = best_signal_ms - g->start_ms;
        if (l < 0)
            l = 0;
        first_signal_ms = l;
        if (l <= SCORER_SPEED_GRACE_MS)
            f_speed = 1.0;
        else
            f_speed = pow(2.0, -((double)(l - SCORER_SPEED_GRACE_MS)) / SCORER_SPEED_HALFLIFE_MS);
    }

    double f_depth = 1.0 - pow(0.5, (double)seen_count);
    double f_conf = best_conf_sig;
    double f_esc = escalated ? 1.0 : 0.0;

    double d = 30.0 * f_id + 20.0 * f_speed + 20.0 * f_depth + 15.0 * f_conf + 15.0 * f_esc;
    if (d < 0.0)
        d = 0.0;
    if (d > 100.0)
        d = 100.0;

    *r = (scorer_result_t){0};
    copy_str(r->technique, sizeof(r->technique), g->technique);
    r->detectability = d;
    r->f_identification = f_id;
    r->f_speed = f_speed;
    r->f_depth = f_depth;
    r->f_confidence = f_conf;
    r->f_escalation = f_esc;
    r->match_kind = match_kind;
    r->first_signal_ms = first_signal_ms;
    r->distinct_rules = (uint8_t)seen_count;
    r->escalated = (uint8_t)escalated;
    r->linked_count = linked_n;
    for (size_t i = 0; i < linked_n; i++)
        r->linked_alert_ids[i] = linked[i];
}

/* Mediane in-place (tri par insertion, tableaux minuscules) ; -1 si vide. */
static int64_t median_of(int64_t *vals, size_t n) {
    if (n == 0)
        return -1;
    for (size_t i = 1; i < n; i++) {
        int64_t key = vals[i];
        size_t j = i;
        while (j > 0 && vals[j - 1] > key) {
            vals[j] = vals[j - 1];
            j--;
        }
        vals[j] = key;
    }
    return vals[n / 2];
}

static void aggregate_by_technique(const gt_action_t *actions, const scorer_result_t *results,
                                   size_t action_count, scorer_report_t *out) {
    out->technique_count = 0;

    for (size_t i = 0; i < action_count; i++) {
        size_t ti = out->technique_count;
        int found = 0;
        for (size_t t = 0; t < out->technique_count; t++) {
            if (strcmp(out->techniques[t].technique, actions[i].technique) == 0) {
                ti = t;
                found = 1;
                break;
            }
        }
        if (!found) {
            if (out->technique_count >= SCORER_TECHNIQUES_MAX)
                continue; /* trop de techniques distinctes : on s'arrete proprement */
            ti = out->technique_count++;
            out->techniques[ti] = (scorer_technique_t){0};
            copy_str(out->techniques[ti].technique, sizeof(out->techniques[ti].technique),
                     actions[i].technique);
            copy_str(out->techniques[ti].mitre, sizeof(out->techniques[ti].mitre),
                     actions[i].mitre);
            out->techniques[ti].d_min = results[i].detectability;
            out->techniques[ti].d_max = results[i].detectability;
        }

        scorer_technique_t *t = &out->techniques[ti];
        double d = results[i].detectability;
        t->runs++;
        if (results[i].match_kind == SCORER_MATCH_EXACT ||
            results[i].match_kind == SCORER_MATCH_MITRE)
            t->runs_identified++;
        if (d < t->d_min)
            t->d_min = d;
        if (d > t->d_max)
            t->d_max = d;
        t->d_mean += d; /* somme pour l'instant, divisee plus bas */
    }

    for (size_t t = 0; t < out->technique_count; t++) {
        scorer_technique_t *tc = &out->techniques[t];
        if (tc->runs > 0)
            tc->d_mean = tc->d_mean / (double)tc->runs;
        tc->unstable = (tc->d_max - tc->d_min) >= SCORER_UNSTABLE_SPREAD ? 1 : 0;

        int64_t signals[SCORER_RESULTS_MAX];
        size_t n = 0;
        for (size_t i = 0; i < action_count; i++) {
            if (strcmp(actions[i].technique, tc->technique) == 0 && results[i].first_signal_ms >= 0)
                signals[n++] = results[i].first_signal_ms;
        }
        tc->median_signal_ms = median_of(signals, n);
    }

    out->global_detectability = 0.0;
    if (out->technique_count > 0) {
        double sum = 0.0;
        for (size_t t = 0; t < out->technique_count; t++)
            sum += out->techniques[t].d_mean;
        out->global_detectability = sum / (double)out->technique_count;
    }
}

int scorer_compute(const char *ground_truth_path, const alert_t *alerts, size_t alert_count,
                   scorer_report_t *out) {
    if (ground_truth_path == NULL || out == NULL)
        return -1;
    if (alert_count > 0 && alerts == NULL)
        return -1;

    *out = (scorer_report_t){0};

    gt_action_t actions[SCORER_RESULTS_MAX];
    size_t action_count = 0;
    uint8_t truncated = 0;
    if (load_actions(ground_truth_path, actions, SCORER_RESULTS_MAX, &action_count, &truncated) !=
        0)
        return -1;
    out->truncated = truncated;

    /* un drapeau par alerte (au moins 1 case, jamais NULL) : 1 une fois appariee a la matrice */
    char *used = calloc(alert_count > 0 ? alert_count : 1, sizeof(char));
    if (used == NULL)
        return -1;

    int64_t total_detection_ms = 0;

    for (size_t i = 0; i < action_count; i++) {
        const gt_action_t *g = &actions[i];

        int idx = -1;
        if (alert_count > 0)
            idx = find_matching_alert(g->technique, g->start_ms, g->end_ms, alerts, alert_count,
                                      used);

        scorer_result_t *r = &out->results[out->result_count++];
        compute_detectability(actions, action_count, i, alerts, alert_count, r);
        r->detected = idx >= 0 ? 1 : 0;
        r->detection_ms = idx >= 0 ? alerts[idx].timestamp_ms - g->start_ms : -1;

        if (idx >= 0) {
            used[idx] = 1;
            out->true_positives++;
            total_detection_ms += alerts[idx].timestamp_ms - g->start_ms;
        } else {
            out->false_negatives++;
        }
    }

    for (size_t i = 0; i < alert_count; i++) {
        if (!used[i])
            out->false_positives++;
    }

    out->mean_detection_ms =
        out->true_positives > 0 ? total_detection_ms / (int64_t)out->true_positives : 0;

    aggregate_by_technique(actions, out->results, action_count, out);

    free(used);
    return 0;
}
