#include "app_run.h"

#include <stddef.h>

#include "api_server.h"
#include "app_pipeline.h"
#include "siem/collector.h"
#include "siem/storage.h"

#define POLL_MS 50
#define CORS_ORIGIN "http://localhost:5173"

/* "http://0.0.0.0:<port>": the API listens on every interface of the
 * container; docker-compose.yml publishes it on the host loopback only. */
static void build_listen_url(int port, char *out) {
    const char *prefix = "http://0.0.0.0:";
    size_t len = 0;
    for (; prefix[len] != '\0'; len++) {
        out[len] = prefix[len];
    }
    char digits[8];
    size_t count = 0;
    do {
        digits[count++] = (char)('0' + port % 10);
        port /= 10;
    } while (port > 0 && count < sizeof(digits));
    while (count > 0) {
        out[len++] = digits[--count];
    }
    out[len] = '\0';
}

static void broadcast_live(const char *message, void *ctx) {
    api_server_t *const *server = ctx;
    (void)api_server_broadcast(*server, message);
}

static int get_score(void *ctx, scorer_report_t *out, int *out_available) {
    return app_pipeline_get_score(ctx, out, out_available);
}

int app_run(const app_config_t *config, volatile sig_atomic_t *stop) {
    if (config == NULL || stop == NULL) {
        return -1;
    }
    storage_t *storage = NULL;
    if (storage_open(config->dsn, &storage) != 0) {
        return -1;
    }
    /* Set once the server exists; alerts raised before are not pushed. */
    api_server_t *server = NULL;
    app_pipeline_t pipeline;
    if (app_pipeline_init(&pipeline, storage, config->runs_dir, broadcast_live, &server) != 0) {
        storage_close(storage);
        return -1;
    }
    /* Fichier absent ou invalide : la table integree reste en place, jamais
     * un echec dur pour ca (detection_load_rules, backend/src/detection/CLAUDE.md). */
    (void)detection_load_rules(pipeline.engine, config->rules_dir);
    api_server_config_t server_config = {
        .storage = storage,
        .storage_lock = &pipeline.lock,
        .get_score = get_score,
        .score_ctx = &pipeline,
        .cors_origin = CORS_ORIGIN,
    };
    char listen_url[32];
    build_listen_url(config->api_port, listen_url);
    api_server_t *created = NULL;
    if (api_server_create(listen_url, &server_config, &created) != 0) {
        app_pipeline_free(&pipeline);
        storage_close(storage);
        return -1;
    }
    pthread_mutex_lock(&pipeline.lock);
    server = created;
    pthread_mutex_unlock(&pipeline.lock);
    if (collector_start_all(app_on_event, app_on_rejected, &pipeline) != 0) {
        api_server_destroy(created);
        app_pipeline_free(&pipeline);
        storage_close(storage);
        return -1;
    }
    while (!*stop) {
        api_server_poll(created, POLL_MS);
    }
    collector_stop_all();
    api_server_destroy(created);
    app_pipeline_free(&pipeline);
    storage_close(storage);
    return 0;
}
