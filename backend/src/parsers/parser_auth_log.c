#include "parser_auth_log.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define PARSER_PROGRAM "sshd"

static int set_reason(char *reason, size_t reason_size, const char *message) {
    if (reason != NULL && reason_size > 0) {
        (void)snprintf(reason, reason_size, "%s", message);
    }

    return -1;
}

static int copy_string(char *destination, size_t destination_size, const char *source) {
    int written;

    if (destination == NULL || destination_size == 0 || source == NULL) {
        return -1;
    }

    written = snprintf(destination, destination_size, "%s", source);
    if (written < 0 || (size_t)written >= destination_size) {
        return -1;
    }

    return 0;
}

/* Parses the rsyslog RFC3339 timestamp the lab's auth.log uses:
 * "YYYY-MM-DDTHH:MM:SS.ffffff+00:00". Only the UTC offset is supported (the
 * lab never produces another one), fractional seconds are truncated to ms. */
static int parse_timestamp_ms(const char *text, int64_t *out_ms) {
    struct tm tm_value = {0};
    int microseconds = 0;
    int offset_hours = 0;
    int offset_minutes = 0;
    char offset_sign = '+';
    time_t seconds;

    int matched = sscanf(text, "%d-%d-%dT%d:%d:%d.%d%c%d:%d", &tm_value.tm_year, &tm_value.tm_mon,
                         &tm_value.tm_mday, &tm_value.tm_hour, &tm_value.tm_min, &tm_value.tm_sec,
                         &microseconds, &offset_sign, &offset_hours, &offset_minutes);
    if (matched != 10) {
        return -1;
    }

    tm_value.tm_year -= 1900;
    tm_value.tm_mon -= 1;

    seconds = timegm(&tm_value);
    if (seconds == (time_t)-1) {
        return -1;
    }

    int64_t offset_s = (offset_hours * 3600 + offset_minutes * 60);
    if (offset_sign == '+') {
        seconds -= offset_s;
    } else {
        seconds += offset_s;
    }

    *out_ms = (int64_t)seconds * 1000 + microseconds / 1000;
    return 0;
}

/* Splits "<timestamp> <host> sshd[<pid>]: <message>" into the timestamp text
 * and the message that follows "sshd[<pid>]: ". Lines from another program,
 * or without that shape, are not ours to parse. */
static const char *find_sshd_message(const char *line, char *timestamp_text,
                                     size_t timestamp_text_size) {
    const char *space = strchr(line, ' ');
    const char *program;
    const char *colon;
    size_t timestamp_length;

    if (space == NULL) {
        return NULL;
    }

    timestamp_length = (size_t)(space - line);
    if (timestamp_length >= timestamp_text_size) {
        return NULL;
    }
    memcpy(timestamp_text, line, timestamp_length);
    timestamp_text[timestamp_length] = '\0';

    program = strstr(space + 1, PARSER_PROGRAM "[");
    if (program == NULL) {
        return NULL;
    }

    colon = strstr(program, "]: ");
    if (colon == NULL) {
        return NULL;
    }

    return colon + 3;
}

static int parse_ip_and_port(const char *message, const char *from_keyword, char *ip,
                             size_t ip_size, int *port) {
    const char *from = strstr(message, from_keyword);

    if (from == NULL) {
        return -1;
    }

    char ip_buffer[64];
    if (sscanf(from + strlen(from_keyword), "%63s port %d", ip_buffer, port) != 2) {
        return -1;
    }

    return copy_string(ip, ip_size, ip_buffer);
}

static int build_auth_event(const char *line, const char *message, event_type_t type,
                            const char *user, const char *ip, int port, event_t *out_event,
                            char *reason, size_t reason_size) {
    int written;

    memset(out_event, 0, sizeof(*out_event));
    out_event->source = SOURCE_AUTH;
    out_event->type = type;
    out_event->severity = (type == EVENT_AUTH_FAIL) ? SEVERITY_LOW : SEVERITY_INFO;

    if (copy_string(out_event->raw, sizeof(out_event->raw), line) != 0) {
        return set_reason(reason, reason_size, "auth.log line is too long");
    }

    if (copy_string(out_event->actor, sizeof(out_event->actor), ip) != 0) {
        return set_reason(reason, reason_size, "auth.log actor is too long");
    }

    written = snprintf(out_event->target, sizeof(out_event->target), "ssh:%d", port);
    if (written < 0 || (size_t)written >= sizeof(out_event->target)) {
        return set_reason(reason, reason_size, "auth.log target is too long");
    }

    written = snprintf(out_event->details_json, sizeof(out_event->details_json),
                       "{\"user\":\"%s\",\"port\":%d,\"message\":\"%s\"}", user, port, message);
    if (written < 0 || (size_t)written >= (int)sizeof(out_event->details_json)) {
        return set_reason(reason, reason_size, "auth.log details are too long");
    }

    if (copy_string(out_event->user_name, sizeof(out_event->user_name), user) != 0) {
        return set_reason(reason, reason_size, "auth.log user is too long");
    }

    return 0;
}

int parser_parse_auth_log(const char *line, event_t *out_event, char *reason, size_t reason_size) {
    char timestamp_text[64];
    int64_t timestamp_ms;
    const char *message;
    char user[EVENT_FIELD_MAX];
    char ip[64];
    int port = 0;
    event_type_t type;

    if (reason != NULL && reason_size > 0) {
        reason[0] = '\0';
    }

    if (line == NULL || out_event == NULL) {
        return set_reason(reason, reason_size, "null parser argument");
    }

    message = find_sshd_message(line, timestamp_text, sizeof(timestamp_text));
    if (message == NULL) {
        return set_reason(reason, reason_size, "not an sshd auth.log line");
    }

    if (parse_timestamp_ms(timestamp_text, &timestamp_ms) != 0) {
        return set_reason(reason, reason_size, "invalid auth.log timestamp");
    }

#define PREFIX_FAILED_INVALID "Failed password for invalid user "
#define PREFIX_FAILED "Failed password for "
#define PREFIX_ACCEPTED "Accepted password for "

    if (strncmp(message, PREFIX_FAILED_INVALID, strlen(PREFIX_FAILED_INVALID)) == 0) {
        type = EVENT_AUTH_FAIL;
        if (sscanf(message + strlen(PREFIX_FAILED_INVALID), "%127s", user) != 1 ||
            parse_ip_and_port(message, "from ", ip, sizeof(ip), &port) != 0) {
            return set_reason(reason, reason_size, "malformed failed password line");
        }
    } else if (strncmp(message, PREFIX_FAILED, strlen(PREFIX_FAILED)) == 0) {
        type = EVENT_AUTH_FAIL;
        if (sscanf(message + strlen(PREFIX_FAILED), "%127s", user) != 1 ||
            parse_ip_and_port(message, "from ", ip, sizeof(ip), &port) != 0) {
            return set_reason(reason, reason_size, "malformed failed password line");
        }
    } else if (strncmp(message, PREFIX_ACCEPTED, strlen(PREFIX_ACCEPTED)) == 0) {
        type = EVENT_AUTH_SUCCESS;
        if (sscanf(message + strlen(PREFIX_ACCEPTED), "%127s", user) != 1 ||
            parse_ip_and_port(message, "from ", ip, sizeof(ip), &port) != 0) {
            return set_reason(reason, reason_size, "malformed accepted password line");
        }
    } else {
        return set_reason(reason, reason_size, "non-auth-outcome sshd line");
    }

    if (build_auth_event(line, message, type, user, ip, port, out_event, reason, reason_size) !=
        0) {
        return -1;
    }

    out_event->timestamp_ms = timestamp_ms;
    return 0;
}
