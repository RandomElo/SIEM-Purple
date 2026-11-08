/*
 * CONTRACT: scorer public interface.
 * Implemented by scorer (B), called by api (C).
 * DRAFT, to be agreed on by all three in phase 0.
 */
#ifndef SIEM_SCORER_H
#define SIEM_SCORER_H

#include <stddef.h>
#include <stdint.h>

#include "siem/alert.h"

#define SCORER_TECHNIQUE_MAX 64
#define SCORER_RESULTS_MAX 128
#define SCORER_TECHNIQUES_MAX 64
#define SCORER_LINKED_MAX 8

/* Comment la meilleure alerte rattachee a une action identifie la technique
 * (voir detectability, plus bas, et backend/src/scorer/CLAUDE.md) : EXACT
 * (meme regle), MITRE (meme id MITRE, famille reconnue), INDIRECT (une
 * alerte est bien rattachee par acteur/temps mais ni la regle ni le MITRE ne
 * correspondent), NONE (aucune alerte de detection rattachee). */
typedef enum {
    SCORER_MATCH_NONE = 0,
    SCORER_MATCH_INDIRECT,
    SCORER_MATCH_MITRE,
    SCORER_MATCH_EXACT
} scorer_match_kind_t;

typedef struct {
    char technique[SCORER_TECHNIQUE_MAX];
    int detected;         /* 1 if matched by an alert, 0 otherwise */
    int64_t detection_ms; /* delay between action start and alert, -1 if missed */

    /* Detectabilite (0 a 100) : voir backend/src/scorer/CLAUDE.md pour la
     * formule complete. Une seule action de la verite terrain -> un seul
     * score ; l'agregation par technique est dans scorer_technique_t. */
    double detectability;
    double f_identification; /* 0 a 1, poids 30 */
    double f_speed;          /* 0 a 1, poids 20 */
    double f_depth;          /* 0 a 1, poids 20 */
    double f_confidence;     /* 0 a 1, poids 15 */
    double f_escalation;     /* 0 a 1, poids 15 */

    scorer_match_kind_t match_kind;
    int64_t first_signal_ms; /* delai avant la 1ere alerte rattachee, -1 si aucune */
    uint8_t distinct_rules;  /* nb de regles distinctes rattachees (profondeur) */
    uint8_t escalated;       /* 1 si un risk_incident/attack_chain rattache */
    int64_t linked_alert_ids[SCORER_LINKED_MAX];
    size_t linked_count;
} scorer_result_t;

/* Detectabilite agregee d'une technique relancee une ou plusieurs fois dans
 * la journee. */
typedef struct {
    char technique[SCORER_TECHNIQUE_MAX];
    char mitre[ALERT_MITRE_MAX];
    size_t runs;            /* nombre de lancements (lignes de verite terrain) */
    size_t runs_identified; /* parmi eux, combien ont match_kind EXACT ou MITRE */
    double d_mean;
    double d_min;
    double d_max;
    int64_t median_signal_ms; /* mediane des first_signal_ms >= 0, -1 si aucun */
    uint8_t unstable;         /* 1 si d_max - d_min >= 30 points */
} scorer_technique_t;

typedef struct {
    size_t true_positives;
    size_t false_negatives;
    size_t false_positives;
    int64_t mean_detection_ms;
    scorer_result_t results[SCORER_RESULTS_MAX];
    size_t result_count;

    scorer_technique_t techniques[SCORER_TECHNIQUES_MAX];
    size_t technique_count;
    double global_detectability; /* moyenne des d_mean, par technique (pas par run) */
    uint8_t truncated;           /* 1 si la verite terrain depasse SCORER_RESULTS_MAX lignes */
} scorer_report_t;

/* Compares a ground truth file (contracts/ground-truth.md format) with the
 * given alerts. Returns 0 on success, negative on error. */
int scorer_compute(const char *ground_truth_path, const alert_t *alerts, size_t alert_count,
                   scorer_report_t *out);

#endif /* SIEM_SCORER_H */
