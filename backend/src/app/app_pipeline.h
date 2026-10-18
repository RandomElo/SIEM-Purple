/* Wiring of the ingestion pipeline: every collected event is stored then fed
 * to detection, every raised alert is stored, scored and pushed live. */
#ifndef SIEM_APP_PIPELINE_H
#define SIEM_APP_PIPELINE_H

#include <pthread.h>

#include "siem/detection.h"
#include "siem/scorer.h"
#include "siem/storage.h"

/* Receives each WS /ws/live message (JSON text). Called with the pipeline
 * lock held: it must not call back into the pipeline. */
typedef void (*app_live_cb)(const char *message, void *ctx);

typedef struct {
    pthread_mutex_t lock; /* guards storage, engine and report */
    storage_t *storage;
    detection_engine_t *engine;
    const char *runs_dir; /* scored against its latest ground truth */
    scorer_report_t report;
    int has_report;
    app_live_cb on_live;
    void *live_ctx;
} app_pipeline_t;

/* on_live may be NULL. Returns 0 on success, negative on error. */
int app_pipeline_init(app_pipeline_t *pipeline, storage_t *storage, const char *runs_dir,
                      app_live_cb on_live, void *live_ctx);
void app_pipeline_free(app_pipeline_t *pipeline);

/* collector_event_cb: ctx is the app_pipeline_t. Thread-safe. */
void app_on_event(const event_t *event, void *ctx);

/* collector_reject_cb: stores the line for GET /api/rejected. Thread-safe. */
void app_on_rejected(const rejected_line_t *line, void *ctx);

/* Copies the latest score. *out_available is 0 while none was computed. */
int app_pipeline_get_score(app_pipeline_t *pipeline, scorer_report_t *out, int *out_available);

#endif /* SIEM_APP_PIPELINE_H */
