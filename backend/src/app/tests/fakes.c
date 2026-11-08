/* Stand-ins for the storage, detection and scorer contracts. The fake
 * detection raises one alert for every port_scan event. */
#include "fakes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

event_t fake_stored_events[FAKES_MAX];
size_t fake_stored_event_count;
alert_t fake_stored_alerts[FAKES_MAX];
size_t fake_stored_alert_count;
rejected_line_t fake_stored_rejected[FAKES_MAX];
size_t fake_stored_rejected_count;
event_t fake_detected_events[FAKES_MAX];
size_t fake_detected_event_count;
char fake_loaded_rules_dir[256];
size_t fake_scored_alert_count;
const char *fake_scored_path;
int fake_scorer_fails;
const char *fake_opened_dsn;
int fake_storage_open_fails;
int fake_storage_is_open;
int fake_collectors_start_fails;
_Atomic(collector_event_cb) fake_collector_cb;
collector_reject_cb fake_reject_cb;
void *fake_collector_ctx;
int fake_collectors_running;

struct detection_engine {
    detection_alert_cb on_alert;
    void *ctx;
};

void fakes_reset(void) {
    fake_stored_event_count = 0;
    fake_stored_alert_count = 0;
    fake_stored_rejected_count = 0;
    fake_reject_cb = NULL;
    fake_detected_event_count = 0;
    fake_loaded_rules_dir[0] = '\0';
    fake_scored_alert_count = 0;
    fake_scored_path = NULL;
    fake_scorer_fails = 0;
    fake_opened_dsn = NULL;
    fake_storage_open_fails = 0;
    fake_storage_is_open = 0;
    fake_collectors_start_fails = 0;
    fake_collector_cb = (collector_event_cb)0;
    fake_collector_ctx = NULL;
    fake_collectors_running = 0;
}

/* Any non-NULL address works: the fakes never dereference it. */
static int fake_storage_handle;

int storage_open(const char *dsn, storage_t **out) {
    fake_opened_dsn = dsn;
    if (fake_storage_open_fails) {
        *out = NULL;
        return -1;
    }
    fake_storage_is_open = 1;
    *out = (storage_t *)&fake_storage_handle;
    return 0;
}

void storage_close(storage_t *storage) {
    (void)storage;
    fake_storage_is_open = 0;
}

int collector_start_all(collector_event_cb on_event, collector_reject_cb on_reject, void *ctx) {
    if (fake_collectors_start_fails) {
        return -1;
    }
    fake_reject_cb = on_reject;
    fake_collector_ctx = ctx;
    fake_collectors_running = 1;
    fake_collector_cb = on_event;
    return 0;
}

void collector_stop_all(void) {
    fake_collectors_running = 0;
    fake_collector_cb = (collector_event_cb)0;
}

int storage_add_event(storage_t *storage, const event_t *event, int64_t *out_id) {
    (void)storage;
    fake_stored_events[fake_stored_event_count++] = *event;
    *out_id = (int64_t)fake_stored_event_count;
    return 0;
}

int storage_add_alert(storage_t *storage, const alert_t *alert, int64_t *out_id) {
    (void)storage;
    fake_stored_alerts[fake_stored_alert_count] = *alert;
    fake_stored_alert_count++;
    fake_stored_alerts[fake_stored_alert_count - 1].id = (int64_t)fake_stored_alert_count;
    *out_id = (int64_t)fake_stored_alert_count;
    return 0;
}

int storage_list_events(storage_t *storage, int64_t since_ms, size_t limit, event_t **out,
                        size_t *out_count) {
    (void)storage;
    (void)since_ms;
    (void)limit;
    *out = NULL;
    *out_count = 0;
    return -1;
}

int storage_list_alerts(storage_t *storage, int64_t since_ms, size_t limit, alert_t **out,
                        size_t *out_count) {
    (void)storage;
    (void)since_ms;
    size_t n = fake_stored_alert_count < limit ? fake_stored_alert_count : limit;
    *out = calloc(n + 1, sizeof(alert_t));
    if (*out == NULL) {
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        (*out)[i] = fake_stored_alerts[i];
    }
    *out_count = n;
    return 0;
}

int storage_add_rejected(storage_t *storage, const rejected_line_t *line, int64_t *out_id) {
    (void)storage;
    fake_stored_rejected[fake_stored_rejected_count++] = *line;
    *out_id = (int64_t)fake_stored_rejected_count;
    return 0;
}

int storage_list_rejected(storage_t *storage, int64_t since_ms, size_t limit, rejected_line_t **out,
                          size_t *out_count) {
    (void)storage;
    (void)since_ms;
    (void)limit;
    *out = NULL;
    *out_count = 0;
    return -1;
}

void storage_free_list(void *list) {
    free(list);
}

detection_engine_t *detection_create(detection_alert_cb on_alert, void *ctx) {
    detection_engine_t *engine = calloc(1, sizeof(*engine));
    if (engine != NULL) {
        engine->on_alert = on_alert;
        engine->ctx = ctx;
    }
    return engine;
}

void detection_destroy(detection_engine_t *engine) {
    free(engine);
}

int detection_load_rules(detection_engine_t *engine, const char *rules_dir) {
    (void)engine;
    if (rules_dir == NULL) {
        return -1;
    }
    (void)snprintf(fake_loaded_rules_dir, sizeof(fake_loaded_rules_dir), "%s", rules_dir);
    return 0;
}

int detection_process_event(detection_engine_t *engine, const event_t *event) {
    fake_detected_events[fake_detected_event_count++] = *event;
    if (event->type == EVENT_PORT_SCAN) {
        alert_t alert = {0};
        strcpy(alert.rule, "port_scan");
        alert.timestamp_ms = event->timestamp_ms;
        alert.severity = SEVERITY_MEDIUM;
        alert.confidence = 0.5;
        alert.event_ids[0] = event->id;
        alert.event_count = 1;
        engine->on_alert(&alert, engine->ctx);
    }
    return 0;
}

int scorer_compute(const char *ground_truth_path, const alert_t *alerts, size_t alert_count,
                   scorer_report_t *out) {
    (void)alerts;
    fake_scored_path = ground_truth_path;
    fake_scored_alert_count = alert_count;
    if (fake_scorer_fails) {
        return -1;
    }
    scorer_report_t report = {0};
    report.true_positives = alert_count;
    *out = report;
    return 0;
}
