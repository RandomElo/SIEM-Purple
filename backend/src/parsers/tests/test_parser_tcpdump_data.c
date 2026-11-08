#include <string.h>

#include <siem/event.h>
#include <unity.h>

#include "../parser_tcpdump_data.h"

void setUp(void) {}

void tearDown(void) {}

/* The target (172.20.0.2:22) pushes data back to 172.20.0.3: the TCP
 * connection actually completed, something a half-open SYN scan never
 * does. */
void test_parser_parse_tcpdump_data_line_parses_a_push_from_the_target(void) {
    const char *line = "1794065994.120000 IP 172.20.0.2.22 > 172.20.0.3.32871: Flags [P.], "
                       "seq 1:22, ack 1, win 65535, length 21";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_tcpdump_data_line(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL_INT64(1794065994120, event.timestamp_ms);
    TEST_ASSERT_EQUAL(SOURCE_NETWORK, event.source);
    TEST_ASSERT_EQUAL(EVENT_SERVICE_RESPONSE, event.type);
    TEST_ASSERT_EQUAL_STRING("172.20.0.3", event.actor);
    TEST_ASSERT_EQUAL_STRING("172.20.0.2:22", event.target);
    TEST_ASSERT_EQUAL_STRING(line, event.raw);
}

void test_parser_parse_tcpdump_data_line_accepts_push_without_ack_flag(void) {
    /* Le capteur ne capture ce signal que dans le sens sortant (-Q out,
     * lab/sensor/) : la source est toujours la cible elle-meme. */
    const char *line = "1794065994.130000 IP 172.20.0.2.80 > 172.20.0.3.41002: Flags [P], "
                       "seq 1:5, win 64240, length 4";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_tcpdump_data_line(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_EQUAL_STRING("172.20.0.3", event.actor);
    TEST_ASSERT_EQUAL_STRING("172.20.0.2:80", event.target);
}

void test_parser_parse_tcpdump_data_line_rejects_a_bare_syn(void) {
    const char *line = "1794065993.824869 IP 172.20.0.3.32871 > 172.20.0.2.22: Flags [S], "
                       "seq 3156363128, win 64240, length 0";

    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(0,
                              parser_parse_tcpdump_data_line(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

void test_parser_parse_tcpdump_data_line_rejects_a_bare_ack(void) {
    /* The completing ACK of the handshake carries no data: not a useful
     * signal on its own, only the data push afterwards is. */
    const char *line = "1794065994.100000 IP 172.20.0.3.32871 > 172.20.0.2.22: Flags [.], "
                       "ack 1, win 64240, length 0";

    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(0,
                              parser_parse_tcpdump_data_line(line, &event, reason, sizeof(reason)));
}

void test_parser_parse_tcpdump_data_line_rejects_malformed_line(void) {
    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(
        0, parser_parse_tcpdump_data_line("garbage", &event, reason, sizeof(reason)));
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_parser_parse_tcpdump_data_line_parses_a_push_from_the_target);
    RUN_TEST(test_parser_parse_tcpdump_data_line_accepts_push_without_ack_flag);
    RUN_TEST(test_parser_parse_tcpdump_data_line_rejects_a_bare_syn);
    RUN_TEST(test_parser_parse_tcpdump_data_line_rejects_a_bare_ack);
    RUN_TEST(test_parser_parse_tcpdump_data_line_rejects_malformed_line);

    return UNITY_END();
}
