#ifndef SIEM_PARSER_AUTH_LOG_H
#define SIEM_PARSER_AUTH_LOG_H

#include <stddef.h>

#include <siem/event.h>

int parser_parse_auth_log(const char *line, event_t *out_event, char *reason, size_t reason_size);

#endif
