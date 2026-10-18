/*
 * CONTRACT: collectors public interface.
 * Implemented by collectors (A), called by app (C).
 * DRAFT, to be agreed on by all three in phase 0.
 */
#ifndef SIEM_COLLECTOR_H
#define SIEM_COLLECTOR_H

#include "siem/event.h"
#include "siem/rejected.h"

/* Called once per normalized event. May be called from a collector thread:
 * the receiver is responsible for synchronization. */
typedef void (*collector_event_cb)(const event_t *event, void *ctx);

/* Called once per raw line no parser understood, same threading rules. */
typedef void (*collector_reject_cb)(const rejected_line_t *line, void *ctx);

/* Starts every enabled collector; both callbacks receive ctx. Returns 0 on
 * success, negative on error. */
int collector_start_all(collector_event_cb on_event, collector_reject_cb on_reject, void *ctx);

/* Stops every collector and waits for their threads to finish. */
void collector_stop_all(void);

#endif /* SIEM_COLLECTOR_H */
