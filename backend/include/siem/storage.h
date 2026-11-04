/*
 * CONTRACT: storage public interface.
 * Implemented by storage (B), called by app (C) and api (C).
 * DRAFT, to be agreed on by all three in phase 0.
 */
#ifndef SIEM_STORAGE_H
#define SIEM_STORAGE_H

#include <stddef.h>
#include <stdint.h>

#include "siem/alert.h"
#include "siem/event.h"
#include "siem/rejected.h"

typedef struct storage storage_t;

/* dsn is a SQLite database path; tests use a
 * disposable database. Kept as `const char *` so the backing store can change
 * without touching callers. */
int storage_open(const char *dsn, storage_t **out);
void storage_close(storage_t *storage);

/* Inserts and writes the generated id to *out_id (may be NULL). */
int storage_add_event(storage_t *storage, const event_t *event, int64_t *out_id);
int storage_add_alert(storage_t *storage, const alert_t *alert, int64_t *out_id);

/* Returns up to limit items newer than since_ms, oldest first. *out is
 * allocated by storage and must be released with storage_free_list(). */
int storage_list_events(storage_t *storage, int64_t since_ms, size_t limit, event_t **out,
                        size_t *out_count);
int storage_list_alerts(storage_t *storage, int64_t since_ms, size_t limit, alert_t **out,
                        size_t *out_count);

/* Raw lines no parser understood (siem/rejected.h), same rules as above. */
int storage_add_rejected(storage_t *storage, const rejected_line_t *line, int64_t *out_id);
int storage_list_rejected(storage_t *storage, int64_t since_ms, size_t limit, rejected_line_t **out,
                          size_t *out_count);
/* Exports events and alerts older than before_ms to a JSON Lines file created
 * under dir_path, then deletes them from the database so it does not grow
 * without bound. Writes the number of archived rows to *out_count (may be
 * NULL). Returns 0 on success, negative on error. */
int storage_archive(storage_t *storage, int64_t before_ms, const char *dir_path, size_t *out_count);
void storage_free_list(void *list);

#endif /* SIEM_STORAGE_H */
