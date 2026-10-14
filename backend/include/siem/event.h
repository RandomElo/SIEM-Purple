/*
 * CONTRACT: common event schema.
 * DRAFT, to be agreed on by all three in phase 0. Afterwards, change it only
 * with everyone's agreement, in a dedicated commit (see CONTRIBUTING.md).
 */
#ifndef SIEM_EVENT_H
#define SIEM_EVENT_H

#include <stdint.h>

#define EVENT_FIELD_MAX 128
#define EVENT_RAW_MAX 1024
#define EVENT_DETAILS_MAX 1024

typedef enum { SOURCE_AUTH, SOURCE_NETWORK, SOURCE_WEB, SOURCE_AGENT } event_source_t;

typedef enum {
    EVENT_AUTH_FAIL,
    EVENT_AUTH_SUCCESS,
    EVENT_PORT_SCAN,
    EVENT_NEW_PROCESS,
    EVENT_OUTBOUND_CONN,
    EVENT_HTTP_REQUEST
} event_type_t;

typedef enum { SEVERITY_INFO, SEVERITY_LOW, SEVERITY_MEDIUM, SEVERITY_HIGH } event_severity_t;

typedef struct {
    int64_t id;           /* assigned by storage, 0 until stored */
    int64_t timestamp_ms; /* Unix epoch in milliseconds, UTC */
    event_source_t source;
    event_type_t type;
    char actor[EVENT_FIELD_MAX];  /* IP, user or pid */
    char target[EVENT_FIELD_MAX]; /* host, port or file */
    event_severity_t severity;
    char raw[EVENT_RAW_MAX];              /* original raw line */
    char details_json[EVENT_DETAILS_MAX]; /* source-specific fields, JSON object */
} event_t;

#endif /* SIEM_EVENT_H */
