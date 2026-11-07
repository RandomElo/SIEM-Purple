#ifndef SIEM_COLLECTOR_AGENT_JSON_H
#define SIEM_COLLECTOR_AGENT_JSON_H

#include <siem/collector.h>

int collector_process_agent_line(const char *line, collector_event_cb on_event,
                                 collector_reject_cb on_reject, void *ctx);

/* Starts/stops the agent.jsonl tailing thread. Used only by the orchestrator
 * in collector.c, not part of the public siem/collector.h contract. */
int collector_agent_start(collector_event_cb on_event, collector_reject_cb on_reject, void *ctx);
void collector_agent_stop(void);

#endif