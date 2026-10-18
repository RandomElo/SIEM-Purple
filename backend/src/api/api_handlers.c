#include "api_handlers.h"

#include <cjson/cJSON.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "api_json.h"

typedef struct {
    int64_t since_ms;
    size_t limit;
} list_query_t;

void api_response_free(api_response_t *response) {
    free(response->body);
    response->body = NULL;
}

/* Takes ownership of json. */
static int respond_json(api_response_t *out, int status, cJSON *json) {
    out->body = json == NULL ? NULL : cJSON_PrintUnformatted(json);
    cJSON_Delete(json);
    if (out->body == NULL) {
        return -1;
    }
    out->status = status;
    return 0;
}

static int respond_error(api_response_t *out, int status, const char *message) {
    cJSON *json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "error", message);
    return respond_json(out, status, json);
}

/* Parses a non-negative decimal integer spanning exactly [start, end). */
static int parse_count(const char *start, const char *end, long long *out) {
    if (start == end || *start < '0' || *start > '9') {
        return -1;
    }
    char *parsed_end = NULL;
    errno = 0;
    long long value = strtoll(start, &parsed_end, 10);
    if (errno != 0 || parsed_end != end) {
        return -1;
    }
    *out = value;
    return 0;
}

/* Reads since and limit from "key=value&key=value", unknown keys ignored.
 * Returns the error message of the invalid parameter, NULL on success. */
static const char *parse_list_query(const char *query, list_query_t *out) {
    out->since_ms = 0;
    out->limit = API_LIMIT_DEFAULT;
    const char *cursor = query == NULL ? "" : query;
    while (*cursor != '\0') {
        const char *pair_end = strchr(cursor, '&');
        if (pair_end == NULL) {
            pair_end = cursor + strlen(cursor);
        }
        const char *equal = memchr(cursor, '=', (size_t)(pair_end - cursor));
        if (equal != NULL) {
            size_t key_len = (size_t)(equal - cursor);
            long long value = 0;
            if (key_len == 5 && strncmp(cursor, "since", 5) == 0) {
                if (parse_count(equal + 1, pair_end, &value) != 0) {
                    return "invalid since";
                }
                out->since_ms = value;
            } else if (key_len == 5 && strncmp(cursor, "limit", 5) == 0) {
                if (parse_count(equal + 1, pair_end, &value) != 0 || value == 0) {
                    return "invalid limit";
                }
                out->limit = value > API_LIMIT_MAX ? API_LIMIT_MAX : (size_t)value;
            }
        }
        cursor = *pair_end == '&' ? pair_end + 1 : pair_end;
    }
    return NULL;
}

int api_handle_events(storage_t *storage, const char *query, api_response_t *out) {
    if (out == NULL) {
        return -1;
    }
    out->body = NULL;
    list_query_t params;
    const char *invalid = parse_list_query(query, &params);
    if (invalid != NULL) {
        return respond_error(out, 400, invalid);
    }
    event_t *events = NULL;
    size_t count = 0;
    if (storage_list_events(storage, params.since_ms, params.limit, &events, &count) != 0) {
        return respond_error(out, 500, "storage error");
    }
    cJSON *array = cJSON_CreateArray();
    for (size_t i = 0; i < count; i++) {
        cJSON *item = NULL;
        if (api_event_to_json(&events[i], &item) == 0) {
            cJSON_AddItemToArray(array, item);
        }
    }
    storage_free_list(events);
    return respond_json(out, 200, array);
}

int api_handle_alerts(storage_t *storage, const char *query, api_response_t *out) {
    if (out == NULL) {
        return -1;
    }
    out->body = NULL;
    list_query_t params;
    const char *invalid = parse_list_query(query, &params);
    if (invalid != NULL) {
        return respond_error(out, 400, invalid);
    }
    alert_t *alerts = NULL;
    size_t count = 0;
    if (storage_list_alerts(storage, params.since_ms, params.limit, &alerts, &count) != 0) {
        return respond_error(out, 500, "storage error");
    }
    cJSON *array = cJSON_CreateArray();
    for (size_t i = 0; i < count; i++) {
        cJSON *item = NULL;
        if (api_alert_to_json(&alerts[i], &item) == 0) {
            cJSON_AddItemToArray(array, item);
        }
    }
    storage_free_list(alerts);
    return respond_json(out, 200, array);
}

int api_handle_rejected(storage_t *storage, const char *query, api_response_t *out) {
    if (out == NULL) {
        return -1;
    }
    out->body = NULL;
    list_query_t params;
    const char *invalid = parse_list_query(query, &params);
    if (invalid != NULL) {
        return respond_error(out, 400, invalid);
    }
    rejected_line_t *lines = NULL;
    size_t count = 0;
    if (storage_list_rejected(storage, params.since_ms, params.limit, &lines, &count) != 0) {
        return respond_error(out, 500, "storage error");
    }
    cJSON *array = cJSON_CreateArray();
    for (size_t i = 0; i < count; i++) {
        cJSON *item = NULL;
        if (api_rejected_to_json(&lines[i], &item) == 0) {
            cJSON_AddItemToArray(array, item);
        }
    }
    storage_free_list(lines);
    return respond_json(out, 200, array);
}

int api_handle_score(const scorer_report_t *report, api_response_t *out) {
    if (out == NULL) {
        return -1;
    }
    out->body = NULL;
    if (report == NULL) {
        return respond_error(out, 503, "score not computed yet");
    }
    cJSON *json = NULL;
    if (api_score_to_json(report, &json) != 0) {
        return respond_error(out, 500, "invalid score report");
    }
    return respond_json(out, 200, json);
}
