#ifndef SIEM_PARSER_AGENT_JSON_H
#define SIEM_PARSER_AGENT_JSON_H

#include <stddef.h>

#include <siem/event.h>

int parser_parse_agent_json(const char *line, event_t *out_event, char *reason, size_t reason_size);

#endif
