#include <string.h>

#include <siem/event.h>
#include <unity.h>

#include "../parser_access_log.h"

void setUp(void) {}

void tearDown(void) {}

void test_parser_parse_access_log_parses_a_get_request(void) {
    const char *line = "172.18.0.2 - - [07/Nov/2026:14:03:18 +0000] [1794060198.000] "
                       "\"GET /search?q=%3Cscript%3E HTTP/1.1\" 404 153 \"-\" \"curl/7.88.1\" \"\"";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_access_log(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL_INT64(1794060198000, event.timestamp_ms);
    TEST_ASSERT_EQUAL(SOURCE_WEB, event.source);
    TEST_ASSERT_EQUAL(EVENT_HTTP_REQUEST, event.type);
    TEST_ASSERT_EQUAL_STRING("172.18.0.2", event.actor);
    TEST_ASSERT_EQUAL_STRING("/search?q=%3Cscript%3E", event.target);
    TEST_ASSERT_EQUAL_STRING(line, event.raw);
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"method\":\"GET\""));
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"status\":404"));
}

void test_parser_parse_access_log_parses_a_post_request(void) {
    const char *line = "172.18.0.2 - - [07/Nov/2026:14:03:18 +0000] [1794060198.000] "
                       "\"POST /comment HTTP/1.1\" 200 42 \"-\" \"curl/7.88.1\" \"\"";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_access_log(line, &event, reason, sizeof(reason)));

    TEST_ASSERT_EQUAL_STRING("/comment", event.target);
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"method\":\"POST\""));
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"status\":200"));
}

void test_parser_parse_access_log_uses_msec_for_millisecond_precision(void) {
    /* $time_local alone only has a 1-second resolution: the millisecond
     * digits only ever come from the added [$msec] field. */
    const char *line = "172.18.0.2 - - [07/Nov/2026:14:03:18 +0000] [1794060198.823] "
                       "\"GET / HTTP/1.1\" 200 10 \"-\" \"curl/7.88.1\" \"\"";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_access_log(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_EQUAL_INT64(1794060198823, event.timestamp_ms);
}

void test_parser_parse_access_log_captures_the_request_body(void) {
    const char *line =
        "172.18.0.2 - - [07/Nov/2026:14:03:18 +0000] [1794060198.000] "
        "\"POST /login HTTP/1.1\" 200 10 \"-\" \"curl/7.88.1\" \"username=admin'--&password=x\"";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_access_log(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "username=admin'--&password=x"));
    TEST_ASSERT_EQUAL_STRING("username=admin'--&password=x", event.http_body);
}

void test_parser_parse_access_log_keeps_a_body_longer_than_128_bytes(void) {
    /* Un corps multipart (upload) depasse largement 128 octets avant meme
     * d'atteindre le champ filename= : EVENT_FIELD_MAX (128) est le mauvais
     * calibre pour le corps, qui a sa propre marge dans details_json. */
    char line[1024];
    snprintf(line, sizeof(line),
             "172.18.0.2 - - [07/Nov/2026:14:03:18 +0000] [1794060198.000] "
             "\"POST /upload HTTP/1.1\" 404 279 \"-\" \"curl/7.88.1\" "
             "\"--------------------------fc94698477c3b5cb\\x0D\\x0AContent-Disposition: "
             "form-data; name=\\x22file\\x22; filename=\\x22shell.php\\x22\\x0D\\x0AContent-Type: "
             "application/x-php\\x0D\\x0A\\x0D\\x0A<?php echo 1; ?>\\x0A\\x0D\\x0A"
             "--------------------------fc94698477c3b5cb--\\x0D\\x0A\"");

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_access_log(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "filename="));
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "shell.php"));
}

void test_parser_parse_access_log_empty_body_for_a_get_request(void) {
    const char *line = "172.18.0.2 - - [07/Nov/2026:14:03:18 +0000] [1794060198.000] "
                       "\"GET / HTTP/1.1\" 200 10 \"-\" \"curl/7.88.1\" \"\"";

    event_t event;
    char reason[128];

    TEST_ASSERT_EQUAL_INT(0, parser_parse_access_log(line, &event, reason, sizeof(reason)));
    TEST_ASSERT_NOT_NULL(strstr(event.details_json, "\"body\":\"\""));
}

void test_parser_parse_access_log_rejects_malformed_line(void) {
    event_t event;
    char reason[128];

    TEST_ASSERT_LESS_THAN_INT(0,
                              parser_parse_access_log("garbage", &event, reason, sizeof(reason)));
    TEST_ASSERT_GREATER_THAN_UINT(0, strlen(reason));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_parser_parse_access_log_parses_a_get_request);
    RUN_TEST(test_parser_parse_access_log_parses_a_post_request);
    RUN_TEST(test_parser_parse_access_log_uses_msec_for_millisecond_precision);
    RUN_TEST(test_parser_parse_access_log_captures_the_request_body);
    RUN_TEST(test_parser_parse_access_log_keeps_a_body_longer_than_128_bytes);
    RUN_TEST(test_parser_parse_access_log_empty_body_for_a_get_request);
    RUN_TEST(test_parser_parse_access_log_rejects_malformed_line);

    return UNITY_END();
}
