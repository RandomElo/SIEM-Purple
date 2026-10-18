/* HTTP + WebSocket server of contracts/api.md, on mongoose. Single-threaded:
 * api_server_poll() runs every request; only api_server_broadcast() may be
 * called from another thread. */
#ifndef SIEM_API_SERVER_H
#define SIEM_API_SERVER_H

#include <pthread.h>

#include "siem/scorer.h"
#include "siem/storage.h"

/* Copies the latest score; *out_available is 0 while none was computed. */
typedef int (*api_score_fn)(void *ctx, scorer_report_t *out, int *out_available);

typedef struct {
    storage_t *storage;
    pthread_mutex_t *storage_lock; /* held around storage reads, may be NULL */
    api_score_fn get_score;        /* NULL: score always unavailable */
    void *score_ctx;
    const char *cors_origin; /* Access-Control-Allow-Origin, NULL for none */
} api_server_config_t;

typedef struct api_server api_server_t;

/* listen_url like "http://0.0.0.0:8080" (port 0 picks a free one). The
 * config strings must outlive the server. Returns 0 on success, negative on
 * error (*out is then NULL). */
int api_server_create(const char *listen_url, const api_server_config_t *config,
                      api_server_t **out);
void api_server_destroy(api_server_t *server);

/* Port actually listened on. */
int api_server_port(const api_server_t *server);

/* Serves pending requests and flushes queued live messages, waiting up to
 * timeout_ms for network activity. */
void api_server_poll(api_server_t *server, int timeout_ms);

/* Queues one WS /ws/live text message for every connected client. Thread-safe.
 * Returns 0 on success, negative on error. */
int api_server_broadcast(api_server_t *server, const char *message);

#endif /* SIEM_API_SERVER_H */
