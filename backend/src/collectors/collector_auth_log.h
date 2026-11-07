#ifndef SIEM_COLLECTOR_AUTH_LOG_H
#define SIEM_COLLECTOR_AUTH_LOG_H

#include <siem/collector.h>

int collector_process_auth_line(const char *line, collector_event_cb on_event,
                                collector_reject_cb on_reject, void *ctx);

/* Starts/stops the auth.log tailing thread. Used only by the orchestrator in
 * collector.c, not part of the public siem/collector.h contract. */
int collector_auth_start(collector_event_cb on_event, collector_reject_cb on_reject, void *ctx);
void collector_auth_stop(void);

#endif
