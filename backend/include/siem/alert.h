/*
 * CONTRACT: detection alert.
 * Produced by detection (B), stored by storage (B), read by scorer (B) and api (C).
 * DRAFT, to be agreed on by all three in phase 0.
 */
#ifndef SIEM_ALERT_H
#define SIEM_ALERT_H

#include <stddef.h>
#include <stdint.h>

#include "siem/event.h"

#define ALERT_RULE_MAX 64
#define ALERT_EVENTS_MAX 32

typedef struct {
    int64_t id;                /* assigned by storage, 0 until stored */
    char rule[ALERT_RULE_MAX]; /* technique name, e.g. "ssh_bruteforce" */
    int64_t timestamp_ms;      /* when the alert was raised */
    event_severity_t severity;
    double confidence; /* 0.0 to 1.0 */
    int64_t event_ids[ALERT_EVENTS_MAX];
    size_t event_count;
    int64_t chain_id; /* 0 when not part of a correlated chain */
} alert_t;

#endif /* SIEM_ALERT_H */
