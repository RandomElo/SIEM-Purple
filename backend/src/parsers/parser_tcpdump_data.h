#ifndef SIEM_PARSER_TCPDUMP_DATA_H
#define SIEM_PARSER_TCPDUMP_DATA_H

#include <stddef.h>

#include <siem/event.h>

/* Parses one line of the network sensor's log: tcpdump's default text
 * output, filtered to OUTBOUND packets carrying data (PSH flag) from the
 * target itself (-Q out, see lab/sensor/ and contracts/lab.md) - the source
 * is always the target, the destination the remote peer. A target that
 * pushes data back means the TCP connection actually completed - something
 * a half-open SYN scan (port_scan) never does, which is what tells a
 * version/service scan apart from a plain port scan on the same open port.
 * Example:
 *   "1794065994.120000 IP 172.20.0.2.22 > 172.20.0.3.32871: Flags [P.], ..." */
int parser_parse_tcpdump_data_line(const char *line, event_t *out_event, char *reason,
                                   size_t reason_size);

#endif
