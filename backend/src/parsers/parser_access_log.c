#include "parser_access_log.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

/* Le corps d'une requete (upload, XML...) depasse facilement EVENT_FIELD_MAX
 * (128, pense pour une IP ou un chemin) avant meme d'atteindre la charge
 * utile : sa propre marge, empruntee a details_json qui en a largement
 * (EVENT_DETAILS_MAX = 1024). */
#define ACCESS_LOG_BODY_MAX 512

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

static int month_number(const char *name) {
    static const char *const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

    for (int i = 0; i < 12; i++) {
        if (strncmp(name, months[i], 3) == 0) {
            return i + 1;
        }
    }

    return -1;
}

/* Parses nginx's "combined" date: "DD/Mon/YYYY:HH:MM:SS +ZZZZ". The lab only
 * ever produces the +0000 offset. */
static int parse_timestamp_ms(const char *text, int64_t *out_ms) {
    struct tm tm_value = {0};
    char month_name[4] = {0};
    char offset_sign = '+';
    int offset_hhmm = 0;
    time_t seconds;

    int matched =
        sscanf(text, "%d/%3c/%d:%d:%d:%d %c%d", &tm_value.tm_mday, month_name, &tm_value.tm_year,
               &tm_value.tm_hour, &tm_value.tm_min, &tm_value.tm_sec, &offset_sign, &offset_hhmm);
    if (matched != 8) {
        return -1;
    }

    tm_value.tm_mon = month_number(month_name) - 1;
    if (tm_value.tm_mon < 0) {
        return -1;
    }
    tm_value.tm_year -= 1900;

    seconds = timegm(&tm_value);
    if (seconds == (time_t)-1) {
        return -1;
    }

    int64_t offset_s = (offset_hhmm / 100) * 3600 + (offset_hhmm % 100) * 60;
    if (offset_sign == '+') {
        seconds -= offset_s;
    } else {
        seconds += offset_s;
    }

    *out_ms = (int64_t)seconds * 1000;
    return 0;
}

/* Parses the added "[$msec]" field: epoch seconds with up to 3 decimal
 * digits of milliseconds ("1794060198.823"). $time_local alone only has a
 * 1-second resolution (contracts/lab.md), too coarse to score a fast web
 * attack precisely. */
static int parse_msec_ms(const char *text, int64_t *out_ms) {
    long seconds = 0;
    long milliseconds = 0;

    if (sscanf(text, "%ld.%3ld", &seconds, &milliseconds) != 2) {
        return -1;
    }

    *out_ms = (int64_t)seconds * 1000 + milliseconds;
    return 0;
}

/* Finds the request body, the last "..." field added to the log format
 * (contracts/lab.md). nginx escapes any literal '"' in a logged field as
 * \x22, so a raw '"' in the line can only be a field delimiter: the nearest
 * one before the trailing quote is always the opening one. */
static int extract_last_quoted_field(const char *line, char *out, size_t out_size) {
    size_t len = strlen(line);
    if (len == 0 || line[len - 1] != '"') {
        return -1;
    }

    size_t end = len - 1;
    size_t start = end;
    while (start > 0 && line[start - 1] != '"') {
        start--;
    }
    if (start == 0 || line[start - 1] != '"') {
        return -1;
    }

    size_t n = end - start;
    if (n >= out_size) {
        n = out_size - 1;
    }
    memcpy(out, line + start, n);
    out[n] = '\0';
    return 0;
}

/* Escapes '"' and '\\' so `body` can sit inside a JSON string in
 * details_json without breaking it; truncates (not expected in practice,
 * nginx's own buffering already bounds the body size). */
static void json_escape_into(char *dst, size_t dst_size, const char *src) {
    size_t i = 0;
    for (size_t j = 0; src[j] != '\0' && i + 2 < dst_size; j++) {
        if (src[j] == '"' || src[j] == '\\') {
            dst[i++] = '\\';
        }
        dst[i++] = src[j];
    }
    dst[i] = '\0';
}

int parser_parse_access_log(const char *line, event_t *out_event, char *reason,
                            size_t reason_size) {
    char ip[64];
    char timestamp_text[40];
    char msec_text[32];
    char method[16];
    char path[EVENT_FIELD_MAX];
    char proto[16];
    int status = 0;
    long size = 0;
    int64_t timestamp_ms;
    int written;

    if (reason != NULL && reason_size > 0) {
        reason[0] = '\0';
    }

    if (line == NULL || out_event == NULL) {
        return set_reason(reason, reason_size, "null parser argument");
    }

    int matched = sscanf(line, "%63s - %*s [%39[^]]] [%31[^]]] \"%15s %127[^ ] %15[^\"]\" %d %ld",
                         ip, timestamp_text, msec_text, method, path, proto, &status, &size);
    (void)proto;
    if (matched != 8) {
        return set_reason(reason, reason_size, "not an nginx lab_combined access.log line");
    }

    if (parse_msec_ms(msec_text, &timestamp_ms) != 0 &&
        parse_timestamp_ms(timestamp_text, &timestamp_ms) != 0) {
        return set_reason(reason, reason_size, "invalid access.log timestamp");
    }

    char body[ACCESS_LOG_BODY_MAX] = "";
    (void)extract_last_quoted_field(line, body, sizeof(body));

    memset(out_event, 0, sizeof(*out_event));
    out_event->source = SOURCE_WEB;
    out_event->type = EVENT_HTTP_REQUEST;
    out_event->severity = SEVERITY_INFO;
    out_event->timestamp_ms = timestamp_ms;

    if (copy_string(out_event->raw, sizeof(out_event->raw), line) != 0) {
        return set_reason(reason, reason_size, "access.log line is too long");
    }

    if (copy_string(out_event->actor, sizeof(out_event->actor), ip) != 0) {
        return set_reason(reason, reason_size, "access.log actor is too long");
    }

    if (copy_string(out_event->target, sizeof(out_event->target), path) != 0) {
        return set_reason(reason, reason_size, "access.log target is too long");
    }

    if (copy_string(out_event->http_body, sizeof(out_event->http_body), body) != 0) {
        return set_reason(reason, reason_size, "access.log body is too long");
    }

    char escaped_body[ACCESS_LOG_BODY_MAX];
    json_escape_into(escaped_body, sizeof(escaped_body), body);

    written = snprintf(out_event->details_json, sizeof(out_event->details_json),
                       "{\"method\":\"%s\",\"status\":%d,\"size\":%ld,\"body\":\"%s\"}", method,
                       status, size, escaped_body);
    if (written < 0 || (size_t)written >= sizeof(out_event->details_json)) {
        return set_reason(reason, reason_size, "access.log details are too long");
    }

    return 0;
}
