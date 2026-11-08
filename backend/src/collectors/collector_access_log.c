#include "collector_access_log.h"

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "collector_tail.h"
#include "parser_access_log.h"

#define COLLECTOR_ACCESS_PATH "/var/log/lab/web/access.log"
#define COLLECTOR_POLL_MS 100

typedef struct {
    collector_event_cb on_event;
    collector_reject_cb on_reject;
    void *ctx;
} collector_context_t;

static volatile int collector_running;
static pthread_t collector_thread;
static collector_context_t collector_context;

static int64_t current_timestamp_ms(void) {
    struct timespec now;

    if (clock_gettime(CLOCK_REALTIME, &now) != 0) {
        return 0;
    }

    return (int64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static void copy_text(char *destination, size_t destination_size, const char *source) {
    if (destination_size == 0) {
        return;
    }

    if (source == NULL) {
        destination[0] = '\0';
        return;
    }

    (void)snprintf(destination, destination_size, "%s", source);
}

int collector_process_access_line(const char *line, collector_event_cb on_event,
                                  collector_reject_cb on_reject, void *ctx) {
    event_t event;
    rejected_line_t rejected;
    char reason[REJECTED_REASON_MAX];

    if (line == NULL) {
        return -1;
    }

    if (parser_parse_access_log(line, &event, reason, sizeof(reason)) == 0) {
        if (on_event != NULL) {
            on_event(&event, ctx);
        }
        return 0;
    }

    if (on_reject != NULL) {
        rejected = (rejected_line_t){0};
        rejected.timestamp_ms = current_timestamp_ms();
        rejected.source = SOURCE_WEB;
        copy_text(rejected.raw, sizeof(rejected.raw), line);
        copy_text(rejected.reason, sizeof(rejected.reason), reason);
        on_reject(&rejected, ctx);
    }

    return -1;
}

static void *access_collector_thread(void *argument) {
    collector_context_t *context = argument;
    FILE *input;
    char line[EVENT_RAW_MAX];

    input = collector_tail_open(COLLECTOR_ACCESS_PATH, &collector_running, COLLECTOR_POLL_MS);
    if (input == NULL) {
        return NULL;
    }

    while (collector_running != 0) {
        if (fgets(line, sizeof(line), input) != NULL) {
            size_t length = strlen(line);

            if (length > 0 && line[length - 1] == '\n') {
                line[length - 1] = '\0';
            }

            (void)collector_process_access_line(line, context->on_event, context->on_reject,
                                                context->ctx);
        } else {
            clearerr(input);
            (void)collector_tail_recover(&input, COLLECTOR_ACCESS_PATH);
            usleep(COLLECTOR_POLL_MS * 1000);
        }
    }

    fclose(input);
    return NULL;
}

int collector_access_start(collector_event_cb on_event, collector_reject_cb on_reject, void *ctx) {
    if (on_event == NULL || on_reject == NULL || collector_running != 0) {
        return -1;
    }

    collector_context.on_event = on_event;
    collector_context.on_reject = on_reject;
    collector_context.ctx = ctx;
    collector_running = 1;

    if (pthread_create(&collector_thread, NULL, access_collector_thread, &collector_context) != 0) {
        collector_running = 0;
        return -1;
    }

    return 0;
}

void collector_access_stop(void) {
    if (collector_running == 0) {
        return;
    }

    collector_running = 0;
    (void)pthread_join(collector_thread, NULL);
}
