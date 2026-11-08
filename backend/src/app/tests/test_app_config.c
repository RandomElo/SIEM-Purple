#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <unity.h>

#include "app_config.h"

/* Writes a + b + c to out (sized by the caller). */
static void join(char *out, const char *a, const char *b, const char *c) {
    const char *parts[] = {a, b, c};
    size_t len = 0;
    for (size_t p = 0; p < 3; p++) {
        for (const char *s = parts[p]; *s != '\0'; s++) {
            out[len++] = *s;
        }
    }
    out[len] = '\0';
}

static char runs_dir[64];

static void make_run(const char *date, int with_truth) {
    char path[256];
    join(path, runs_dir, "/", date);
    TEST_ASSERT_EQUAL_INT(0, mkdir(path, 0700));
    if (with_truth) {
        char dir[256];
        join(dir, path, "", "");
        join(path, dir, "/ground-truth.jsonl", "");
        FILE *file = fopen(path, "w");
        TEST_ASSERT_NOT_NULL(file);
        (void)fclose(file);
    }
}

void setUp(void) {
    strcpy(runs_dir, "/tmp/siem-runs-XXXXXX");
    TEST_ASSERT_NOT_NULL(mkdtemp(runs_dir));
    unsetenv("SIEM_DB_DSN");
    unsetenv("SIEM_RUNS_DIR");
    unsetenv("SIEM_API_PORT");
    unsetenv("SIEM_RULES_DIR");
}

void tearDown(void) {
    char command[128];
    join(command, "rm -rf ", runs_dir, "");
    (void)system(command);
}

void test_app_config_from_env_uses_defaults(void) {
    app_config_t config;

    TEST_ASSERT_EQUAL_INT(0, app_config_from_env(&config));
    TEST_ASSERT_EQUAL_STRING("", config.dsn);
    TEST_ASSERT_EQUAL_STRING(APP_RUNS_DIR_DEFAULT, config.runs_dir);
    TEST_ASSERT_EQUAL_INT(8080, config.api_port);
    TEST_ASSERT_EQUAL_STRING(APP_RULES_DIR_DEFAULT, config.rules_dir);
}

void test_app_config_from_env_reads_variables(void) {
    setenv("SIEM_DB_DSN", "SQLite://siem@db/siem", 1);
    setenv("SIEM_RUNS_DIR", "/data/runs", 1);
    setenv("SIEM_API_PORT", "9090", 1);
    setenv("SIEM_RULES_DIR", "/data/rules", 1);
    app_config_t config;

    TEST_ASSERT_EQUAL_INT(0, app_config_from_env(&config));
    TEST_ASSERT_EQUAL_STRING("SQLite://siem@db/siem", config.dsn);
    TEST_ASSERT_EQUAL_STRING("/data/runs", config.runs_dir);
    TEST_ASSERT_EQUAL_INT(9090, config.api_port);
    TEST_ASSERT_EQUAL_STRING("/data/rules", config.rules_dir);
}

void test_app_config_from_env_rejects_invalid_port(void) {
    const char *ports[] = {"0", "65536", "80x", ""};
    for (size_t i = 0; i < sizeof(ports) / sizeof(ports[0]); i++) {
        setenv("SIEM_API_PORT", ports[i], 1);
        app_config_t config;
        TEST_ASSERT_LESS_THAN_INT_MESSAGE(0, app_config_from_env(&config), ports[i]);
    }
}

void test_app_config_from_env_rejects_too_long_value(void) {
    char long_dsn[APP_CONFIG_VALUE_MAX + 8];
    for (size_t i = 0; i < sizeof(long_dsn) - 1; i++) {
        long_dsn[i] = 'a';
    }
    long_dsn[sizeof(long_dsn) - 1] = '\0';
    setenv("SIEM_DB_DSN", long_dsn, 1);
    app_config_t config;

    TEST_ASSERT_LESS_THAN_INT(0, app_config_from_env(&config));
}

void test_app_find_latest_ground_truth_picks_most_recent_run(void) {
    make_run("2026-10-15", 1);
    make_run("2026-10-17", 1);
    make_run("2026-10-16", 1);
    char path[256];
    char expected[256];
    join(expected, runs_dir, "/2026-10-17", "/ground-truth.jsonl");

    TEST_ASSERT_EQUAL_INT(0, app_find_latest_ground_truth(runs_dir, path, sizeof(path)));
    TEST_ASSERT_EQUAL_STRING(expected, path);
}

void test_app_find_latest_ground_truth_skips_run_without_truth(void) {
    make_run("2026-10-15", 1);
    make_run("2026-10-16", 0);
    char path[256];
    char expected[256];
    join(expected, runs_dir, "/2026-10-15", "/ground-truth.jsonl");

    TEST_ASSERT_EQUAL_INT(0, app_find_latest_ground_truth(runs_dir, path, sizeof(path)));
    TEST_ASSERT_EQUAL_STRING(expected, path);
}

void test_app_find_latest_ground_truth_fails_without_any_run(void) {
    char path[256];

    TEST_ASSERT_LESS_THAN_INT(0, app_find_latest_ground_truth(runs_dir, path, sizeof(path)));
    TEST_ASSERT_LESS_THAN_INT(0, app_find_latest_ground_truth("/nonexistent", path, sizeof(path)));
}

void test_app_find_latest_ground_truth_rejects_too_small_buffer(void) {
    make_run("2026-10-15", 1);
    char path[8];

    TEST_ASSERT_LESS_THAN_INT(0, app_find_latest_ground_truth(runs_dir, path, sizeof(path)));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_app_config_from_env_uses_defaults);
    RUN_TEST(test_app_config_from_env_reads_variables);
    RUN_TEST(test_app_config_from_env_rejects_invalid_port);
    RUN_TEST(test_app_config_from_env_rejects_too_long_value);
    RUN_TEST(test_app_find_latest_ground_truth_picks_most_recent_run);
    RUN_TEST(test_app_find_latest_ground_truth_skips_run_without_truth);
    RUN_TEST(test_app_find_latest_ground_truth_fails_without_any_run);
    RUN_TEST(test_app_find_latest_ground_truth_rejects_too_small_buffer);
    return UNITY_END();
}
