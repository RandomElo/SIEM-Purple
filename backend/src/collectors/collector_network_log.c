#include "collector_network_log.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "collector_tail.h"
#include "parser_tcpdump_data.h"
#include "parser_tcpdump_syn.h"

#define COLLECTOR_POLL_MS 100

struct collector_network_log_handle {
    collector_event_cb on_event;
    collector_reject_cb on_reject;
    void *ctx;
    char path[512];
    volatile int running;
    pthread_t thread;
};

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

int collector_process_network_log_line(const char *line, collector_event_cb on_event,
                                       collector_reject_cb on_reject, void *ctx) {
    event_t event;
    rejected_line_t rejected;
    char reason[REJECTED_REASON_MAX];

    if (line == NULL) {
        return -1;
    }

    if (parser_parse_tcpdump_syn_line(line, &event, reason, sizeof(reason)) == 0) {
        if (on_event != NULL) {
            on_event(&event, ctx);
        }
        return 0;
    }

    if (parser_parse_tcpdump_data_line(line, &event, reason, sizeof(reason)) == 0) {
        if (on_event != NULL) {
            on_event(&event, ctx);
        }
        return 0;
    }

    if (on_reject != NULL) {
        rejected = (rejected_line_t){0};
        rejected.timestamp_ms = current_timestamp_ms();
        rejected.source = SOURCE_NETWORK;
        copy_text(rejected.raw, sizeof(rejected.raw), line);
        copy_text(rejected.reason, sizeof(rejected.reason), reason);
        on_reject(&rejected, ctx);
    }

    return -1;
}

static void *network_log_thread(void *argument) {
    collector_network_log_handle_t *handle = argument;
    FILE *input;
    char line[EVENT_RAW_MAX];

    input = collector_tail_open(handle->path, &handle->running, COLLECTOR_POLL_MS);
    if (input == NULL) {
        return NULL;
    }

    while (handle->running != 0) {
        if (fgets(line, sizeof(line), input) != NULL) {
            size_t length = strlen(line);

            if (length > 0 && line[length - 1] == '\n') {
                line[length - 1] = '\0';
            }

            (void)collector_process_network_log_line(line, handle->on_event, handle->on_reject,
                                                     handle->ctx);
        } else {
            clearerr(input);
            (void)collector_tail_recover(&input, handle->path);
            usleep(COLLECTOR_POLL_MS * 1000);
        }
    }

    fclose(input);
    return NULL;
}

collector_network_log_handle_t *collector_network_log_start(const char *path,
                                                            collector_event_cb on_event,
                                                            collector_reject_cb on_reject,
                                                            void *ctx) {
    if (path == NULL || on_event == NULL || on_reject == NULL) {
        return NULL;
    }

    collector_network_log_handle_t *handle = calloc(1, sizeof(*handle));
    if (handle == NULL) {
        return NULL;
    }

    handle->on_event = on_event;
    handle->on_reject = on_reject;
    handle->ctx = ctx;
    handle->running = 1;
    if (snprintf(handle->path, sizeof(handle->path), "%s", path) >= (int)sizeof(handle->path)) {
        free(handle);
        return NULL;
    }

    if (pthread_create(&handle->thread, NULL, network_log_thread, handle) != 0) {
        free(handle);
        return NULL;
    }

    return handle;
}

void collector_network_log_stop(collector_network_log_handle_t *handle) {
    if (handle == NULL) {
        return;
    }

    handle->running = 0;
    (void)pthread_join(handle->thread, NULL);
    free(handle);
}
