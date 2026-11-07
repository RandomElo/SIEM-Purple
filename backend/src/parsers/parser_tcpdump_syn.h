#ifndef SIEM_PARSER_TCPDUMP_SYN_H
#define SIEM_PARSER_TCPDUMP_SYN_H

#include <stddef.h>

#include <siem/event.h>

/* Parses one line of the network sensor's log: tcpdump's default text
 * output, filtered to bare SYN probes only (see lab/sensor/ and
 * contracts/lab.md). Example:
 *   "1794065993.824869 IP 172.20.0.3.32871 > 172.20.0.2.22: Flags [S], ..." */
int parser_parse_tcpdump_syn_line(const char *line, event_t *out_event, char *reason,
                                  size_t reason_size);

#endif
