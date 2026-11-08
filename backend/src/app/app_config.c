#include "app_config.h"

#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define GROUND_TRUTH_FILE "ground-truth.jsonl"

/* Appends src to out at *len. Returns -1 when it does not fit. */
static int append(char *out, size_t out_size, size_t *len, const char *src) {
    size_t src_len = strlen(src);
    if (*len + src_len >= out_size) {
        return -1;
    }
    for (size_t i = 0; i <= src_len; i++) {
        out[*len + i] = src[i];
    }
    *len += src_len;
    return 0;
}

static int read_string(const char *name, const char *fallback, char *out) {
    const char *value = getenv(name);
    size_t len = 0;
    out[0] = '\0';
    return append(out, APP_CONFIG_VALUE_MAX, &len, value != NULL ? value : fallback);
}

static int read_port(const char *name, int *out) {
    const char *value = getenv(name);
    if (value == NULL) {
        *out = APP_API_PORT_DEFAULT;
        return 0;
    }
    char *end = NULL;
    errno = 0;
    long port = strtol(value, &end, 10);
    if (errno != 0 || end == value || *end != '\0' || port < 1 || port > 65535) {
        return -1;
    }
    *out = (int)port;
    return 0;
}

int app_config_from_env(app_config_t *out) {
    if (out == NULL) {
        return -1;
    }
    if (read_string("SIEM_DB_DSN", "", out->dsn) != 0 ||
        read_string("SIEM_RUNS_DIR", APP_RUNS_DIR_DEFAULT, out->runs_dir) != 0 ||
        read_port("SIEM_API_PORT", &out->api_port) != 0 ||
        read_string("SIEM_RULES_DIR", APP_RULES_DIR_DEFAULT, out->rules_dir) != 0) {
        return -1;
    }
    return 0;
}

static int join_truth_path(const char *runs_dir, const char *date, char *out, size_t out_size) {
    size_t len = 0;
    out[0] = '\0';
    if (append(out, out_size, &len, runs_dir) != 0 || append(out, out_size, &len, "/") != 0 ||
        append(out, out_size, &len, date) != 0 || append(out, out_size, &len, "/") != 0 ||
        append(out, out_size, &len, GROUND_TRUTH_FILE) != 0) {
        return -1;
    }
    return 0;
}

int app_find_latest_ground_truth(const char *runs_dir, char *out, size_t out_size) {
    if (runs_dir == NULL || out == NULL || out_size == 0) {
        return -1;
    }
    DIR *dir = opendir(runs_dir);
    if (dir == NULL) {
        return -1;
    }
    char latest[256] = "";
    char candidate[1024];
    const struct dirent *entry = NULL;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.' || strcmp(entry->d_name, latest) <= 0) {
            continue;
        }
        if (join_truth_path(runs_dir, entry->d_name, candidate, sizeof(candidate)) == 0 &&
            access(candidate, R_OK) == 0) {
            size_t len = 0;
            (void)append(latest, sizeof(latest), &len, entry->d_name);
        }
    }
    closedir(dir);
    if (latest[0] == '\0') {
        return -1;
    }
    return join_truth_path(runs_dir, latest, out, out_size);
}
