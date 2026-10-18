#include "app_pipeline.h"

#include <cjson/cJSON.h>
#include <stdlib.h>

#include "api_json.h"
#include "app_config.h"

/* Upper bound of alerts read back to recompute the score. */
#define APP_SCORE_ALERTS_MAX 100000

/* Recomputes the score of the latest run from every stored alert. Lock held
 * by the caller. */
static void recompute_score(app_pipeline_t *pipeline) {
    char ground_truth_path[1024];
    if (app_find_latest_ground_truth(pipeline->runs_dir, ground_truth_path,
                                     sizeof(ground_truth_path)) != 0) {
        return;
    }
    alert_t *alerts = NULL;
    size_t count = 0;
    if (storage_list_alerts(pipeline->storage, 0, APP_SCORE_ALERTS_MAX, &alerts, &count) != 0) {
        return;
    }
    scorer_report_t report;
    if (scorer_compute(ground_truth_path, alerts, count, &report) == 0) {
        pipeline->report = report;
        pipeline->has_report = 1;
    }
    storage_free_list(alerts);
}

static void push_live(app_pipeline_t *pipeline, const alert_t *alert) {
    if (pipeline->on_live == NULL) {
        return;
    }
    cJSON *json = NULL;
    if (api_live_alert_to_json(alert, &json) != 0) {
        return;
    }
    char *message = cJSON_PrintUnformatted(json);
    cJSON_Delete(json);
    if (message != NULL) {
        pipeline->on_live(message, pipeline->live_ctx);
        free(message);
    }
}

/* detection_alert_cb, called by detection_process_event(): the lock is
 * already held by app_on_event(). */
static void on_alert(const alert_t *alert, void *ctx) {
    app_pipeline_t *pipeline = ctx;
    alert_t stored = *alert;
    if (storage_add_alert(pipeline->storage, alert, &stored.id) != 0) {
        return;
    }
    recompute_score(pipeline);
    push_live(pipeline, &stored);
}

int app_pipeline_init(app_pipeline_t *pipeline, storage_t *storage, const char *runs_dir,
                      app_live_cb on_live, void *live_ctx) {
    if (pipeline == NULL || runs_dir == NULL) {
        return -1;
    }
    *pipeline = (app_pipeline_t){0};
    pipeline->storage = storage;
    pipeline->runs_dir = runs_dir;
    pipeline->on_live = on_live;
    pipeline->live_ctx = live_ctx;
    if (pthread_mutex_init(&pipeline->lock, NULL) != 0) {
        return -1;
    }
    pipeline->engine = detection_create(on_alert, pipeline);
    if (pipeline->engine == NULL) {
        pthread_mutex_destroy(&pipeline->lock);
        return -1;
    }
    return 0;
}

void app_pipeline_free(app_pipeline_t *pipeline) {
    if (pipeline == NULL || pipeline->engine == NULL) {
        return;
    }
    detection_destroy(pipeline->engine);
    pipeline->engine = NULL;
    pthread_mutex_destroy(&pipeline->lock);
}

void app_on_event(const event_t *event, void *ctx) {
    app_pipeline_t *pipeline = ctx;
    if (event == NULL || pipeline == NULL) {
        return;
    }
    event_t stored = *event;
    pthread_mutex_lock(&pipeline->lock);
    if (storage_add_event(pipeline->storage, event, &stored.id) == 0) {
        (void)detection_process_event(pipeline->engine, &stored);
    }
    pthread_mutex_unlock(&pipeline->lock);
}

void app_on_rejected(const rejected_line_t *line, void *ctx) {
    app_pipeline_t *pipeline = ctx;
    if (line == NULL || pipeline == NULL) {
        return;
    }
    int64_t id = 0;
    pthread_mutex_lock(&pipeline->lock);
    (void)storage_add_rejected(pipeline->storage, line, &id);
    pthread_mutex_unlock(&pipeline->lock);
}

int app_pipeline_get_score(app_pipeline_t *pipeline, scorer_report_t *out, int *out_available) {
    if (pipeline == NULL || out == NULL || out_available == NULL) {
        return -1;
    }
    pthread_mutex_lock(&pipeline->lock);
    *out_available = pipeline->has_report;
    if (pipeline->has_report) {
        *out = pipeline->report;
    }
    pthread_mutex_unlock(&pipeline->lock);
    return 0;
}
