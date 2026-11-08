#include "parser_tcpdump_data.h"

#include <stdio.h>
#include <string.h>

static int set_reason(char *reason, size_t reason_size, const char *message) {
    if (reason != NULL && reason_size > 0) {
        (void)snprintf(reason, reason_size, "%s", message);
    }

    return -1;
}

static int copy_string(char *destination, size_t destination_size, const char *source,
                       size_t source_length) {
    if (destination == NULL || destination_size == 0 || source_length >= destination_size) {
        return -1;
    }

    memcpy(destination, source, source_length);
    destination[source_length] = '\0';
    return 0;
}

/* Splits an "ip.port" tcpdump token (e.g. "172.20.0.3.32871") at its LAST
 * dot: the IPv4 address itself has three dots of its own. */
static int split_ip_port(const char *token, size_t token_length, char *ip, size_t ip_size,
                         int *port) {
    const char *last_dot = NULL;

    for (size_t i = 0; i < token_length; i++) {
        if (token[i] == '.') {
            last_dot = token + i;
        }
    }
    if (last_dot == NULL) {
        return -1;
    }

    size_t ip_length = (size_t)(last_dot - token);
    if (copy_string(ip, ip_size, token, ip_length) != 0) {
        return -1;
    }

    char port_text[16];
    size_t port_length = token_length - ip_length - 1;
    if (copy_string(port_text, sizeof(port_text), last_dot + 1, port_length) != 0) {
        return -1;
    }

    char *end;
    long value = strtol(port_text, &end, 10);
    if (end == port_text || *end != '\0' || value < 0 || value > 65535) {
        return -1;
    }

    *port = (int)value;
    return 0;
}

int parser_parse_tcpdump_data_line(const char *line, event_t *out_event, char *reason,
                                   size_t reason_size) {
    if (reason != NULL && reason_size > 0) {
        reason[0] = '\0';
    }

    if (line == NULL || out_event == NULL) {
        return set_reason(reason, reason_size, "null parser argument");
    }

    long seconds;
    long milliseconds;
    int matched = sscanf(line, "%ld.%3ld", &seconds, &milliseconds);
    if (matched != 2) {
        return set_reason(reason, reason_size, "missing tcpdump timestamp");
    }

    const char *ip_marker = strstr(line, " IP ");
    if (ip_marker == NULL) {
        return set_reason(reason, reason_size, "not a tcpdump IPv4 line");
    }

    const char *src_start = ip_marker + 4;
    const char *arrow = strstr(src_start, " > ");
    if (arrow == NULL) {
        return set_reason(reason, reason_size, "missing source/destination separator");
    }

    const char *dst_start = arrow + 3;
    const char *colon = strchr(dst_start, ':');
    if (colon == NULL) {
        return set_reason(reason, reason_size, "missing destination terminator");
    }

    /* "Flags [P]" or "Flags [P.]" carries data; anything else (a bare SYN,
     * a SYN-ACK, a plain ACK with no payload...) is not this signal. */
    if (strncmp(colon, ": Flags [P", 10) != 0) {
        return set_reason(reason, reason_size, "not a data-carrying packet");
    }

    char src_ip[EVENT_FIELD_MAX];
    int src_port;
    if (split_ip_port(src_start, (size_t)(arrow - src_start), src_ip, sizeof(src_ip), &src_port) !=
        0) {
        return set_reason(reason, reason_size, "malformed source address");
    }

    char dst_ip[EVENT_FIELD_MAX];
    int dst_port;
    if (split_ip_port(dst_start, (size_t)(colon - dst_start), dst_ip, sizeof(dst_ip), &dst_port) !=
        0) {
        return set_reason(reason, reason_size, "malformed destination address");
    }

    memset(out_event, 0, sizeof(*out_event));
    out_event->timestamp_ms = (int64_t)seconds * 1000 + milliseconds;
    out_event->source = SOURCE_NETWORK;
    out_event->type = EVENT_SERVICE_RESPONSE;
    out_event->severity = SEVERITY_INFO;

    if (copy_string(out_event->raw, sizeof(out_event->raw), line, strlen(line)) != 0) {
        return set_reason(reason, reason_size, "line is too long");
    }

    /* `actor` est celui qui recoit les donnees (le pair distant, l'eventuel
     * scanneur) ; `target` est le service qui a repondu (source du paquet). */
    if (copy_string(out_event->actor, sizeof(out_event->actor), dst_ip, strlen(dst_ip)) != 0) {
        return set_reason(reason, reason_size, "actor is too long");
    }

    int written = snprintf(out_event->target, sizeof(out_event->target), "%s:%d", src_ip, src_port);
    if (written < 0 || (size_t)written >= sizeof(out_event->target)) {
        return set_reason(reason, reason_size, "target is too long");
    }

    (void)snprintf(out_event->details_json, sizeof(out_event->details_json),
                   "{\"src_port\":%d,\"dest_port\":%d}", src_port, dst_port);

    return 0;
}
