#include "api_json.h"

static const char *source_name(event_source_t source) {
    switch (source) {
    case SOURCE_AUTH:
        return "auth";
    case SOURCE_NETWORK:
        return "network";
    case SOURCE_WEB:
        return "web";
    case SOURCE_AGENT:
        return "agent";
    }
    return NULL;
}

static const char *type_name(event_type_t type) {
    switch (type) {
    case EVENT_AUTH_FAIL:
        return "auth_fail";
    case EVENT_AUTH_SUCCESS:
        return "auth_success";
    case EVENT_PORT_SCAN:
        return "port_scan";
    case EVENT_NEW_PROCESS:
        return "new_process";
    case EVENT_OUTBOUND_CONN:
        return "outbound_conn";
    case EVENT_HTTP_REQUEST:
        return "http_request";
    case EVENT_SERVICE_RESPONSE:
        return "service_response";
    }
    return NULL;
}

static const char *severity_name(event_severity_t severity) {
    switch (severity) {
    case SEVERITY_INFO:
        return "info";
    case SEVERITY_LOW:
        return "low";
    case SEVERITY_MEDIUM:
        return "medium";
    case SEVERITY_HIGH:
        return "high";
    }
    return NULL;
}

/* An empty details string means "no source-specific field". */
static cJSON *parse_details(const char *details_json) {
    if (details_json[0] == '\0') {
        return cJSON_CreateObject();
    }
    cJSON *details = cJSON_Parse(details_json);
    if (details != NULL && !cJSON_IsObject(details)) {
        cJSON_Delete(details);
        return NULL;
    }
    return details;
}

int api_event_to_json(const event_t *event, cJSON **out) {
    if (out == NULL) {
        return -1;
    }
    *out = NULL;
    if (event == NULL) {
        return -1;
    }
    cJSON *details = parse_details(event->details_json);
    if (details == NULL) {
        return -1;
    }
    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        cJSON_Delete(details);
        return -1;
    }
    cJSON_AddNumberToObject(json, "id", (double)event->id);
    cJSON_AddNumberToObject(json, "timestamp_ms", (double)event->timestamp_ms);
    cJSON_AddStringToObject(json, "source", source_name(event->source));
    cJSON_AddStringToObject(json, "type", type_name(event->type));
    cJSON_AddStringToObject(json, "actor", event->actor);
    cJSON_AddStringToObject(json, "target", event->target);
    cJSON_AddStringToObject(json, "severity", severity_name(event->severity));
    cJSON_AddStringToObject(json, "raw", event->raw);
    cJSON_AddItemToObject(json, "details", details);
    *out = json;
    return 0;
}

int api_alert_to_json(const alert_t *alert, cJSON **out) {
    if (out == NULL) {
        return -1;
    }
    *out = NULL;
    if (alert == NULL) {
        return -1;
    }
    if (alert->event_count > ALERT_EVENTS_MAX) {
        return -1;
    }
    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        return -1;
    }
    cJSON_AddNumberToObject(json, "id", (double)alert->id);
    cJSON_AddStringToObject(json, "rule", alert->rule);
    cJSON_AddStringToObject(json, "mitre", alert->mitre);
    cJSON_AddStringToObject(json, "actor", alert->actor);
    cJSON_AddNumberToObject(json, "timestamp_ms", (double)alert->timestamp_ms);
    cJSON_AddNumberToObject(json, "last_seen_ms", (double)alert->last_seen_ms);
    cJSON_AddNumberToObject(json, "repeat_count", alert->repeat_count);
    cJSON_AddStringToObject(json, "severity", severity_name(alert->severity));
    cJSON_AddNumberToObject(json, "confidence", alert->confidence);
    cJSON *event_ids = cJSON_AddArrayToObject(json, "event_ids");
    for (size_t i = 0; i < alert->event_count; i++) {
        cJSON_AddItemToArray(event_ids, cJSON_CreateNumber((double)alert->event_ids[i]));
    }
    if (alert->chain_id == 0) {
        cJSON_AddNullToObject(json, "chain_id");
    } else {
        cJSON_AddNumberToObject(json, "chain_id", (double)alert->chain_id);
    }
    *out = json;
    return 0;
}

int api_live_alert_to_json(const alert_t *alert, cJSON **out) {
    if (out == NULL) {
        return -1;
    }
    cJSON *data = NULL;
    if (api_alert_to_json(alert, &data) != 0) {
        *out = NULL;
        return -1;
    }
    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        cJSON_Delete(data);
        *out = NULL;
        return -1;
    }
    cJSON_AddStringToObject(json, "kind", "alert");
    cJSON_AddItemToObject(json, "data", data);
    *out = json;
    return 0;
}

int api_rejected_to_json(const rejected_line_t *line, cJSON **out) {
    if (out == NULL) {
        return -1;
    }
    *out = NULL;
    if (line == NULL) {
        return -1;
    }
    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        return -1;
    }
    cJSON_AddNumberToObject(json, "id", (double)line->id);
    cJSON_AddNumberToObject(json, "timestamp_ms", (double)line->timestamp_ms);
    cJSON_AddStringToObject(json, "source", source_name(line->source));
    cJSON_AddStringToObject(json, "raw", line->raw);
    cJSON_AddStringToObject(json, "reason", line->reason);
    *out = json;
    return 0;
}

int api_score_to_json(const scorer_report_t *report, cJSON **out) {
    if (out == NULL) {
        return -1;
    }
    *out = NULL;
    if (report == NULL) {
        return -1;
    }
    if (report->result_count > SCORER_RESULTS_MAX) {
        return -1;
    }
    cJSON *json = cJSON_CreateObject();
    if (json == NULL) {
        return -1;
    }
    cJSON_AddNumberToObject(json, "true_positives", (double)report->true_positives);
    cJSON_AddNumberToObject(json, "false_negatives", (double)report->false_negatives);
    cJSON_AddNumberToObject(json, "false_positives", (double)report->false_positives);
    cJSON_AddNumberToObject(json, "mean_detection_ms", (double)report->mean_detection_ms);
    cJSON *by_technique = cJSON_AddArrayToObject(json, "by_technique");
    for (size_t i = 0; i < report->result_count; i++) {
        const scorer_result_t *result = &report->results[i];
        cJSON *item = cJSON_CreateObject();
        cJSON_AddItemToArray(by_technique, item);
        cJSON_AddStringToObject(item, "technique", result->technique);
        cJSON_AddBoolToObject(item, "detected", result->detected);
        if (result->detected) {
            cJSON_AddNumberToObject(item, "detection_ms", (double)result->detection_ms);
        } else {
            cJSON_AddNullToObject(item, "detection_ms");
        }
        cJSON_AddNumberToObject(item, "detectability", result->detectability);
        cJSON_AddNumberToObject(item, "f_identification", result->f_identification);
        cJSON_AddNumberToObject(item, "f_speed", result->f_speed);
        cJSON_AddNumberToObject(item, "f_depth", result->f_depth);
        cJSON_AddNumberToObject(item, "f_confidence", result->f_confidence);
        cJSON_AddNumberToObject(item, "f_escalation", result->f_escalation);
    }

    cJSON_AddNumberToObject(json, "global_detectability", report->global_detectability);
    cJSON_AddBoolToObject(json, "truncated", report->truncated);

    cJSON *techniques = cJSON_AddArrayToObject(json, "techniques");
    for (size_t i = 0; i < report->technique_count; i++) {
        const scorer_technique_t *tech = &report->techniques[i];
        cJSON *item = cJSON_CreateObject();
        cJSON_AddItemToArray(techniques, item);
        cJSON_AddStringToObject(item, "technique", tech->technique);
        cJSON_AddStringToObject(item, "mitre", tech->mitre);
        cJSON_AddNumberToObject(item, "runs", (double)tech->runs);
        cJSON_AddNumberToObject(item, "runs_identified", (double)tech->runs_identified);
        cJSON_AddNumberToObject(item, "d_mean", tech->d_mean);
        cJSON_AddNumberToObject(item, "d_min", tech->d_min);
        cJSON_AddNumberToObject(item, "d_max", tech->d_max);
        if (tech->median_signal_ms >= 0) {
            cJSON_AddNumberToObject(item, "median_signal_ms", (double)tech->median_signal_ms);
        } else {
            cJSON_AddNullToObject(item, "median_signal_ms");
        }
        cJSON_AddBoolToObject(item, "unstable", tech->unstable);
    }

    *out = json;
    return 0;
}
