#include <string.h>

#include <siem/event.h>
#include <unity.h>

#include "../parser_agent_json.h"

void setUp(void) {}

void tearDown(void) {}

void test_parser_parse_agent_json_parses_new_process(void) {
    const char *line = "{\"type\":\"new_process\",\"timestamp_ms\":1760440001000,"
                       "\"host\":\"poste\",\"pid\":123,\"ppid\":1,\"user\":\"user\","
                       "\"exe\":\"/bin/sh\",\"cmdline\":\"sh script.sh\"}";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_agent_json(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL_INT64(1760440001000, event.timestamp_ms);
    TEST_ASSERT_EQUAL(SOURCE_AGENT, event.source);
    TEST_ASSERT_EQUAL(EVENT_NEW_PROCESS, event.type);
    TEST_ASSERT_EQUAL_STRING("poste", event.actor);
    TEST_ASSERT_EQUAL_STRING("/bin/sh", event.target);
    TEST_ASSERT_EQUAL_STRING(line, event.raw);

    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"pid\":123"));
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"cmdline\":\"sh script.sh\""));
    TEST_ASSERT_EQUAL_STRING("/bin/sh", event.process_executable);
}

void test_parser_parse_agent_json_parses_outbound_connection(void) {
    const char *line = "{\"type\":\"outbound_conn\",\"timestamp_ms\":1760440002000,"
                       "\"host\":\"poste\",\"pid\":123,\"proc\":\"curl\","
                       "\"dest_ip\":\"10.10.0.10\",\"dest_port\":80,\"proto\":\"tcp\"}";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_agent_json(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL_INT64(1760440002000, event.timestamp_ms);
    TEST_ASSERT_EQUAL(SOURCE_AGENT, event.source);
    TEST_ASSERT_EQUAL(EVENT_OUTBOUND_CONN, event.type);
    TEST_ASSERT_EQUAL_STRING("curl", event.actor);
    TEST_ASSERT_EQUAL_STRING("10.10.0.10:80", event.target);
    TEST_ASSERT_EQUAL_STRING(line, event.raw);

    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"proto\":\"tcp\""));
}

void test_parser_parse_agent_json_rejects_invalid_json(void) {
    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(
        0, parser_parse_agent_json("{invalid json", &event, reason, sizeof(reason)));

    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

void test_parser_parse_agent_json_rejects_missing_fields(void) {
    const char *line = "{\"type\":\"new_process\"}";

    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(0, parser_parse_agent_json(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_parser_parse_agent_json_parses_new_process);
    RUN_TEST(test_parser_parse_agent_json_parses_outbound_connection);
    RUN_TEST(test_parser_parse_agent_json_rejects_invalid_json);
    RUN_TEST(test_parser_parse_agent_json_rejects_missing_fields);

    return UNITY_END();
}
