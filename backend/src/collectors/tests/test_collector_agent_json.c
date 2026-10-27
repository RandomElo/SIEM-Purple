#include <string.h>

#include <siem/collector.h>
#include <unity.h>

#include "../collector_agent_json.h"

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

void test_collector_process_agent_line_sends_parsed_event(void) {
    const char *line = "{\"type\":\"new_process\",\"timestamp_ms\":1760440001000,"
                       "\"host\":\"poste\",\"pid\":123,\"ppid\":1,\"user\":\"user\","
                       "\"exe\":\"/bin/sh\",\"cmdline\":\"sh script.sh\"}";

    TEST_ASSERT_EQUAL_INT(
        0, collector_process_agent_line(line, receive_event, receive_rejected, NULL));

    TEST_ASSERT_EQUAL_INT(1, received_event_count);
    TEST_ASSERT_EQUAL_INT(0, received_rejected_count);
    TEST_ASSERT_EQUAL(SOURCE_AGENT, received_event.source);
    TEST_ASSERT_EQUAL(EVENT_NEW_PROCESS, received_event.type);
    TEST_ASSERT_EQUAL_INT64(1760440001000, received_event.timestamp_ms);
}

void test_collector_process_agent_line_rejects_invalid_line(void) {
    TEST_ASSERT_LESS_THAN_INT(
        0, collector_process_agent_line("{invalid", receive_event, receive_rejected, NULL));

    TEST_ASSERT_EQUAL_INT(0, received_event_count);
    TEST_ASSERT_EQUAL_INT(1, received_rejected_count);
    TEST_ASSERT_EQUAL(SOURCE_AGENT, received_rejected.source);
    TEST_ASSERT_EQUAL_STRING("{invalid", received_rejected.raw);
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(received_rejected.reason));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_collector_process_agent_line_sends_parsed_event);
    RUN_TEST(test_collector_process_agent_line_rejects_invalid_line);

    return UNITY_END();
}