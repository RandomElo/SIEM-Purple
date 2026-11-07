#include <string.h>

#include <siem/collector.h>
#include <unity.h>

#include "../collector_auth_log.h"

static event_t received_event;
static rejected_line_t received_rejected;
static int received_event_count;
static int received_rejected_count;

static void receive_event(const event_t *event, void *ctx) {
    (void)ctx;
    received_event = *event;
    received_event_count++;
}

static void receive_rejected(const rejected_line_t *line, void *ctx) {
    (void)ctx;
    received_rejected = *line;
    received_rejected_count++;
}

void setUp(void) {
    received_event = (event_t){0};
    received_rejected = (rejected_line_t){0};
    received_event_count = 0;
    received_rejected_count = 0;
}

void tearDown(void) {}

void test_collector_process_auth_line_sends_parsed_event(void) {
    const char *line = "2026-11-07T14:06:41.526335+00:00 6d1b9e575eec sshd[277]: "
                       "Failed password for admin from 172.18.0.3 port 38756 ssh2";

    TEST_ASSERT_EQUAL_INT(0,
                          collector_process_auth_line(line, receive_event, receive_rejected, NULL));

    TEST_ASSERT_EQUAL_INT(1, received_event_count);
    TEST_ASSERT_EQUAL_INT(0, received_rejected_count);
    TEST_ASSERT_EQUAL(SOURCE_AUTH, received_event.source);
    TEST_ASSERT_EQUAL(EVENT_AUTH_FAIL, received_event.type);
    TEST_ASSERT_EQUAL_STRING("172.18.0.3", received_event.actor);
}

void test_collector_process_auth_line_rejects_unrelated_line(void) {
    const char *line = "2026-11-07T14:06:41.611806+00:00 6d1b9e575eec sshd[290]: "
                       "Disconnected from user admin 172.18.0.3 port 38774";

    TEST_ASSERT_LESS_THAN_INT(
        0, collector_process_auth_line(line, receive_event, receive_rejected, NULL));

    TEST_ASSERT_EQUAL_INT(0, received_event_count);
    TEST_ASSERT_EQUAL_INT(1, received_rejected_count);
    TEST_ASSERT_EQUAL(SOURCE_AUTH, received_rejected.source);
    TEST_ASSERT_EQUAL_STRING(line, received_rejected.raw);
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(received_rejected.reason));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_collector_process_auth_line_sends_parsed_event);
    RUN_TEST(test_collector_process_auth_line_rejects_unrelated_line);

    return UNITY_END();
}
