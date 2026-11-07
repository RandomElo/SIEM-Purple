#ifndef SIEM_COLLECTOR_NETWORK_LOG_H
#define SIEM_COLLECTOR_NETWORK_LOG_H

#include <siem/collector.h>

int collector_process_network_log_line(const char *line, collector_event_cb on_event,
                                       collector_reject_cb on_reject, void *ctx);

/* Tails one network sensor log file (lab/sensor/, see contracts/lab.md).
 * Unlike the single-source collectors, this one may be started more than
 * once (one call per target, e.g. ssh and web), each on its own thread;
 * every call returns its own handle. NULL on failure. */
typedef struct collector_network_log_handle collector_network_log_handle_t;

collector_network_log_handle_t *collector_network_log_start(const char *path,
                                                            collector_event_cb on_event,
                                                            collector_reject_cb on_reject,
                                                            void *ctx);
void collector_network_log_stop(collector_network_log_handle_t *handle);

#endif
