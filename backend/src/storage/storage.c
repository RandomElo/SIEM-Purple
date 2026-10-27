/* storage : persistance des events/alertes/lignes rejetees (SQLite).
 *
 * Convention de retour (comme le reste du backend) : 0 = succes, -1 = erreur.
 * Requetes preparees uniquement (bind), jamais de SQL concatene : ca ferme la
 * porte aux injections SQL.
 */
#include "siem/storage.h"

#include <sqlite3.h>
#include <stdlib.h>

struct storage {
    sqlite3 *db;
};

/* Les champs de l'event, une colonne chacun. `id` est attribue tout seul. */
static const char *SCHEMA = "CREATE TABLE IF NOT EXISTS events ("
                            "  id           INTEGER PRIMARY KEY AUTOINCREMENT,"
                            "  timestamp_ms INTEGER NOT NULL,"
                            "  source       INTEGER NOT NULL,"
                            "  type         INTEGER NOT NULL,"
                            "  actor        TEXT    NOT NULL,"
                            "  target       TEXT    NOT NULL,"
                            "  severity     INTEGER NOT NULL,"
                            "  raw          TEXT    NOT NULL,"
                            "  details_json TEXT    NOT NULL"
                            ");";

/* Copie une colonne texte SQLite vers un champ de taille fixe, en coupant
 * proprement et en garantissant le '\0' final. */
static void copy_text(char *dst, size_t dstsize, const unsigned char *src) {
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    for (; i + 1 < dstsize && src[i] != '\0'; i++)
        dst[i] = (char)src[i];
    dst[i] = '\0';
}

int storage_open(const char *dsn, storage_t **out) {
    if (out == NULL || dsn == NULL)
        return -1;
    *out = NULL;

    storage_t *s = calloc(1, sizeof(*s));
    if (s == NULL)
        return -1;

    if (sqlite3_open(dsn, &s->db) != SQLITE_OK) {
        sqlite3_close(s->db);
        free(s);
        return -1;
    }
    if (sqlite3_exec(s->db, SCHEMA, NULL, NULL, NULL) != SQLITE_OK) {
        sqlite3_close(s->db);
        free(s);
        return -1;
    }

    *out = s;
    return 0;
}

void storage_close(storage_t *storage) {
    if (storage == NULL)
        return;
    sqlite3_close(storage->db);
    free(storage);
}

int storage_add_event(storage_t *storage, const event_t *event, int64_t *out_id) {
    if (storage == NULL || event == NULL)
        return -1;

    static const char *SQL =
        "INSERT INTO events"
        " (timestamp_ms, source, type, actor, target, severity, raw, details_json)"
        " VALUES (?, ?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, SQL, -1, &stmt, NULL) != SQLITE_OK)
        return -1;

    sqlite3_bind_int64(stmt, 1, event->timestamp_ms);
    sqlite3_bind_int(stmt, 2, (int)event->source);
    sqlite3_bind_int(stmt, 3, (int)event->type);
    sqlite3_bind_text(stmt, 4, event->actor, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, event->target, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 6, (int)event->severity);
    sqlite3_bind_text(stmt, 7, event->raw, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 8, event->details_json, -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE)
        return -1;

    if (out_id != NULL)
        *out_id = sqlite3_last_insert_rowid(storage->db);
    return 0;
}

int storage_list_events(storage_t *storage, int64_t since_ms, size_t limit, event_t **out,
                        size_t *out_count) {
    if (storage == NULL || out == NULL || out_count == NULL)
        return -1;
    *out = NULL;
    *out_count = 0;

    static const char *SQL =
        "SELECT id, timestamp_ms, source, type, actor, target, severity, raw, details_json"
        " FROM events"
        " WHERE timestamp_ms > ?"
        " ORDER BY timestamp_ms ASC, id ASC"
        " LIMIT ?;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, SQL, -1, &stmt, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(stmt, 1, since_ms);
    sqlite3_bind_int64(stmt, 2, (int64_t)limit);

    size_t cap = 8;
    size_t n = 0;
    event_t *buf = calloc(cap, sizeof(event_t));
    if (buf == NULL) {
        sqlite3_finalize(stmt);
        return -1;
    }

    int rc;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (n == cap) { /* plein : on double la taille du tableau */
            size_t ncap = cap * 2;
            event_t *tmp = realloc(buf, ncap * sizeof(event_t));
            if (tmp == NULL) {
                free(buf);
                sqlite3_finalize(stmt);
                return -1;
            }
            buf = tmp;
            cap = ncap;
        }

        event_t *e = &buf[n];
        *e = (event_t){0};
        e->id = sqlite3_column_int64(stmt, 0);
        e->timestamp_ms = sqlite3_column_int64(stmt, 1);
        e->source = (event_source_t)sqlite3_column_int(stmt, 2);
        e->type = (event_type_t)sqlite3_column_int(stmt, 3);
        copy_text(e->actor, sizeof(e->actor), sqlite3_column_text(stmt, 4));
        copy_text(e->target, sizeof(e->target), sqlite3_column_text(stmt, 5));
        e->severity = (event_severity_t)sqlite3_column_int(stmt, 6);
        copy_text(e->raw, sizeof(e->raw), sqlite3_column_text(stmt, 7));
        copy_text(e->details_json, sizeof(e->details_json), sqlite3_column_text(stmt, 8));
        n++;
    }
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        free(buf);
        return -1;
    }

    *out = buf;
    *out_count = n;
    return 0;
}

void storage_free_list(void *list) {
    free(list);
}

/* --- Pas encore implemente (prochaine etape, meme logique que les events) --- */

int storage_add_alert(storage_t *storage, const alert_t *alert, int64_t *out_id) {
    (void)storage;
    (void)alert;
    if (out_id)
        *out_id = 0;
    return -1;
}

int storage_list_alerts(storage_t *storage, int64_t since_ms, size_t limit, alert_t **out,
                        size_t *out_count) {
    (void)storage;
    (void)since_ms;
    (void)limit;
    if (out)
        *out = NULL;
    if (out_count)
        *out_count = 0;
    return -1;
}

int storage_add_rejected(storage_t *storage, const rejected_line_t *line, int64_t *out_id) {
    (void)storage;
    (void)line;
    if (out_id)
        *out_id = 0;
    return -1;
}

int storage_list_rejected(storage_t *storage, int64_t since_ms, size_t limit, rejected_line_t **out,
                          size_t *out_count) {
    (void)storage;
    (void)since_ms;
    (void)limit;
    if (out)
        *out = NULL;
    if (out_count)
        *out_count = 0;
    return -1;
}
