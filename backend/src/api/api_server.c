#include "api_server.h"

#include <mongoose.h>
#include <stdlib.h>
#include <string.h>

#include "api_handlers.h"

#define QUERY_MAX 256
#define HEADERS_MAX 512

/* One pending WS /ws/live message. */
typedef struct live_message {
    struct live_message *next;
    size_t len;
    char text[]; /* NUL-terminated */
} live_message_t;

struct api_server {
    struct mg_mgr mgr;
    struct mg_connection *listener;
    api_server_config_t config;
    char json_headers[HEADERS_MAX];
    char preflight_headers[HEADERS_MAX];
    pthread_mutex_t queue_lock; /* guards queue_head and queue_tail */
    live_message_t *queue_head;
    live_message_t *queue_tail;
};

static void reply(struct mg_connection *c, const api_server_t *server, int status,
                  const char *body) {
    mg_http_reply(c, status, server->json_headers, "%s", body);
}

static void reply_response(struct mg_connection *c, const api_server_t *server,
                           api_response_t *response) {
    reply(c, server, response->status, response->body);
    api_response_free(response);
}

/* Copies the raw query string of the request, NUL-terminated. */
static int copy_query(const struct mg_http_message *hm, char *out) {
    if (hm->query.len >= QUERY_MAX) {
        return -1;
    }
    for (size_t i = 0; i < hm->query.len; i++) {
        out[i] = hm->query.buf[i];
    }
    out[hm->query.len] = '\0';
    return 0;
}

typedef int (*list_handler_fn)(storage_t *, const char *, api_response_t *);

static void serve_list(struct mg_connection *c, api_server_t *server,
                       const struct mg_http_message *hm, list_handler_fn handle) {
    char query[QUERY_MAX];
    if (copy_query(hm, query) != 0) {
        reply(c, server, 400, "{\"error\":\"query too long\"}");
        return;
    }
    api_response_t response;
    if (server->config.storage_lock != NULL) {
        pthread_mutex_lock(server->config.storage_lock);
    }
    int result = handle(server->config.storage, query, &response);
    if (server->config.storage_lock != NULL) {
        pthread_mutex_unlock(server->config.storage_lock);
    }
    if (result != 0) {
        reply(c, server, 500, "{\"error\":\"internal error\"}");
        return;
    }
    reply_response(c, server, &response);
}

static void serve_score(struct mg_connection *c, api_server_t *server) {
    scorer_report_t report;
    int available = 0;
    if (server->config.get_score != NULL &&
        server->config.get_score(server->config.score_ctx, &report, &available) != 0) {
        available = 0;
    }
    api_response_t response;
    if (api_handle_score(available ? &report : NULL, &response) != 0) {
        reply(c, server, 500, "{\"error\":\"internal error\"}");
        return;
    }
    reply_response(c, server, &response);
}

static void serve_http(struct mg_connection *c, api_server_t *server, struct mg_http_message *hm) {
    if (mg_strcmp(hm->method, mg_str("OPTIONS")) == 0) {
        mg_http_reply(c, 204, server->preflight_headers, "");
        return;
    }
    if (mg_match(hm->uri, mg_str("/ws/live"), NULL)) {
        mg_ws_upgrade(c, hm, NULL);
        return;
    }
    static const struct {
        const char *path;
        list_handler_fn handle; /* NULL for /api/score */
    } routes[] = {
        {"/api/events", api_handle_events},
        {"/api/alerts", api_handle_alerts},
        {"/api/rejected", api_handle_rejected},
        {"/api/score", NULL},
    };
    for (size_t i = 0; i < sizeof(routes) / sizeof(routes[0]); i++) {
        if (!mg_match(hm->uri, mg_str(routes[i].path), NULL)) {
            continue;
        }
        if (mg_strcmp(hm->method, mg_str("GET")) != 0) {
            reply(c, server, 405, "{\"error\":\"method not allowed\"}");
        } else if (routes[i].handle != NULL) {
            serve_list(c, server, hm, routes[i].handle);
        } else {
            serve_score(c, server);
        }
        return;
    }
    reply(c, server, 404, "{\"error\":\"not found\"}");
}

static void on_event(struct mg_connection *c, int ev, void *ev_data) {
    if (ev == MG_EV_HTTP_MSG) {
        serve_http(c, c->fn_data, ev_data);
    }
}

int api_server_create(const char *listen_url, const api_server_config_t *config,
                      api_server_t **out) {
    if (out == NULL) {
        return -1;
    }
    *out = NULL;
    if (listen_url == NULL || config == NULL) {
        return -1;
    }
    api_server_t *server = calloc(1, sizeof(*server));
    if (server == NULL) {
        return -1;
    }
    server->config = *config;
    const char *origin = config->cors_origin;
    if (origin != NULL) {
        mg_snprintf(server->json_headers, sizeof(server->json_headers),
                    "Content-Type: application/json\r\nAccess-Control-Allow-Origin: %s\r\n",
                    origin);
        mg_snprintf(server->preflight_headers, sizeof(server->preflight_headers),
                    "Access-Control-Allow-Origin: %s\r\n"
                    "Access-Control-Allow-Methods: GET, OPTIONS\r\n"
                    "Access-Control-Allow-Headers: Content-Type\r\n",
                    origin);
    } else {
        mg_snprintf(server->json_headers, sizeof(server->json_headers),
                    "Content-Type: application/json\r\n");
        mg_snprintf(server->preflight_headers, sizeof(server->preflight_headers),
                    "Access-Control-Allow-Methods: GET, OPTIONS\r\n");
    }
    if (pthread_mutex_init(&server->queue_lock, NULL) != 0) {
        free(server);
        return -1;
    }
    mg_log_set(MG_LL_NONE);
    mg_mgr_init(&server->mgr);
    server->listener = mg_http_listen(&server->mgr, listen_url, on_event, server);
    if (server->listener == NULL) {
        mg_mgr_free(&server->mgr);
        pthread_mutex_destroy(&server->queue_lock);
        free(server);
        return -1;
    }
    *out = server;
    return 0;
}

static live_message_t *take_queue(api_server_t *server) {
    pthread_mutex_lock(&server->queue_lock);
    live_message_t *head = server->queue_head;
    server->queue_head = NULL;
    server->queue_tail = NULL;
    pthread_mutex_unlock(&server->queue_lock);
    return head;
}

static void free_messages(live_message_t *message) {
    while (message != NULL) {
        live_message_t *next = message->next;
        free(message);
        message = next;
    }
}

void api_server_destroy(api_server_t *server) {
    if (server == NULL) {
        return;
    }
    mg_mgr_free(&server->mgr);
    free_messages(take_queue(server));
    pthread_mutex_destroy(&server->queue_lock);
    free(server);
}

int api_server_port(const api_server_t *server) {
    return server == NULL ? 0 : (int)mg_ntohs(server->listener->loc.port);
}

void api_server_poll(api_server_t *server, int timeout_ms) {
    if (server == NULL) {
        return;
    }
    live_message_t *messages = take_queue(server);
    for (const live_message_t *m = messages; m != NULL; m = m->next) {
        for (struct mg_connection *c = server->mgr.conns; c != NULL; c = c->next) {
            if (c->is_websocket) {
                mg_ws_send(c, m->text, m->len, WEBSOCKET_OP_TEXT);
            }
        }
    }
    free_messages(messages);
    mg_mgr_poll(&server->mgr, timeout_ms);
}

int api_server_broadcast(api_server_t *server, const char *message) {
    if (server == NULL || message == NULL) {
        return -1;
    }
    size_t len = strlen(message);
    live_message_t *item = malloc(sizeof(*item) + len + 1);
    if (item == NULL) {
        return -1;
    }
    item->next = NULL;
    item->len = len;
    for (size_t i = 0; i <= len; i++) {
        item->text[i] = message[i];
    }
    pthread_mutex_lock(&server->queue_lock);
    if (server->queue_tail == NULL) {
        server->queue_head = item;
    } else {
        server->queue_tail->next = item;
    }
    server->queue_tail = item;
    pthread_mutex_unlock(&server->queue_lock);
    return 0;
}
