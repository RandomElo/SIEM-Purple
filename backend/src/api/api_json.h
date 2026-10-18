/* JSON serialization of the API payloads, following contracts/api.md. */
#ifndef SIEM_API_JSON_H
#define SIEM_API_JSON_H

#include <cjson/cJSON.h>

#include "siem/alert.h"
#include "siem/event.h"
#include "siem/rejected.h"
#include "siem/scorer.h"

/* Each function builds one JSON object; *out must be released with
 * cJSON_Delete(). They return 0 on success, negative on error (*out is then
 * NULL). */

/* One item of GET /api/events. */
int api_event_to_json(const event_t *event, cJSON **out);

/* One item of GET /api/alerts, also the data of a WS /ws/live message. */
int api_alert_to_json(const alert_t *alert, cJSON **out);

/* One WS /ws/live message: {"kind": "alert", "data": <alert>}. */
int api_live_alert_to_json(const alert_t *alert, cJSON **out);

/* One item of GET /api/rejected. */
int api_rejected_to_json(const rejected_line_t *line, cJSON **out);

/* Body of GET /api/score. A missed technique has a null detection_ms. */
int api_score_to_json(const scorer_report_t *report, cJSON **out);

#endif /* SIEM_API_JSON_H */
