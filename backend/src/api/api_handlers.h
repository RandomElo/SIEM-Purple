/* REST handlers of contracts/api.md, independent of the HTTP server so they
 * can be tested without one. */
#ifndef SIEM_API_HANDLERS_H
#define SIEM_API_HANDLERS_H

#include "siem/scorer.h"
#include "siem/storage.h"

#define API_LIMIT_DEFAULT 100
#define API_LIMIT_MAX 1000

typedef struct {
    int status; /* HTTP status code */
    char *body; /* JSON, release with api_response_free() */
} api_response_t;

void api_response_free(api_response_t *response);

/* query is the raw query string ("since=<ms>&limit=<n>"), NULL or "" for the
 * defaults. Client and storage errors are reported in *out (status 4xx/5xx,
 * {"error": ...} body); the return value is negative only when *out could
 * not be filled. */
int api_handle_events(storage_t *storage, const char *query, api_response_t *out);
int api_handle_alerts(storage_t *storage, const char *query, api_response_t *out);
int api_handle_rejected(storage_t *storage, const char *query, api_response_t *out);

/* report is the latest scorer result, NULL while none has been computed. */
int api_handle_score(const scorer_report_t *report, api_response_t *out);

#endif /* SIEM_API_HANDLERS_H */
