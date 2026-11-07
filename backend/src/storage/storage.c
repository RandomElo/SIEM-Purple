/* storage : persistance des events/alertes/lignes rejetees (SQLite).
 *
 * Convention de retour (comme le reste du backend) : 0 = succes, -1 = erreur.
 * Requetes preparees uniquement (bind), jamais de SQL concatene : ca ferme la
 * porte aux injections SQL.
 */
#include "siem/storage.h"

#include <cjson/cJSON.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
struct storage {
    sqlite3 *db;
};

/* Une table par type. `id` est attribue tout seul (AUTOINCREMENT). */
/* Les event_ids d'une alerte sont stockes en texte "11,22,33". */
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
                            ");"
                            "CREATE TABLE IF NOT EXISTS alerts ("
                            "  id           INTEGER PRIMARY KEY AUTOINCREMENT,"
                            "  rule         TEXT    NOT NULL,"
                            "  mitre        TEXT    NOT NULL DEFAULT '',"
                            "  actor        TEXT    NOT NULL DEFAULT '',"
                            "  timestamp_ms INTEGER NOT NULL,"
                            "  last_seen_ms INTEGER NOT NULL DEFAULT 0,"
                            "  repeat_count INTEGER NOT NULL DEFAULT 1,"
                            "  severity     INTEGER NOT NULL,"
                            "  confidence   REAL    NOT NULL,"
                            "  event_ids    TEXT    NOT NULL,"
                            "  chain_id     INTEGER NOT NULL"
                            ");"
                            "CREATE TABLE IF NOT EXISTS rejected ("
                            "  id           INTEGER PRIMARY KEY AUTOINCREMENT,"
                            "  timestamp_ms INTEGER NOT NULL,"
                            "  source       INTEGER NOT NULL,"
                            "  raw          TEXT    NOT NULL,"
                            "  reason       TEXT    NOT NULL"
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

/* Serialise les ids d'une alerte en "11,22,33" (ou "" si aucun). */
static void encode_ids(char *dst, size_t dstsize, const int64_t *ids, size_t count) {
    size_t pos = 0;
    dst[0] = '\0';
    for (size_t i = 0; i < count; i++) {
        int n = snprintf(dst + pos, dstsize - pos, "%s%lld", i == 0 ? "" : ",", (long long)ids[i]);
        if (n < 0 || (size_t)n >= dstsize - pos)
            break; /* plus de place : on s'arrete proprement */
        pos += (size_t)n;
    }
}

/* Relit "11,22,33" vers ids[], au plus max. Retourne le nombre lu. */
static size_t decode_ids(const char *src, int64_t *ids, size_t max) {
    size_t count = 0;
    if (src == NULL)
        return 0;
    while (*src != '\0' && count < max) {
        char *end = NULL;
        long long v = strtoll(src, &end, 10);
        if (end == src)
            break;
        ids[count++] = (int64_t)v;
        src = end;
        if (*src == ',')
            src++;
    }
    return count;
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
        if (n == cap) {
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

/* Une meme regle, pour le meme acteur, revue moins de ce delai apres sa
 * derniere occurrence : on la met a jour au lieu d'ouvrir une ligne de plus
 * (sinon un cas bruyant - une alerte qui se repete en continu - inonderait
 * la table de doublons identiques). Passe ce delai, c'est une nouvelle
 * occurrence a part entiere. */
#define STORAGE_ALERT_MERGE_WINDOW_MS 30000

/* Alerte existante (meme regle, meme acteur) a fusionner, ou NULL. */
static int64_t find_mergeable_alert(storage_t *storage, const char *rule, const char *actor,
                                    int64_t ts_ms, int64_t *out_last_seen_ms,
                                    int64_t *out_event_ids, size_t *out_event_count,
                                    int32_t *out_repeat_count) {
    static const char *SQL = "SELECT id, last_seen_ms, event_ids, repeat_count FROM alerts"
                             " WHERE rule = ? AND actor = ? AND last_seen_ms >= ?"
                             " ORDER BY last_seen_ms DESC LIMIT 1;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, SQL, -1, &stmt, NULL) != SQLITE_OK)
        return -1;

    sqlite3_bind_text(stmt, 1, rule, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, actor, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 3, ts_ms - STORAGE_ALERT_MERGE_WINDOW_MS);

    int64_t id = -1;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        id = sqlite3_column_int64(stmt, 0);
        *out_last_seen_ms = sqlite3_column_int64(stmt, 1);
        *out_event_count =
            decode_ids((const char *)sqlite3_column_text(stmt, 2), out_event_ids, ALERT_EVENTS_MAX);
        *out_repeat_count = sqlite3_column_int(stmt, 3);
    }
    sqlite3_finalize(stmt);
    return id;
}

static int update_merged_alert(storage_t *storage, int64_t id, int64_t last_seen_ms,
                               int32_t repeat_count, const int64_t *event_ids, size_t event_count) {
    char ids[ALERT_EVENTS_MAX * 21 + 1];
    encode_ids(ids, sizeof(ids), event_ids, event_count);

    static const char *SQL = "UPDATE alerts SET last_seen_ms = ?, repeat_count = ?, "
                             "event_ids = ? WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, SQL, -1, &stmt, NULL) != SQLITE_OK)
        return -1;

    sqlite3_bind_int64(stmt, 1, last_seen_ms);
    sqlite3_bind_int(stmt, 2, repeat_count);
    sqlite3_bind_text(stmt, 3, ids, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 4, id);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

static int insert_new_alert(storage_t *storage, const alert_t *alert, int64_t *out_id) {
    char ids[ALERT_EVENTS_MAX * 21 + 1];
    encode_ids(ids, sizeof(ids), alert->event_ids, alert->event_count);

    static const char *SQL =
        "INSERT INTO alerts (rule, mitre, actor, timestamp_ms, last_seen_ms, repeat_count, "
        "severity, confidence, event_ids, chain_id)"
        " VALUES (?, ?, ?, ?, ?, 1, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, SQL, -1, &stmt, NULL) != SQLITE_OK)
        return -1;

    sqlite3_bind_text(stmt, 1, alert->rule, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, alert->mitre, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, alert->actor, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 4, alert->timestamp_ms);
    sqlite3_bind_int64(stmt, 5, alert->timestamp_ms);
    sqlite3_bind_int(stmt, 6, (int)alert->severity);
    sqlite3_bind_double(stmt, 7, alert->confidence);
    sqlite3_bind_text(stmt, 8, ids, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 9, alert->chain_id);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE)
        return -1;

    if (out_id != NULL)
        *out_id = sqlite3_last_insert_rowid(storage->db);
    return 0;
}

int storage_add_alert(storage_t *storage, const alert_t *alert, int64_t *out_id) {
    if (storage == NULL || alert == NULL)
        return -1;

    int64_t existing_last_seen_ms = 0;
    int64_t existing_ids[ALERT_EVENTS_MAX];
    size_t existing_count = 0;
    int32_t existing_repeat = 0;

    int64_t existing_id = find_mergeable_alert(storage, alert->rule, alert->actor,
                                               alert->timestamp_ms, &existing_last_seen_ms,
                                               existing_ids, &existing_count, &existing_repeat);
    if (existing_id < 0)
        return insert_new_alert(storage, alert, out_id);

    for (size_t i = 0; i < alert->event_count && existing_count < ALERT_EVENTS_MAX; i++)
        existing_ids[existing_count++] = alert->event_ids[i];

    int64_t last_seen_ms =
        alert->timestamp_ms > existing_last_seen_ms ? alert->timestamp_ms : existing_last_seen_ms;
    if (update_merged_alert(storage, existing_id, last_seen_ms, existing_repeat + 1, existing_ids,
                            existing_count) != 0)
        return -1;

    if (out_id != NULL)
        *out_id = existing_id;
    return 0;
}

int storage_list_alerts(storage_t *storage, int64_t since_ms, size_t limit, alert_t **out,
                        size_t *out_count) {
    if (storage == NULL || out == NULL || out_count == NULL)
        return -1;
    *out = NULL;
    *out_count = 0;

    static const char *SQL = "SELECT id, rule, mitre, actor, timestamp_ms, last_seen_ms, "
                             "repeat_count, severity, confidence, event_ids, chain_id"
                             " FROM alerts"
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
    alert_t *buf = calloc(cap, sizeof(alert_t));
    if (buf == NULL) {
        sqlite3_finalize(stmt);
        return -1;
    }

    int rc;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (n == cap) {
            size_t ncap = cap * 2;
            alert_t *tmp = realloc(buf, ncap * sizeof(alert_t));
            if (tmp == NULL) {
                free(buf);
                sqlite3_finalize(stmt);
                return -1;
            }
            buf = tmp;
            cap = ncap;
        }

        alert_t *a = &buf[n];
        *a = (alert_t){0};
        a->id = sqlite3_column_int64(stmt, 0);
        copy_text(a->rule, sizeof(a->rule), sqlite3_column_text(stmt, 1));
        copy_text(a->mitre, sizeof(a->mitre), sqlite3_column_text(stmt, 2));
        copy_text(a->actor, sizeof(a->actor), sqlite3_column_text(stmt, 3));
        a->timestamp_ms = sqlite3_column_int64(stmt, 4);
        a->last_seen_ms = sqlite3_column_int64(stmt, 5);
        a->repeat_count = sqlite3_column_int(stmt, 6);
        a->severity = (event_severity_t)sqlite3_column_int(stmt, 7);
        a->confidence = sqlite3_column_double(stmt, 8);
        a->event_count =
            decode_ids((const char *)sqlite3_column_text(stmt, 9), a->event_ids, ALERT_EVENTS_MAX);
        a->chain_id = sqlite3_column_int64(stmt, 10);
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

int storage_add_rejected(storage_t *storage, const rejected_line_t *line, int64_t *out_id) {
    if (storage == NULL || line == NULL)
        return -1;

    static const char *SQL =
        "INSERT INTO rejected (timestamp_ms, source, raw, reason) VALUES (?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, SQL, -1, &stmt, NULL) != SQLITE_OK)
        return -1;

    sqlite3_bind_int64(stmt, 1, line->timestamp_ms);
    sqlite3_bind_int(stmt, 2, (int)line->source);
    sqlite3_bind_text(stmt, 3, line->raw, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, line->reason, -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE)
        return -1;

    if (out_id != NULL)
        *out_id = sqlite3_last_insert_rowid(storage->db);
    return 0;
}

int storage_list_rejected(storage_t *storage, int64_t since_ms, size_t limit, rejected_line_t **out,
                          size_t *out_count) {
    if (storage == NULL || out == NULL || out_count == NULL)
        return -1;
    *out = NULL;
    *out_count = 0;

    static const char *SQL = "SELECT id, timestamp_ms, source, raw, reason"
                             " FROM rejected"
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
    rejected_line_t *buf = calloc(cap, sizeof(rejected_line_t));
    if (buf == NULL) {
        sqlite3_finalize(stmt);
        return -1;
    }

    int rc;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (n == cap) {
            size_t ncap = cap * 2;
            rejected_line_t *tmp = realloc(buf, ncap * sizeof(rejected_line_t));
            if (tmp == NULL) {
                free(buf);
                sqlite3_finalize(stmt);
                return -1;
            }
            buf = tmp;
            cap = ncap;
        }

        rejected_line_t *r = &buf[n];
        *r = (rejected_line_t){0};
        r->id = sqlite3_column_int64(stmt, 0);
        r->timestamp_ms = sqlite3_column_int64(stmt, 1);
        r->source = (event_source_t)sqlite3_column_int(stmt, 2);
        copy_text(r->raw, sizeof(r->raw), sqlite3_column_text(stmt, 3));
        copy_text(r->reason, sizeof(r->reason), sqlite3_column_text(stmt, 4));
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

/* Texte d'une colonne, jamais NULL (les colonnes sont NOT NULL, ceinture +
 * bretelles). */
static const char *col_text(sqlite3_stmt *stmt, int i) {
    const unsigned char *t = sqlite3_column_text(stmt, i);
    return t != NULL ? (const char *)t : "";
}

/* Ecrit dans f, en JSON Lines, les events anterieurs a before_ms. */
static int export_events(storage_t *storage, int64_t before_ms, FILE *f, size_t *written) {
    static const char *SQL = "SELECT id, timestamp_ms, source, type, actor, target, severity, raw, "
                             "details_json FROM events WHERE timestamp_ms < ? "
                             "ORDER BY timestamp_ms ASC, id ASC;";
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, SQL, -1, &stmt, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(stmt, 1, before_ms);

    int ok = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        cJSON *o = cJSON_CreateObject();
        if (o == NULL) {
            ok = -1;
            break;
        }
        cJSON_AddStringToObject(o, "kind", "event");
        cJSON_AddNumberToObject(o, "id", (double)sqlite3_column_int64(stmt, 0));
        cJSON_AddNumberToObject(o, "timestamp_ms", (double)sqlite3_column_int64(stmt, 1));
        cJSON_AddNumberToObject(o, "source", sqlite3_column_int(stmt, 2));
        cJSON_AddNumberToObject(o, "type", sqlite3_column_int(stmt, 3));
        cJSON_AddStringToObject(o, "actor", col_text(stmt, 4));
        cJSON_AddStringToObject(o, "target", col_text(stmt, 5));
        cJSON_AddNumberToObject(o, "severity", sqlite3_column_int(stmt, 6));
        cJSON_AddStringToObject(o, "raw", col_text(stmt, 7));
        cJSON_AddStringToObject(o, "details", col_text(stmt, 8));

        char *line = cJSON_PrintUnformatted(o);
        cJSON_Delete(o);
        if (line == NULL) {
            ok = -1;
            break;
        }
        fprintf(f, "%s\n", line);
        cJSON_free(line);
        (*written)++;
    }
    sqlite3_finalize(stmt);
    return ok;
}

/* Ecrit dans f, en JSON Lines, les alertes anterieures a before_ms. */
static int export_alerts(storage_t *storage, int64_t before_ms, FILE *f, size_t *written) {
    static const char *SQL = "SELECT id, rule, mitre, actor, timestamp_ms, last_seen_ms, "
                             "repeat_count, severity, confidence, event_ids, chain_id FROM "
                             "alerts WHERE timestamp_ms < ? "
                             "ORDER BY timestamp_ms ASC, id ASC;";
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, SQL, -1, &stmt, NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(stmt, 1, before_ms);

    int ok = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        cJSON *o = cJSON_CreateObject();
        if (o == NULL) {
            ok = -1;
            break;
        }
        cJSON_AddStringToObject(o, "kind", "alert");
        cJSON_AddNumberToObject(o, "id", (double)sqlite3_column_int64(stmt, 0));
        cJSON_AddStringToObject(o, "rule", col_text(stmt, 1));
        cJSON_AddStringToObject(o, "mitre", col_text(stmt, 2));
        cJSON_AddStringToObject(o, "actor", col_text(stmt, 3));
        cJSON_AddNumberToObject(o, "timestamp_ms", (double)sqlite3_column_int64(stmt, 4));
        cJSON_AddNumberToObject(o, "last_seen_ms", (double)sqlite3_column_int64(stmt, 5));
        cJSON_AddNumberToObject(o, "repeat_count", sqlite3_column_int(stmt, 6));
        cJSON_AddNumberToObject(o, "severity", sqlite3_column_int(stmt, 7));
        cJSON_AddNumberToObject(o, "confidence", sqlite3_column_double(stmt, 8));
        cJSON_AddStringToObject(o, "event_ids", col_text(stmt, 9));
        cJSON_AddNumberToObject(o, "chain_id", (double)sqlite3_column_int64(stmt, 10));

        char *line = cJSON_PrintUnformatted(o);
        cJSON_Delete(o);
        if (line == NULL) {
            ok = -1;
            break;
        }
        fprintf(f, "%s\n", line);
        cJSON_free(line);
        (*written)++;
    }
    sqlite3_finalize(stmt);
    return ok;
}

/* Supprime d'une table les lignes anterieures a before_ms (requete preparee). */
static int purge_events(storage_t *storage, int64_t before_ms) {
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, "DELETE FROM events WHERE timestamp_ms < ?;", -1, &stmt,
                           NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(stmt, 1, before_ms);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

static int purge_alerts(storage_t *storage, int64_t before_ms) {
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(storage->db, "DELETE FROM alerts WHERE timestamp_ms < ?;", -1, &stmt,
                           NULL) != SQLITE_OK)
        return -1;
    sqlite3_bind_int64(stmt, 1, before_ms);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

int storage_archive(storage_t *storage, int64_t before_ms, const char *dir_path,
                    size_t *out_count) {
    if (out_count != NULL)
        *out_count = 0;
    if (storage == NULL || dir_path == NULL)
        return -1;

    char path[1024];
    int pn = snprintf(path, sizeof(path), "%s/archive-%lld.jsonl", dir_path, (long long)before_ms);
    if (pn < 0 || (size_t)pn >= sizeof(path))
        return -1;

    FILE *f = fopen(path, "w");
    if (f == NULL)
        return -1;

    size_t total = 0;
    int ok = export_events(storage, before_ms, f, &total);
    if (ok == 0)
        ok = export_alerts(storage, before_ms, f, &total);
    fclose(f);

    if (ok != 0) {
        remove(path); /* export incomplet : on ne supprime rien de la base */
        return -1;
    }

    /* la base ne grossit pas sans fin : on retire ce qui vient d'etre archive */
    if (purge_events(storage, before_ms) != 0 || purge_alerts(storage, before_ms) != 0)
        return -1;

    if (total == 0)
        remove(path); /* rien a archiver : pas de fichier vide */

    if (out_count != NULL)
        *out_count = total;
    return 0;
}
