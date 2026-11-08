#include <cjson/cJSON.h>
#include <stdlib.h>
#include <string.h>
#include <unity.h>

#include "api_json.h"

void setUp(void) {}
void tearDown(void) {}

static event_t make_event(void) {
    event_t event = {0};
    event.id = 1;
    event.timestamp_ms = 1760440001000;
    event.source = SOURCE_AUTH;
    event.type = EVENT_AUTH_FAIL;
    strcpy(event.actor, "10.10.0.66");
    strcpy(event.target, "cible-ssh");
    event.severity = SEVERITY_LOW;
    strcpy(event.raw, "Failed password for root from 10.10.0.66");
    strcpy(event.details_json, "{\"user\":\"root\"}");
    return event;
}

static void assert_json(const char *expected, cJSON *json) {
    char *printed = cJSON_PrintUnformatted(json);
    TEST_ASSERT_EQUAL_STRING(expected, printed);
    free(printed);
}

void test_api_event_to_json_maps_every_field(void) {
    event_t event = make_event();
    cJSON *json = NULL;

    TEST_ASSERT_EQUAL_INT(0, api_event_to_json(&event, &json));
    assert_json("{\"id\":1,\"timestamp_ms\":1760440001000,\"source\":\"auth\","
                "\"type\":\"auth_fail\",\"actor\":\"10.10.0.66\",\"target\":\"cible-ssh\","
                "\"severity\":\"low\",\"raw\":\"Failed password for root from 10.10.0.66\","
                "\"details\":{\"user\":\"root\"}}",
                json);
    cJSON_Delete(json);
}

void test_api_event_to_json_writes_empty_details_as_empty_object(void) {
    event_t event = make_event();
    event.details_json[0] = '\0';
    cJSON *json = NULL;

    TEST_ASSERT_EQUAL_INT(0, api_event_to_json(&event, &json));
    assert_json("{}", cJSON_GetObjectItemCaseSensitive(json, "details"));
    cJSON_Delete(json);
}

void test_api_event_to_json_rejects_invalid_details(void) {
    event_t event = make_event();
    strcpy(event.details_json, "{not json");
    cJSON *json = NULL;

    TEST_ASSERT_LESS_THAN_INT(0, api_event_to_json(&event, &json));
    TEST_ASSERT_NULL(json);
}

void test_api_event_to_json_maps_service_response_type(void) {
    event_t event = make_event();
    event.type = EVENT_SERVICE_RESPONSE;
    cJSON *json = NULL;

    TEST_ASSERT_EQUAL_INT(0, api_event_to_json(&event, &json));
    TEST_ASSERT_EQUAL_STRING("service_response",
                             cJSON_GetObjectItemCaseSensitive(json, "type")->valuestring);
    cJSON_Delete(json);
}

void test_api_event_to_json_rejects_null_arguments(void) {
    event_t event = make_event();
    cJSON *json = NULL;

    TEST_ASSERT_LESS_THAN_INT(0, api_event_to_json(NULL, &json));
    TEST_ASSERT_LESS_THAN_INT(0, api_event_to_json(&event, NULL));
}

static alert_t make_alert(void) {
    alert_t alert = {0};
    alert.id = 7;
    strcpy(alert.rule, "ssh_bruteforce");
    strcpy(alert.mitre, "T1110.001");
    strcpy(alert.actor, "203.0.113.5");
    alert.timestamp_ms = 1760440012000;
    alert.last_seen_ms = 1760440012000;
    alert.repeat_count = 1;
    alert.severity = SEVERITY_HIGH;
    alert.confidence = 0.9;
    alert.event_ids[0] = 1;
    alert.event_ids[1] = 2;
    alert.event_ids[2] = 3;
    alert.event_count = 3;
    return alert;
}

void test_api_alert_to_json_writes_unchained_alert_with_null_chain(void) {
    alert_t alert = make_alert();
    cJSON *json = NULL;

    TEST_ASSERT_EQUAL_INT(0, api_alert_to_json(&alert, &json));
    assert_json("{\"id\":7,\"rule\":\"ssh_bruteforce\",\"mitre\":\"T1110.001\","
                "\"actor\":\"203.0.113.5\",\"timestamp_ms\":1760440012000,"
                "\"last_seen_ms\":1760440012000,\"repeat_count\":1,"
                "\"severity\":\"high\",\"confidence\":0.9,\"event_ids\":[1,2,3],"
                "\"chain_id\":null}",
                json);
    cJSON_Delete(json);
}

void test_api_alert_to_json_writes_chain_id_when_correlated(void) {
    alert_t alert = make_alert();
    alert.chain_id = 4;
    cJSON *json = NULL;

    TEST_ASSERT_EQUAL_INT(0, api_alert_to_json(&alert, &json));
    assert_json("4", cJSON_GetObjectItemCaseSensitive(json, "chain_id"));
    cJSON_Delete(json);
}

void test_api_alert_to_json_rejects_event_count_over_max(void) {
    alert_t alert = make_alert();
    alert.event_count = ALERT_EVENTS_MAX + 1;
    cJSON *json = NULL;

    TEST_ASSERT_LESS_THAN_INT(0, api_alert_to_json(&alert, &json));
    TEST_ASSERT_NULL(json);
    TEST_ASSERT_LESS_THAN_INT(0, api_alert_to_json(NULL, &json));
}

void test_api_score_to_json_writes_report_and_missed_technique_as_null(void) {
    scorer_report_t report = {0};
    report.true_positives = 4;
    report.false_negatives = 2;
    report.false_positives = 1;
    report.mean_detection_ms = 8200;
    strcpy(report.results[0].technique, "ssh_bruteforce");
    report.results[0].detected = 1;
    report.results[0].detection_ms = 12000;
    report.results[0].detectability = 85.9;
    report.results[0].f_identification = 1.0;
    report.results[0].f_speed = 0.87;
    report.results[0].f_depth = 0.5;
    report.results[0].f_confidence = 0.9;
    report.results[0].f_escalation = 1.0;
    strcpy(report.results[1].technique, "port_scan");
    report.results[1].detected = 0;
    report.results[1].detection_ms = -1;
    report.results[1].detectability = 0.0;
    report.result_count = 2;

    strcpy(report.techniques[0].technique, "ssh_bruteforce");
    strcpy(report.techniques[0].mitre, "T1110.001");
    report.techniques[0].runs = 1;
    report.techniques[0].runs_identified = 1;
    report.techniques[0].d_mean = 85.9;
    report.techniques[0].d_min = 85.9;
    report.techniques[0].d_max = 85.9;
    report.techniques[0].median_signal_ms = 4000;
    report.techniques[0].unstable = 0;
    report.technique_count = 1;
    report.global_detectability = 85.9;
    report.truncated = 0;

    cJSON *json = NULL;

    TEST_ASSERT_EQUAL_INT(0, api_score_to_json(&report, &json));
    assert_json("{\"true_positives\":4,\"false_negatives\":2,\"false_positives\":1,"
                "\"mean_detection_ms\":8200,\"by_technique\":["
                "{\"technique\":\"ssh_bruteforce\",\"detected\":true,\"detection_ms\":12000,"
                "\"detectability\":85.9,\"f_identification\":1,\"f_speed\":0.87,\"f_depth\":0.5,"
                "\"f_confidence\":0.9,\"f_escalation\":1},"
                "{\"technique\":\"port_scan\",\"detected\":false,\"detection_ms\":null,"
                "\"detectability\":0,\"f_identification\":0,\"f_speed\":0,\"f_depth\":0,"
                "\"f_confidence\":0,\"f_escalation\":0}],"
                "\"global_detectability\":85.9,\"truncated\":false,\"techniques\":["
                "{\"technique\":\"ssh_bruteforce\",\"mitre\":\"T1110.001\",\"runs\":1,"
                "\"runs_identified\":1,\"d_mean\":85.9,\"d_min\":85.9,\"d_max\":85.9,"
                "\"median_signal_ms\":4000,\"unstable\":false}]}",
                json);
    cJSON_Delete(json);
}

void test_api_score_to_json_rejects_result_count_over_max(void) {
    scorer_report_t report = {0};
    report.result_count = SCORER_RESULTS_MAX + 1;
    cJSON *json = NULL;

    TEST_ASSERT_LESS_THAN_INT(0, api_score_to_json(&report, &json));
    TEST_ASSERT_NULL(json);
    TEST_ASSERT_LESS_THAN_INT(0, api_score_to_json(NULL, &json));
}

void test_api_live_alert_to_json_wraps_alert_in_live_message(void) {
    alert_t alert = make_alert();
    cJSON *json = NULL;

    TEST_ASSERT_EQUAL_INT(0, api_live_alert_to_json(&alert, &json));
    assert_json("{\"kind\":\"alert\",\"data\":{\"id\":7,\"rule\":\"ssh_bruteforce\","
                "\"mitre\":\"T1110.001\",\"actor\":\"203.0.113.5\","
                "\"timestamp_ms\":1760440012000,\"last_seen_ms\":1760440012000,"
                "\"repeat_count\":1,\"severity\":\"high\",\"confidence\":0.9,"
                "\"event_ids\":[1,2,3],\"chain_id\":null}}",
                json);
    cJSON_Delete(json);
}

void test_api_live_alert_to_json_rejects_invalid_alert(void) {
    alert_t alert = make_alert();
    alert.event_count = ALERT_EVENTS_MAX + 1;
    cJSON *json = NULL;

    TEST_ASSERT_LESS_THAN_INT(0, api_live_alert_to_json(&alert, &json));
    TEST_ASSERT_NULL(json);
}

void test_api_rejected_to_json_maps_every_field(void) {
    rejected_line_t line = {0};
    line.id = 4;
    line.timestamp_ms = 1760440003000;
    line.source = SOURCE_AUTH;
    strcpy(line.raw, "sshd[812]: something unexpected");
    strcpy(line.reason, "unknown auth.log line");
    cJSON *json = NULL;

    TEST_ASSERT_EQUAL_INT(0, api_rejected_to_json(&line, &json));
    assert_json("{\"id\":4,\"timestamp_ms\":1760440003000,\"source\":\"auth\","
                "\"raw\":\"sshd[812]: something unexpected\","
                "\"reason\":\"unknown auth.log line\"}",
                json);
    cJSON_Delete(json);
    TEST_ASSERT_LESS_THAN_INT(0, api_rejected_to_json(NULL, &json));
    TEST_ASSERT_NULL(json);
}

void test_api_to_json_clears_out_on_null_input(void) {
    cJSON *stale = cJSON_CreateObject();
    cJSON *json = stale;
    TEST_ASSERT_LESS_THAN_INT(0, api_event_to_json(NULL, &json));
    TEST_ASSERT_NULL(json);
    json = stale;
    TEST_ASSERT_LESS_THAN_INT(0, api_alert_to_json(NULL, &json));
    TEST_ASSERT_NULL(json);
    json = stale;
    TEST_ASSERT_LESS_THAN_INT(0, api_live_alert_to_json(NULL, &json));
    TEST_ASSERT_NULL(json);
    json = stale;
    TEST_ASSERT_LESS_THAN_INT(0, api_score_to_json(NULL, &json));
    TEST_ASSERT_NULL(json);
    cJSON_Delete(stale);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_api_event_to_json_maps_every_field);
    RUN_TEST(test_api_event_to_json_writes_empty_details_as_empty_object);
    RUN_TEST(test_api_event_to_json_rejects_invalid_details);
    RUN_TEST(test_api_event_to_json_maps_service_response_type);
    RUN_TEST(test_api_event_to_json_rejects_null_arguments);
    RUN_TEST(test_api_alert_to_json_writes_unchained_alert_with_null_chain);
    RUN_TEST(test_api_alert_to_json_writes_chain_id_when_correlated);
    RUN_TEST(test_api_alert_to_json_rejects_event_count_over_max);
    RUN_TEST(test_api_score_to_json_writes_report_and_missed_technique_as_null);
    RUN_TEST(test_api_score_to_json_rejects_result_count_over_max);
    RUN_TEST(test_api_live_alert_to_json_wraps_alert_in_live_message);
    RUN_TEST(test_api_live_alert_to_json_rejects_invalid_alert);
    RUN_TEST(test_api_rejected_to_json_maps_every_field);
    RUN_TEST(test_api_to_json_clears_out_on_null_input);
    return UNITY_END();
}
