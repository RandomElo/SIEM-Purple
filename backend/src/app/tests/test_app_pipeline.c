#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unity.h>

#include "app_pipeline.h"
#include "fakes.h"

/* Writes a + b + c to out (sized by the caller). */
static void join(char *out, const char *a, const char *b, const char *c) {
    const char *parts[] = {a, b, c};
    size_t len = 0;
    for (size_t p = 0; p < 3; p++) {
        for (const char *s = parts[p]; *s != '\0'; s++) {
            out[len++] = *s;
        }
    }
    out[len] = '\0';
}

static app_pipeline_t pipeline;
static char runs_dir[64];
static char truth_path[256];
static char live_messages[FAKES_MAX][1024];
static size_t live_count;

static void record_live(const char *message, void *ctx) {
    (void)ctx;
    size_t i = 0;
    for (; message[i] != '\0' && i < sizeof(live_messages[0]) - 1; i++) {
        live_messages[live_count][i] = message[i];
    }
    live_messages[live_count][i] = '\0';
    live_count++;
}

void setUp(void) {
    fakes_reset();
    live_count = 0;
    strcpy(runs_dir, "/tmp/siem-pipeline-XXXXXX");
    TEST_ASSERT_NOT_NULL(mkdtemp(runs_dir));
    char run[128];
    join(run, runs_dir, "/2026-10-17", "");
    TEST_ASSERT_EQUAL_INT(0, mkdir(run, 0700));
    join(truth_path, run, "/ground-truth.jsonl", "");
    FILE *file = fopen(truth_path, "w");
    TEST_ASSERT_NOT_NULL(file);
    (void)fclose(file);
    TEST_ASSERT_EQUAL_INT(0, app_pipeline_init(&pipeline, NULL, runs_dir, record_live, NULL));
}

void tearDown(void) {
    app_pipeline_free(&pipeline);
    char command[128];
    join(command, "rm -rf ", runs_dir, "");
    (void)system(command);
}

static event_t make_event(event_type_t type) {
    event_t event = {0};
    event.timestamp_ms = 1760440000000;
    event.source = SOURCE_NETWORK;
    event.type = type;
    return event;
}

void test_app_on_event_stores_event_then_feeds_detection_with_its_id(void) {
    event_t event = make_event(EVENT_AUTH_FAIL);

    app_on_event(&event, &pipeline);

    TEST_ASSERT_EQUAL_size_t(1, fake_stored_event_count);
    TEST_ASSERT_EQUAL_size_t(1, fake_detected_event_count);
    TEST_ASSERT_EQUAL_INT64(1, fake_detected_events[0].id);
    TEST_ASSERT_EQUAL_size_t(0, fake_stored_alert_count);
    TEST_ASSERT_EQUAL_size_t(0, live_count);
}

void test_app_on_event_stores_raised_alert_and_pushes_it_live(void) {
    event_t event = make_event(EVENT_PORT_SCAN);

    app_on_event(&event, &pipeline);

    TEST_ASSERT_EQUAL_size_t(1, fake_stored_alert_count);
    TEST_ASSERT_EQUAL_size_t(1, live_count);
    TEST_ASSERT_EQUAL_STRING("{\"kind\":\"alert\",\"data\":{\"id\":1,\"rule\":\"port_scan\","
                             "\"mitre\":\"\",\"actor\":\"\",\"timestamp_ms\":1760440000000,"
                             "\"last_seen_ms\":0,\"repeat_count\":0,\"severity\":\"medium\","
                             "\"confidence\":0.5,\"event_ids\":[1],\"chain_id\":null}}",
                             live_messages[0]);
}

void test_app_score_is_unavailable_before_any_alert(void) {
    scorer_report_t report;
    int available = 1;

    TEST_ASSERT_EQUAL_INT(0, app_pipeline_get_score(&pipeline, &report, &available));
    TEST_ASSERT_EQUAL_INT(0, available);
}

void test_app_score_is_recomputed_with_every_stored_alert(void) {
    event_t event = make_event(EVENT_PORT_SCAN);
    app_on_event(&event, &pipeline);
    app_on_event(&event, &pipeline);
    scorer_report_t report;
    int available = 0;

    TEST_ASSERT_EQUAL_INT(0, app_pipeline_get_score(&pipeline, &report, &available));
    TEST_ASSERT_EQUAL_INT(1, available);
    TEST_ASSERT_EQUAL_size_t(2, fake_scored_alert_count);
    TEST_ASSERT_EQUAL_STRING(truth_path, fake_scored_path);
    TEST_ASSERT_EQUAL_size_t(2, report.true_positives);
}

void test_app_score_failure_keeps_score_unavailable(void) {
    fake_scorer_fails = 1;
    event_t event = make_event(EVENT_PORT_SCAN);
    app_on_event(&event, &pipeline);
    scorer_report_t report;
    int available = 1;

    TEST_ASSERT_EQUAL_INT(0, app_pipeline_get_score(&pipeline, &report, &available));
    TEST_ASSERT_EQUAL_INT(0, available);
    TEST_ASSERT_EQUAL_size_t(1, live_count);
}

void test_app_score_stays_unavailable_without_ground_truth(void) {
    (void)remove(truth_path);
    event_t event = make_event(EVENT_PORT_SCAN);
    app_on_event(&event, &pipeline);
    scorer_report_t report;
    int available = 1;

    TEST_ASSERT_EQUAL_INT(0, app_pipeline_get_score(&pipeline, &report, &available));
    TEST_ASSERT_EQUAL_INT(0, available);
    TEST_ASSERT_NULL(fake_scored_path);
    TEST_ASSERT_EQUAL_size_t(1, live_count);
}

void test_app_on_rejected_stores_the_line(void) {
    rejected_line_t line = {0};
    line.timestamp_ms = 1760440003000;
    line.source = SOURCE_AUTH;
    line.raw[0] = 'x';

    app_on_rejected(&line, &pipeline);

    TEST_ASSERT_EQUAL_size_t(1, fake_stored_rejected_count);
    TEST_ASSERT_EQUAL_INT64(1760440003000, fake_stored_rejected[0].timestamp_ms);
    TEST_ASSERT_EQUAL_size_t(0, fake_detected_event_count);
}

void test_app_on_rejected_ignores_null(void) {
    app_on_rejected(NULL, &pipeline);
    TEST_ASSERT_EQUAL_size_t(0, fake_stored_rejected_count);
}

void test_app_pipeline_init_rejects_null_arguments(void) {
    app_pipeline_t other;
    TEST_ASSERT_LESS_THAN_INT(0, app_pipeline_init(NULL, NULL, "/x", record_live, NULL));
    TEST_ASSERT_LESS_THAN_INT(0, app_pipeline_init(&other, NULL, NULL, record_live, NULL));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_app_on_event_stores_event_then_feeds_detection_with_its_id);
    RUN_TEST(test_app_on_event_stores_raised_alert_and_pushes_it_live);
    RUN_TEST(test_app_score_is_unavailable_before_any_alert);
    RUN_TEST(test_app_score_is_recomputed_with_every_stored_alert);
    RUN_TEST(test_app_score_failure_keeps_score_unavailable);
    RUN_TEST(test_app_score_stays_unavailable_without_ground_truth);
    RUN_TEST(test_app_on_rejected_stores_the_line);
    RUN_TEST(test_app_on_rejected_ignores_null);
    RUN_TEST(test_app_pipeline_init_rejects_null_arguments);
    return UNITY_END();
}
