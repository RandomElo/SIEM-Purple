/* In-memory stand-in for siem/storage.h, used by the api tests. */
#include "fake_storage.h"

#include <stdlib.h>

static event_t fake_events[FAKE_STORAGE_MAX];
static size_t fake_event_count;
static alert_t fake_alerts[FAKE_STORAGE_MAX];
static size_t fake_alert_count;
static rejected_line_t fake_rejected[FAKE_STORAGE_MAX];
static size_t fake_rejected_count;
static int fake_fail;

int64_t fake_last_since_ms;
size_t fake_last_limit;

void fake_storage_reset(void) {
    const event_t empty_event = {0};
    const alert_t empty_alert = {0};
    for (size_t i = 0; i < FAKE_STORAGE_MAX; i++) {
        fake_events[i] = empty_event;
        fake_alerts[i] = empty_alert;
    }
    fake_event_count = 0;
    fake_alert_count = 0;
    fake_rejected_count = 0;
    fake_fail = 0;
    fake_last_since_ms = -1;
    fake_last_limit = 0;
}

void fake_storage_fail_next(void) {
    fake_fail = 1;
}

void fake_storage_push_event(const event_t *event) {
    fake_events[fake_event_count++] = *event;
}

void fake_storage_push_alert(const alert_t *alert) {
    fake_alerts[fake_alert_count++] = *alert;
}

int storage_open(const char *dsn, storage_t **out) {
    (void)dsn;
    *out = NULL;
    return -1;
}

void storage_close(storage_t *storage) {
    (void)storage;
}

int storage_add_event(storage_t *storage, const event_t *event, int64_t *out_id) {
    (void)storage;
    fake_storage_push_event(event);
    if (out_id != NULL) {
        *out_id = (int64_t)fake_event_count;
    }
    return 0;
}

int storage_add_alert(storage_t *storage, const alert_t *alert, int64_t *out_id) {
    (void)storage;
    fake_storage_push_alert(alert);
    if (out_id != NULL) {
        *out_id = (int64_t)fake_alert_count;
    }
    return 0;
}

/* Returns 1 when the call must fail, after clearing the flag. */
static int take_failure(void) {
    int fail = fake_fail;
    fake_fail = 0;
    return fail;
}

int storage_list_events(storage_t *storage, int64_t since_ms, size_t limit, event_t **out,
                        size_t *out_count) {
    (void)storage;
    fake_last_since_ms = since_ms;
    fake_last_limit = limit;
    if (take_failure()) {
        return -1;
    }
    size_t n = fake_event_count < limit ? fake_event_count : limit;
    *out = calloc(n + 1, sizeof(event_t));
    if (*out == NULL) {
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        (*out)[i] = fake_events[i];
    }
    *out_count = n;
    return 0;
}

int storage_list_alerts(storage_t *storage, int64_t since_ms, size_t limit, alert_t **out,
                        size_t *out_count) {
    (void)storage;
    fake_last_since_ms = since_ms;
    fake_last_limit = limit;
    if (take_failure()) {
        return -1;
    }
    size_t n = fake_alert_count < limit ? fake_alert_count : limit;
    *out = calloc(n + 1, sizeof(alert_t));
    if (*out == NULL) {
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        (*out)[i] = fake_alerts[i];
    }
    *out_count = n;
    return 0;
}

void fake_storage_push_rejected(const rejected_line_t *line) {
    fake_rejected[fake_rejected_count++] = *line;
}

int storage_add_rejected(storage_t *storage, const rejected_line_t *line, int64_t *out_id) {
    (void)storage;
    fake_storage_push_rejected(line);
    if (out_id != NULL) {
        *out_id = (int64_t)fake_rejected_count;
    }
    return 0;
}

int storage_list_rejected(storage_t *storage, int64_t since_ms, size_t limit, rejected_line_t **out,
                          size_t *out_count) {
    (void)storage;
    fake_last_since_ms = since_ms;
    fake_last_limit = limit;
    if (take_failure()) {
        return -1;
    }
    size_t n = fake_rejected_count < limit ? fake_rejected_count : limit;
    *out = calloc(n + 1, sizeof(rejected_line_t));
    if (*out == NULL) {
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        (*out)[i] = fake_rejected[i];
    }
    *out_count = n;
    return 0;
}

void storage_free_list(void *list) {
    free(list);
}
