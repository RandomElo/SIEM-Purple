#include <string.h>
#include <unity.h>

#include "api_handlers.h"
#include "fake_storage.h"

void setUp(void) {
    fake_storage_reset();
}
void tearDown(void) {}

static event_t make_event(int64_t id) {
    event_t event = {0};
    event.id = id;
    event.timestamp_ms = 1760440000000 + id;
    event.source = SOURCE_NETWORK;
    event.type = EVENT_PORT_SCAN;
    strcpy(event.actor, "10.10.0.66");
    strcpy(event.target, "cible-web");
    return event;
}

static alert_t make_alert(int64_t id) {
    alert_t alert = {0};
    alert.id = id;
    strcpy(alert.rule, "port_scan");
    alert.timestamp_ms = 1760440012000;
    alert.severity = SEVERITY_MEDIUM;
    alert.confidence = 0.5;
    return alert;
}

void test_api_handle_events_returns_stored_events_as_array(void) {
    event_t event = make_event(1);
    fake_storage_push_event(&event);
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_events(NULL, "", &response));
    TEST_ASSERT_EQUAL_INT(200, response.status);
    TEST_ASSERT_EQUAL_STRING("[{\"id\":1,\"timestamp_ms\":1760440000001,\"source\":\"network\","
                             "\"type\":\"port_scan\",\"actor\":\"10.10.0.66\","
                             "\"target\":\"cible-web\",\"severity\":\"info\",\"raw\":\"\","
                             "\"details\":{}}]",
                             response.body);
    api_response_free(&response);
}

void test_api_handle_events_uses_default_since_and_limit(void) {
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_events(NULL, NULL, &response));
    TEST_ASSERT_EQUAL_STRING("[]", response.body);
    TEST_ASSERT_EQUAL_INT64(0, fake_last_since_ms);
    TEST_ASSERT_EQUAL_size_t(API_LIMIT_DEFAULT, fake_last_limit);
    api_response_free(&response);
}

void test_api_handle_events_passes_since_and_limit_to_storage(void) {
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_events(NULL, "since=1760440000000&limit=5", &response));
    TEST_ASSERT_EQUAL_INT(200, response.status);
    TEST_ASSERT_EQUAL_INT64(1760440000000, fake_last_since_ms);
    TEST_ASSERT_EQUAL_size_t(5, fake_last_limit);
    api_response_free(&response);
}

void test_api_handle_events_caps_limit(void) {
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_events(NULL, "limit=999999", &response));
    TEST_ASSERT_EQUAL_size_t(API_LIMIT_MAX, fake_last_limit);
    api_response_free(&response);
}

void test_api_handle_events_rejects_invalid_parameters(void) {
    const char *queries[] = {"since=abc", "since=-1", "limit=0", "limit=", "limit=5x"};
    for (size_t i = 0; i < sizeof(queries) / sizeof(queries[0]); i++) {
        api_response_t response;
        TEST_ASSERT_EQUAL_INT(0, api_handle_events(NULL, queries[i], &response));
        TEST_ASSERT_EQUAL_INT_MESSAGE(400, response.status, queries[i]);
        TEST_ASSERT_NOT_NULL(strstr(response.body, "{\"error\":"));
        api_response_free(&response);
    }
}

void test_api_handle_events_reports_storage_failure(void) {
    fake_storage_fail_next();
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_events(NULL, "", &response));
    TEST_ASSERT_EQUAL_INT(500, response.status);
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"storage error\"}", response.body);
    api_response_free(&response);
}

void test_api_handle_alerts_returns_stored_alerts(void) {
    alert_t alert = make_alert(7);
    fake_storage_push_alert(&alert);
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_alerts(NULL, "since=10", &response));
    TEST_ASSERT_EQUAL_INT(200, response.status);
    TEST_ASSERT_EQUAL_INT64(10, fake_last_since_ms);
    TEST_ASSERT_EQUAL_STRING("[{\"id\":7,\"rule\":\"port_scan\",\"mitre\":\"\",\"actor\":\"\","
                             "\"timestamp_ms\":1760440012000,\"last_seen_ms\":0,"
                             "\"repeat_count\":0,"
                             "\"severity\":\"medium\",\"confidence\":0.5,\"event_ids\":[],"
                             "\"chain_id\":null}]",
                             response.body);
    api_response_free(&response);
}

void test_api_handle_rejected_lists_rejected_lines(void) {
    rejected_line_t line = {0};
    line.id = 2;
    line.source = SOURCE_WEB;
    fake_storage_push_rejected(&line);
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_rejected(NULL, "since=7&limit=3", &response));
    TEST_ASSERT_EQUAL_INT(200, response.status);
    TEST_ASSERT_EQUAL_INT64(7, fake_last_since_ms);
    TEST_ASSERT_EQUAL_size_t(3, fake_last_limit);
    TEST_ASSERT_EQUAL_STRING(
        "[{\"id\":2,\"timestamp_ms\":0,\"source\":\"web\",\"raw\":\"\",\"reason\":\"\"}]",
        response.body);
    api_response_free(&response);
}

void test_api_handle_score_returns_report(void) {
    scorer_report_t report = {0};
    report.true_positives = 1;
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_score(&report, &response));
    TEST_ASSERT_EQUAL_INT(200, response.status);
    TEST_ASSERT_EQUAL_STRING("{\"true_positives\":1,\"false_negatives\":0,"
                             "\"false_positives\":0,\"mean_detection_ms\":0,"
                             "\"by_technique\":[],\"global_detectability\":0,"
                             "\"truncated\":false,\"techniques\":[]}",
                             response.body);
    api_response_free(&response);
}

void test_api_handle_score_without_report_is_unavailable(void) {
    api_response_t response;

    TEST_ASSERT_EQUAL_INT(0, api_handle_score(NULL, &response));
    TEST_ASSERT_EQUAL_INT(503, response.status);
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"score not computed yet\"}", response.body);
    api_response_free(&response);
}

void test_api_handle_rejects_null_response(void) {
    TEST_ASSERT_LESS_THAN_INT(0, api_handle_events(NULL, "", NULL));
    TEST_ASSERT_LESS_THAN_INT(0, api_handle_alerts(NULL, "", NULL));
    TEST_ASSERT_LESS_THAN_INT(0, api_handle_score(NULL, NULL));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_api_handle_events_returns_stored_events_as_array);
    RUN_TEST(test_api_handle_events_uses_default_since_and_limit);
    RUN_TEST(test_api_handle_events_passes_since_and_limit_to_storage);
    RUN_TEST(test_api_handle_events_caps_limit);
    RUN_TEST(test_api_handle_events_rejects_invalid_parameters);
    RUN_TEST(test_api_handle_events_reports_storage_failure);
    RUN_TEST(test_api_handle_alerts_returns_stored_alerts);
    RUN_TEST(test_api_handle_rejected_lists_rejected_lines);
    RUN_TEST(test_api_handle_score_returns_report);
    RUN_TEST(test_api_handle_score_without_report_is_unavailable);
    RUN_TEST(test_api_handle_rejects_null_response);
    return UNITY_END();
}
