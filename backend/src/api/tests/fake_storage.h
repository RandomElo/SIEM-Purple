/* In-memory stand-in for siem/storage.h, used by the api tests. */
#ifndef SIEM_FAKE_STORAGE_H
#define SIEM_FAKE_STORAGE_H

#include "siem/storage.h"

#define FAKE_STORAGE_MAX 16

/* Arguments of the last storage_list_* call. */
extern int64_t fake_last_since_ms;
extern size_t fake_last_limit;

void fake_storage_reset(void);
/* Makes the next storage_list_* call fail. */
void fake_storage_fail_next(void);
void fake_storage_push_event(const event_t *event);
void fake_storage_push_alert(const alert_t *alert);
void fake_storage_push_rejected(const rejected_line_t *line);

#endif /* SIEM_FAKE_STORAGE_H */
