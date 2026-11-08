/* Stand-ins for the storage, detection and scorer contracts, used by the app
 * tests. */
#ifndef SIEM_APP_FAKES_H
#define SIEM_APP_FAKES_H

#include "siem/collector.h"
#include "siem/detection.h"
#include "siem/scorer.h"
#include "siem/storage.h"

#define FAKES_MAX 16

extern event_t fake_stored_events[FAKES_MAX];
extern size_t fake_stored_event_count;
extern alert_t fake_stored_alerts[FAKES_MAX];
extern size_t fake_stored_alert_count;
extern rejected_line_t fake_stored_rejected[FAKES_MAX];
extern size_t fake_stored_rejected_count;

/* Events received by detection_process_event(). */
extern event_t fake_detected_events[FAKES_MAX];
extern size_t fake_detected_event_count;

/* rules_dir passed to the last detection_load_rules() call, "" if none. */
extern char fake_loaded_rules_dir[256];

/* Alerts passed to the last scorer_compute() call. */
extern size_t fake_scored_alert_count;
extern const char *fake_scored_path;
extern int fake_scorer_fails;

extern const char *fake_opened_dsn;
extern int fake_storage_open_fails;
extern int fake_storage_is_open;

/* Set by collector_start_all(): the test feeds events through it. Atomic
 * because the test thread polls it while app_run() starts. */
extern int fake_collectors_start_fails;
extern _Atomic(collector_event_cb) fake_collector_cb;
extern collector_reject_cb fake_reject_cb;
extern void *fake_collector_ctx;
extern int fake_collectors_running;

void fakes_reset(void);

#endif /* SIEM_APP_FAKES_H */
