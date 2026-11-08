/* Runs app_run() in a thread against the contract fakes and talks to its API
 * over loopback, like the dashboard would. */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <unity.h>

#include "app_run.h"
#include "fakes.h"

static app_config_t config;
static volatile sig_atomic_t stop_requested;
static int run_result;

static void *run_thread(void *arg) {
    (void)arg;
    run_result = app_run(&config, &stop_requested);
    return NULL;
}

/* Asks the kernel for a free port, then releases it for the server. */
static int free_port(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    TEST_ASSERT_EQUAL_INT(0, bind(fd, (struct sockaddr *)&addr, sizeof(addr)));
    socklen_t len = sizeof(addr);
    TEST_ASSERT_EQUAL_INT(0, getsockname(fd, (struct sockaddr *)&addr, &len));
    close(fd);
    return ntohs(addr.sin_port);
}

static void copy(char *out, const char *text) {
    size_t i = 0;
    for (; text[i] != '\0'; i++) {
        out[i] = text[i];
    }
    out[i] = '\0';
}

void setUp(void) {
    fakes_reset();
    stop_requested = 0;
    run_result = 1;
    config = (app_config_t){0};
    copy(config.dsn, "SQLite://siem@db/siem");
    copy(config.runs_dir, "/nonexistent-runs");
    copy(config.rules_dir, "/nonexistent-rules");
    config.api_port = free_port();
}

void tearDown(void) {}

static void wait_for_collectors(void) {
    for (int i = 0; i < 200 && fake_collector_cb == NULL; i++) {
        usleep(10000);
    }
    TEST_ASSERT_NOT_NULL(fake_collector_cb);
}

static void http_get(const char *raw, char *out, size_t out_size) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    struct timeval timeout = {.tv_sec = 2, .tv_usec = 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)config.api_port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    TEST_ASSERT_EQUAL_INT(0, connect(fd, (struct sockaddr *)&addr, sizeof(addr)));
    TEST_ASSERT_EQUAL_INT((ssize_t)strlen(raw), send(fd, raw, strlen(raw), 0));
    size_t len = 0;
    while (len < out_size - 1) {
        ssize_t n = recv(fd, out + len, out_size - 1 - len, 0);
        if (n <= 0) {
            break;
        }
        len += (size_t)n;
        out[len] = '\0';
        const char *end = strstr(out, "\r\n\r\n");
        if (end != NULL && out[len - 1] == ']') {
            break;
        }
    }
    out[len] = '\0';
    close(fd);
}

void test_app_run_wires_collectors_detection_and_api_until_stopped(void) {
    pthread_t thread;
    TEST_ASSERT_EQUAL_INT(0, pthread_create(&thread, NULL, run_thread, NULL));
    wait_for_collectors();
    TEST_ASSERT_EQUAL_STRING("SQLite://siem@db/siem", fake_opened_dsn);
    TEST_ASSERT_EQUAL_STRING("/nonexistent-rules", fake_loaded_rules_dir);
    TEST_ASSERT_NOT_NULL(fake_reject_cb);

    event_t event = {0};
    event.type = EVENT_PORT_SCAN;
    event.timestamp_ms = 1760440000000;
    fake_collector_cb(&event, fake_collector_ctx);
    char response[4096];
    http_get("GET /api/alerts HTTP/1.1\r\nHost: x\r\n\r\n", response, sizeof(response));

    stop_requested = 1;
    TEST_ASSERT_EQUAL_INT(0, pthread_join(thread, NULL));
    TEST_ASSERT_EQUAL_STRING_LEN("HTTP/1.1 200", response, 12);
    TEST_ASSERT_NOT_NULL(strstr(response, "\"rule\":\"port_scan\""));
    TEST_ASSERT_EQUAL_INT(0, run_result);
    TEST_ASSERT_EQUAL_INT(0, fake_collectors_running);
    TEST_ASSERT_EQUAL_INT(0, fake_storage_is_open);
}

void test_app_run_fails_when_storage_cannot_open(void) {
    fake_storage_open_fails = 1;

    TEST_ASSERT_LESS_THAN_INT(0, app_run(&config, &stop_requested));
    TEST_ASSERT_EQUAL_INT(0, fake_collectors_running);
}

void test_app_run_closes_storage_when_collectors_fail(void) {
    fake_collectors_start_fails = 1;

    TEST_ASSERT_LESS_THAN_INT(0, app_run(&config, &stop_requested));
    TEST_ASSERT_EQUAL_INT(0, fake_storage_is_open);
}

void test_app_run_rejects_null_arguments(void) {
    TEST_ASSERT_LESS_THAN_INT(0, app_run(NULL, &stop_requested));
    TEST_ASSERT_LESS_THAN_INT(0, app_run(&config, NULL));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_app_run_wires_collectors_detection_and_api_until_stopped);
    RUN_TEST(test_app_run_fails_when_storage_cannot_open);
    RUN_TEST(test_app_run_closes_storage_when_collectors_fail);
    RUN_TEST(test_app_run_rejects_null_arguments);
    return UNITY_END();
}
