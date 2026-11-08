#include <string.h>

#include <siem/event.h>
#include <unity.h>

#include "../parser_auth_log.h"

void setUp(void) {}

void tearDown(void) {}

void test_parser_parse_auth_log_parses_failed_password(void) {
    const char *line = "2026-11-07T14:06:41.526335+00:00 6d1b9e575eec sshd[277]: "
                       "Failed password for admin from 172.18.0.3 port 38756 ssh2";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_auth_log(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL_INT64(1794060401526, event.timestamp_ms);
    TEST_ASSERT_EQUAL(SOURCE_AUTH, event.source);
    TEST_ASSERT_EQUAL(EVENT_AUTH_FAIL, event.type);
    TEST_ASSERT_EQUAL_STRING("172.18.0.3", event.actor);
    TEST_ASSERT_EQUAL_STRING("ssh:38756", event.target);
    TEST_ASSERT_EQUAL_STRING(line, event.raw);
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"user\":\"admin\""));
    TEST_ASSERT_EQUAL_STRING("admin", event.user_name);
}

void test_parser_parse_auth_log_parses_failed_password_invalid_user(void) {
    const char *line = "2026-11-07T14:03:15.428781+00:00 4f40086f1b0f sshd[30]: "
                       "Failed password for invalid user test from 172.18.0.2 port 35430 ssh2";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_auth_log(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL(EVENT_AUTH_FAIL, event.type);
    TEST_ASSERT_EQUAL_STRING("172.18.0.2", event.actor);
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"user\":\"test\""));
}

void test_parser_parse_auth_log_parses_accepted_password(void) {
    const char *line = "2026-11-07T14:06:41.562613+00:00 6d1b9e575eec sshd[283]: "
                       "Accepted password for admin from 172.18.0.3 port 38774 ssh2";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_auth_log(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL(SOURCE_AUTH, event.source);
    TEST_ASSERT_EQUAL(EVENT_AUTH_SUCCESS, event.type);
    TEST_ASSERT_EQUAL_STRING("172.18.0.3", event.actor);
    TEST_ASSERT_EQUAL_STRING("ssh:38774", event.target);
}

void test_parser_parse_auth_log_rejects_unrelated_sshd_line(void) {
    const char *line = "2026-11-07T14:06:41.611806+00:00 6d1b9e575eec sshd[290]: "
                       "Disconnected from user admin 172.18.0.3 port 38774";

    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(0, parser_parse_auth_log(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

void test_parser_parse_auth_log_rejects_malformed_line(void) {
    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(0, parser_parse_auth_log("garbage", &event, reason, sizeof(reason)));
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_parser_parse_auth_log_parses_failed_password);
    RUN_TEST(test_parser_parse_auth_log_parses_failed_password_invalid_user);
    RUN_TEST(test_parser_parse_auth_log_parses_accepted_password);
    RUN_TEST(test_parser_parse_auth_log_rejects_unrelated_sshd_line);
    RUN_TEST(test_parser_parse_auth_log_rejects_malformed_line);

    return UNITY_END();
}
