/*
 * CONTRACT: raw line no parser could normalize (contracts/api.md,
 * GET /api/rejected). Produced by collectors (A), stored by storage (B), read
 * by api (C).
 */
#ifndef SIEM_REJECTED_H
#define SIEM_REJECTED_H

#include <stdint.h>

#include "siem/event.h"

#define REJECTED_REASON_MAX 128

typedef struct {
    int64_t id;           /* assigned by storage, 0 until stored */
    int64_t timestamp_ms; /* reception time by the collector, Unix epoch ms UTC */
    event_source_t source;
    char raw[EVENT_RAW_MAX];          /* original raw line */
    char reason[REJECTED_REASON_MAX]; /* short parser explanation, English */
} rejected_line_t;

#endif /* SIEM_REJECTED_H */
