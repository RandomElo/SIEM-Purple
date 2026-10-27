#ifndef SIEM_COLLECTOR_AGENT_JSON_H
#define SIEM_COLLECTOR_AGENT_JSON_H

#include <siem/collector.h>

int collector_process_agent_line(const char *line, collector_event_cb on_event,
                                 collector_reject_cb on_reject, void *ctx);

#endif