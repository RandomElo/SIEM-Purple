#include "parser_agent_json.h"

#include <stdio.h>
#include <string.h>

#include <cjson/cJSON.h>

#define PARSER_REASON_MAX 128

static int set_reason(char *reason, size_t reason_size, const char *message) {
    if (reason == NULL || reason_size == 0) {
        return -1;
    }

    (void)snprintf(reason, reason_size, "%s", message);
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

static cJSON *required_item(const cJSON *object, const char *name,
                            cJSON_bool (*is_type)(const cJSON *)) {
    cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);

    if (item == NULL || !is_type(item)) {
        return NULL;
    }

    return item;
}

static int serialize_details(const cJSON *json, char *destination, size_t destination_size) {
    char *serialized;
    int result;

    serialized = cJSON_PrintUnformatted(json);
    if (serialized == NULL) {
        return -1;
    }

    result = copy_string(destination, destination_size, serialized);
    cJSON_free(serialized);

    return result;
}

static int parse_new_process(const cJSON *json, event_t *event, char *reason, size_t reason_size) {
    cJSON *host;
    cJSON *pid;
    cJSON *ppid;
    cJSON *user;
    cJSON *exe;
    cJSON *cmdline;

    host = required_item(json, "host", cJSON_IsString);
    pid = required_item(json, "pid", cJSON_IsNumber);
    ppid = required_item(json, "ppid", cJSON_IsNumber);
    user = required_item(json, "user", cJSON_IsString);
    exe = required_item(json, "exe", cJSON_IsString);
    cmdline = required_item(json, "cmdline", cJSON_IsString);

    if (host == NULL || pid == NULL || ppid == NULL || user == NULL || exe == NULL ||
        cmdline == NULL) {
        return set_reason(reason, reason_size, "missing new_process field");
    }

    if (copy_string(event->actor, sizeof(event->actor), host->valuestring) != 0 ||
        copy_string(event->target, sizeof(event->target), exe->valuestring) != 0 ||
        copy_string(event->process_executable, sizeof(event->process_executable),
                    exe->valuestring) != 0) {
        return set_reason(reason, reason_size, "new_process field is too long");
    }

    event->type = EVENT_NEW_PROCESS;
    event->severity = SEVERITY_INFO;

    if (serialize_details(json, event->details_json, sizeof(event->details_json)) != 0) {
        return set_reason(reason, reason_size, "new_process details are too long");
    }

    return 0;
}

static int parse_outbound_connection(const cJSON *json, event_t *event, char *reason,
                                     size_t reason_size) {
    cJSON *pid;
    cJSON *proc;
    cJSON *dest_ip;
    cJSON *dest_port;
    cJSON *proto;
    int written;

    pid = required_item(json, "pid", cJSON_IsNumber);
    proc = required_item(json, "proc", cJSON_IsString);
    dest_ip = required_item(json, "dest_ip", cJSON_IsString);
    dest_port = required_item(json, "dest_port", cJSON_IsNumber);
    proto = required_item(json, "proto", cJSON_IsString);

    if (pid == NULL || proc == NULL || dest_ip == NULL || dest_port == NULL || proto == NULL) {
        return set_reason(reason, reason_size, "missing outbound_conn field");
    }

    if (copy_string(event->actor, sizeof(event->actor), proc->valuestring) != 0) {
        return set_reason(reason, reason_size, "outbound_conn process is too long");
    }

    written = snprintf(event->target, sizeof(event->target), "%s:%d", dest_ip->valuestring,
                       dest_port->valueint);
    if (written < 0 || (size_t)written >= sizeof(event->target)) {
        return set_reason(reason, reason_size, "outbound_conn target is too long");
    }

    event->type = EVENT_OUTBOUND_CONN;
    event->severity = SEVERITY_LOW;

    if (serialize_details(json, event->details_json, sizeof(event->details_json)) != 0) {
        return set_reason(reason, reason_size, "outbound_conn details are too long");
    }

    return 0;
}

int parser_parse_agent_json(const char *line, event_t *out_event, char *reason,
                            size_t reason_size) {
    cJSON *json;
    cJSON *type;
    cJSON *timestamp_ms;
    int result;

    if (reason != NULL && reason_size > 0) {
        reason[0] = '\0';
    }

    if (line == NULL || out_event == NULL) {
        return set_reason(reason, reason_size, "null parser argument");
    }

    if (copy_string(out_event->raw, sizeof(out_event->raw), line) != 0) {
        return set_reason(reason, reason_size, "raw line is too long");
    }

    json = cJSON_Parse(line);
    if (json == NULL || !cJSON_IsObject(json)) {
        cJSON_Delete(json);
        return set_reason(reason, reason_size, "invalid JSON object");
    }

    type = required_item(json, "type", cJSON_IsString);
    timestamp_ms = required_item(json, "timestamp_ms", cJSON_IsNumber);

    if (type == NULL || timestamp_ms == NULL || timestamp_ms->valuedouble < 0) {
        cJSON_Delete(json);
        return set_reason(reason, reason_size, "missing or invalid common field");
    }

    memset(out_event, 0, sizeof(*out_event));
    out_event->timestamp_ms = (int64_t)timestamp_ms->valuedouble;
    out_event->source = SOURCE_AGENT;

    if (copy_string(out_event->raw, sizeof(out_event->raw), line) != 0) {
        cJSON_Delete(json);
        return set_reason(reason, reason_size, "raw line is too long");
    }

    if (strcmp(type->valuestring, "new_process") == 0) {
        result = parse_new_process(json, out_event, reason, reason_size);
    } else if (strcmp(type->valuestring, "outbound_conn") == 0) {
        result = parse_outbound_connection(json, out_event, reason, reason_size);
    } else {
        result = set_reason(reason, reason_size, "unsupported agent event type");
    }

    cJSON_Delete(json);
    return result;
}
