/* Scoreur : confronte la verite terrain (JSONL) aux alertes du SIEM et produit
 * la matrice de confusion.
 *
 * Appariement (choix d'equipe, laisse "a trancher" par le contrat) :
 * une alerte matche une action si meme technique (alert.rule == technique) ET
 * l'alerte tombe dans [start_ms, end_ms + tolerance]. On ne matche pas sur l'IP
 * car alert_t ne la contient pas (elle est dans les events references).
 *
 * - action appariee            -> vrai positif, temps de detection = alerte - start_ms
 * - action non appariee        -> faux negatif (technique furtive)
 * - alerte appariee a aucune   -> faux positif
 */
#include "siem/scorer.h"

#include <cjson/cJSON.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCORER_MATCH_TOLERANCE_MS 5000 /* marge apres la fin de l'action */
#define SCORER_LINE_MAX 8192

/* Copie bornee avec '\0' garanti (sans strcpy, non borne). */
static void copy_str(char *dst, size_t dstsize, const char *src) {
    size_t i = 0;
    for (; i + 1 < dstsize && src[i] != '\0'; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

/* Cherche une alerte encore libre qui matche l'action. Retourne son index, ou -1.
 * N'est appelee que lorsqu'il y a au moins une alerte (alerts et used non NULL). */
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

int scorer_compute(const char *ground_truth_path, const alert_t *alerts, size_t alert_count,
                   scorer_report_t *out) {
    if (ground_truth_path == NULL || out == NULL)
        return -1;
    if (alert_count > 0 && alerts == NULL)
        return -1;

    *out = (scorer_report_t){0};

    FILE *f = fopen(ground_truth_path, "r");
    if (f == NULL)
        return -1;

    /* un drapeau par alerte (au moins 1 case, jamais NULL) : 1 une fois appariee */
    char *used = calloc(alert_count > 0 ? alert_count : 1, sizeof(char));
    if (used == NULL) {
        fclose(f);
        return -1;
    }

    int64_t total_detection_ms = 0;
    char line[SCORER_LINE_MAX];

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

        int64_t start_ms = (int64_t)start->valuedouble;
        int64_t end_ms = (int64_t)end->valuedouble;

        int idx = -1;
        if (alert_count > 0)
            idx = find_matching_alert(technique->valuestring, start_ms, end_ms, alerts, alert_count,
                                      used);

        if (out->result_count < SCORER_RESULTS_MAX) {
            scorer_result_t *r = &out->results[out->result_count++];
            *r = (scorer_result_t){0};
            copy_str(r->technique, sizeof(r->technique), technique->valuestring);
            r->detected = idx >= 0 ? 1 : 0;
            r->detection_ms = idx >= 0 ? alerts[idx].timestamp_ms - start_ms : -1;
        }

        if (idx >= 0) {
            used[idx] = 1;
            out->true_positives++;
            total_detection_ms += alerts[idx].timestamp_ms - start_ms;
        } else {
            out->false_negatives++;
        }

        cJSON_Delete(json);
    }
    fclose(f);

    /* toute alerte jamais appariee est une fausse alerte */
    for (size_t i = 0; i < alert_count; i++) {
        if (!used[i])
            out->false_positives++;
    }

    out->mean_detection_ms =
        out->true_positives > 0 ? total_detection_ms / (int64_t)out->true_positives : 0;

    free(used);
    return 0;
}
