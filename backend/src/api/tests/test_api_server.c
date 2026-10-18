/* Drives the real server over loopback TCP: each request is written on a raw
 * socket while the test polls the server until the answer is complete. */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <unity.h>

#include "api_server.h"
#include "fake_storage.h"

#define RESPONSE_MAX 8192

static api_server_t *server;
static scorer_report_t score_report;
static int score_available;

static int fake_get_score(void *ctx, scorer_report_t *out, int *out_available) {
    (void)ctx;
    *out_available = score_available;
    if (score_available) {
        *out = score_report;
    }
    return 0;
}

void setUp(void) {
    fake_storage_reset();
    score_available = 0;
    api_server_config_t config = {0};
    config.get_score = fake_get_score;
    config.cors_origin = "http://localhost:5173";
    TEST_ASSERT_EQUAL_INT(0, api_server_create("http://127.0.0.1:0", &config, &server));
}

void tearDown(void) {
    api_server_destroy(server);
    server = NULL;
}

static int connect_client(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(0, fd);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)api_server_port(server));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    TEST_ASSERT_EQUAL_INT(0, connect(fd, (struct sockaddr *)&addr, sizeof(addr)));
    return fd;
}

/* Polls the server and reads until `done` says the bytes received so far are
 * a complete answer, or about two seconds have passed. */
static size_t read_until(int fd, char *out, int (*done)(const char *, size_t)) {
    size_t len = 0;
    out[0] = '\0';
    for (int i = 0; i < 200 && !done(out, len); i++) {
        api_server_poll(server, 10);
        ssize_t n = recv(fd, out + len, RESPONSE_MAX - 1 - len, MSG_DONTWAIT);
        if (n > 0) {
            len += (size_t)n;
            out[len] = '\0';
        }
    }
    return len;
}

static int http_complete(const char *data, size_t len) {
    const char *end = strstr(data, "\r\n\r\n");
    const char *length = strstr(data, "Content-Length: ");
    if (end == NULL || length == NULL) {
        return 0;
    }
    size_t body = (size_t)strtoul(length + 16, NULL, 10);
    return len >= (size_t)(end + 4 - data) + body;
}

static int headers_complete(const char *data, size_t len) {
    (void)len;
    return strstr(data, "\r\n\r\n") != NULL;
}

static void request(const char *raw, char *response) {
    int fd = connect_client();
    TEST_ASSERT_EQUAL_INT((ssize_t)strlen(raw), send(fd, raw, strlen(raw), 0));
    read_until(fd, response, http_complete);
    close(fd);
}

static const char *body_of(const char *response) {
    const char *end = strstr(response, "\r\n\r\n");
    TEST_ASSERT_NOT_NULL(end);
    return end + 4;
}

void test_api_server_serves_events_as_json_with_cors(void) {
    event_t event = {0};
    event.id = 3;
    fake_storage_push_event(&event);
    char response[RESPONSE_MAX];

    request("GET /api/events?limit=5 HTTP/1.1\r\nHost: x\r\n\r\n", response);

    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 200", response, 12);
    TEST_ASSERT_NOT_NULL(strstr(response, "Content-Type: application/json\r\n"));
    TEST_ASSERT_NOT_NULL(
        strstr(response, "Access-Control-Allow-Origin: http://localhost:5173\r\n"));
    TEST_ASSERT_EQUAL_size_t(5, fake_last_limit);
    TEST_ASSERT_EQUAL_STRING_LEN("[{\"id\":3,", body_of(response), 9);
}

void test_api_server_serves_rejected_lines(void) {
    rejected_line_t line = {0};
    line.id = 9;
    fake_storage_push_rejected(&line);
    char response[RESPONSE_MAX];

    request("GET /api/rejected HTTP/1.1\r\nHost: x\r\n\r\n", response);

    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 200", response, 12);
    TEST_ASSERT_EQUAL_STRING_LEN("[{\"id\":9,", body_of(response), 9);
}

void test_api_server_reports_invalid_query(void) {
    char response[RESPONSE_MAX];

    request("GET /api/alerts?since=abc HTTP/1.1\r\nHost: x\r\n\r\n", response);

    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 400", response, 12);
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"invalid since\"}", body_of(response));
}

void test_api_server_serves_score_once_available(void) {
    char response[RESPONSE_MAX];
    request("GET /api/score HTTP/1.1\r\nHost: x\r\n\r\n", response);
    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 503", response, 12);

    score_report = (scorer_report_t){0};
    score_report.true_positives = 2;
    score_available = 1;
    request("GET /api/score HTTP/1.1\r\nHost: x\r\n\r\n", response);

    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 200", response, 12);
    TEST_ASSERT_EQUAL_STRING_LEN("{\"true_positives\":2,", body_of(response), 20);
}

void test_api_server_answers_unknown_path_with_404(void) {
    char response[RESPONSE_MAX];

    request("GET /nope HTTP/1.1\r\nHost: x\r\n\r\n", response);

    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 404", response, 12);
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"not found\"}", body_of(response));
}

void test_api_server_rejects_other_methods(void) {
    char response[RESPONSE_MAX];

    request("POST /api/events HTTP/1.1\r\nHost: x\r\nContent-Length: 0\r\n\r\n", response);

    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 405", response, 12);
    TEST_ASSERT_EQUAL_STRING("{\"error\":\"method not allowed\"}", body_of(response));
}

void test_api_server_answers_cors_preflight(void) {
    char response[RESPONSE_MAX];

    request("OPTIONS /api/events HTTP/1.1\r\nHost: x\r\nOrigin: http://localhost:5173\r\n\r\n",
            response);

    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 204", response, 12);
    TEST_ASSERT_NOT_NULL(strstr(response, "Access-Control-Allow-Methods: GET, OPTIONS\r\n"));
}

void test_api_server_pushes_broadcast_to_live_clients(void) {
    int fd = connect_client();
    const char *upgrade = "GET /ws/live HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\n"
                          "Connection: Upgrade\r\nSec-WebSocket-Version: 13\r\n"
                          "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n";
    TEST_ASSERT_EQUAL_INT((ssize_t)strlen(upgrade), send(fd, upgrade, strlen(upgrade), 0));
    char response[RESPONSE_MAX];
    read_until(fd, response, headers_complete);
    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 101", response, 12);
    TEST_ASSERT_NOT_NULL(strstr(response, "Sec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo="));

    TEST_ASSERT_EQUAL_INT(0, api_server_broadcast(server, "{\"kind\":\"alert\"}"));
    unsigned char frame[64] = {0};
    size_t len = 0;
    for (int i = 0; i < 200 && len < 18; i++) {
        api_server_poll(server, 10);
        ssize_t n = recv(fd, frame + len, sizeof(frame) - len, MSG_DONTWAIT);
        if (n > 0) {
            len += (size_t)n;
        }
    }
    close(fd);

    /* FIN + text opcode, unmasked payload of 16 bytes. */
    TEST_ASSERT_EQUAL_size_t(18, len);
    TEST_ASSERT_EQUAL_HEX8(0x81, frame[0]);
    TEST_ASSERT_EQUAL_UINT8(16, frame[1]);
    TEST_ASSERT_EQUAL_STRING_LEN("{\"kind\":\"alert\"}", (const char *)frame + 2, 16);
}

void test_api_server_create_rejects_bad_arguments(void) {
    api_server_t *other = NULL;
    api_server_config_t config = {0};

    TEST_ASSERT_LESS_THAN_INT(0, api_server_create("http://127.0.0.1:0", NULL, &other));
    TEST_ASSERT_LESS_THAN_INT(0, api_server_create("http://256.0.0.1:1", &config, &other));
    TEST_ASSERT_NULL(other);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_api_server_serves_events_as_json_with_cors);
    RUN_TEST(test_api_server_serves_rejected_lines);
    RUN_TEST(test_api_server_reports_invalid_query);
    RUN_TEST(test_api_server_serves_score_once_available);
    RUN_TEST(test_api_server_answers_unknown_path_with_404);
    RUN_TEST(test_api_server_rejects_other_methods);
    RUN_TEST(test_api_server_answers_cors_preflight);
    RUN_TEST(test_api_server_pushes_broadcast_to_live_clients);
    RUN_TEST(test_api_server_create_rejects_bad_arguments);
    return UNITY_END();
}
