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

typedef struct {
    char technique[SCORER_TECHNIQUE_MAX];
    int detected;         /* 1 if matched by an alert, 0 otherwise */
    int64_t detection_ms; /* delay between action start and alert, -1 if missed */
} scorer_result_t;

typedef struct {
    size_t true_positives;
    size_t false_negatives;
    size_t false_positives;
    int64_t mean_detection_ms;
    scorer_result_t results[SCORER_RESULTS_MAX];
    size_t result_count;
} scorer_report_t;

/* Compares a ground truth file (contracts/ground-truth.md format) with the
 * given alerts. Returns 0 on success, negative on error. */
int scorer_compute(const char *ground_truth_path, const alert_t *alerts, size_t alert_count,
                   scorer_report_t *out);

#endif /* SIEM_SCORER_H */
