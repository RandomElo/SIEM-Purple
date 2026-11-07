#include <string.h>

#include <siem/event.h>
#include <unity.h>

#include "../parser_tcpdump_syn.h"

void setUp(void) {}

void tearDown(void) {}

/* A real line captured with the sensor's exact filter:
 * tcpdump -i eth0 -n -l -tt -Q in \
 *   'tcp[tcpflags] & (tcp-syn|tcp-ack) == tcp-syn' */
void test_parser_parse_tcpdump_syn_line_parses_a_syn_probe(void) {
    const char *line = "1794065993.824869 IP 172.20.0.3.32871 > 172.20.0.2.22: Flags [S], "
                       "seq 3156363128, win 64240, options [mss 1460,sackOK,TS val "
                       "3960539659 ecr 0,nop,wscale 10], length 0";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_tcpdump_syn_line(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL_INT64(1794065993824, event.timestamp_ms);
    TEST_ASSERT_EQUAL(SOURCE_NETWORK, event.source);
    TEST_ASSERT_EQUAL(EVENT_PORT_SCAN, event.type);
    TEST_ASSERT_EQUAL_STRING("172.20.0.3", event.actor);
    TEST_ASSERT_EQUAL_STRING("172.20.0.2:22", event.target);
    TEST_ASSERT_EQUAL_STRING(line, event.raw);
}

void test_parser_parse_tcpdump_syn_line_parses_another_port(void) {
    const char *line = "1794065993.825490 IP 172.20.0.3.38101 > 172.20.0.2.80: Flags [S], "
                       "seq 2729347365, win 64240, length 0";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_tcpdump_syn_line(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_EQUAL_STRING("172.20.0.2:80", event.target);
}

void test_parser_parse_tcpdump_syn_line_rejects_a_non_syn_line(void) {
    const char *line = "1794065993.900000 IP 172.20.0.2.22 > 172.20.0.3.32871: Flags [S.], "
                       "seq 1, ack 1, win 64240, length 0";

    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(0,
                              parser_parse_tcpdump_syn_line(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

void test_parser_parse_tcpdump_syn_line_rejects_a_banner_line(void) {
    const char *line = "listening on eth0, link-type EN10MB (Ethernet), snapshot length 262144 "
                       "bytes";

    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(0,
                              parser_parse_tcpdump_syn_line(line, &event, reason, sizeof(reason)));
}

void test_parser_parse_tcpdump_syn_line_rejects_malformed_line(void) {
    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(
        0, parser_parse_tcpdump_syn_line("garbage", &event, reason, sizeof(reason)));
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_parser_parse_tcpdump_syn_line_parses_a_syn_probe);
    RUN_TEST(test_parser_parse_tcpdump_syn_line_parses_another_port);
    RUN_TEST(test_parser_parse_tcpdump_syn_line_rejects_a_non_syn_line);
    RUN_TEST(test_parser_parse_tcpdump_syn_line_rejects_a_banner_line);
    RUN_TEST(test_parser_parse_tcpdump_syn_line_rejects_malformed_line);

    return UNITY_END();
}
