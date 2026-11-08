#include <string.h>

#include <siem/collector.h>
#include <unity.h>

#include "../collector_network_log.h"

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

void test_collector_process_network_log_line_sends_parsed_event(void) {
    const char *line = "1794065993.824869 IP 172.20.0.3.32871 > 172.20.0.2.22: Flags [S], "
                       "seq 3156363128, win 64240, length 0";

    TEST_ASSERT_EQUAL_INT(
        0, collector_process_network_log_line(line, receive_event, receive_rejected, NULL));

    TEST_ASSERT_EQUAL_INT(1, received_event_count);
    TEST_ASSERT_EQUAL_INT(0, received_rejected_count);
    TEST_ASSERT_EQUAL(SOURCE_NETWORK, received_event.source);
    TEST_ASSERT_EQUAL(EVENT_PORT_SCAN, received_event.type);
    TEST_ASSERT_EQUAL_STRING("172.20.0.3", received_event.actor);
}

void test_collector_process_network_log_line_falls_back_to_the_data_parser(void) {
    const char *line = "1794065994.120000 IP 172.20.0.2.22 > 172.20.0.3.32871: Flags [P.], "
                       "seq 1:22, ack 1, win 65535, length 21";

    TEST_ASSERT_EQUAL_INT(
        0, collector_process_network_log_line(line, receive_event, receive_rejected, NULL));

    TEST_ASSERT_EQUAL_INT(1, received_event_count);
    TEST_ASSERT_EQUAL_INT(0, received_rejected_count);
    TEST_ASSERT_EQUAL(EVENT_SERVICE_RESPONSE, received_event.type);
    TEST_ASSERT_EQUAL_STRING("172.20.0.3", received_event.actor);
}

void test_collector_process_network_log_line_rejects_invalid_line(void) {
    TEST_ASSERT_LESS_THAN_INT(
        0, collector_process_network_log_line("garbage", receive_event, receive_rejected, NULL));

    TEST_ASSERT_EQUAL_INT(0, received_event_count);
    TEST_ASSERT_EQUAL_INT(1, received_rejected_count);
    TEST_ASSERT_EQUAL(SOURCE_NETWORK, received_rejected.source);
    TEST_ASSERT_EQUAL_STRING("garbage", received_rejected.raw);
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(received_rejected.reason));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_collector_process_network_log_line_sends_parsed_event);
    RUN_TEST(test_collector_process_network_log_line_falls_back_to_the_data_parser);
    RUN_TEST(test_collector_process_network_log_line_rejects_invalid_line);

    return UNITY_END();
}
