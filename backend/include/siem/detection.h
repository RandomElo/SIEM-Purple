/*
 * CONTRACT: detection engine public interface.
 * Implemented by detection (B), called by app (C).
 * DRAFT, to be agreed on by all three in phase 0.
 */
#ifndef SIEM_DETECTION_H
#define SIEM_DETECTION_H

#include "siem/alert.h"
#include "siem/event.h"

typedef struct detection_engine detection_engine_t;

/* Called once per raised alert. */
typedef void (*detection_alert_cb)(const alert_t *alert, void *ctx);

detection_engine_t *detection_create(detection_alert_cb on_alert, void *ctx);
void detection_destroy(detection_engine_t *engine);

/* Charge les regles de signature depuis des fichiers JSON de `rules_dir`
 * (web_path.json, web_body.json, agent_process.json, agent_conn.json) :
 * ajouter une regle de ce type (un motif connu -> une alerte) devient une
 * ligne de fichier, pas du C a ecrire et recompiler. Charge aussi
 * suppress.json : une liste d'exceptions (acteur, regle optionnelle) pour
 * lesquelles aucune alerte n'est plus levee - vide par defaut. Un fichier
 * absent ou invalide laisse la table integree (ou la liste d'exceptions)
 * correspondante en place (jamais d'echec dur pour ca). Renvoie 0, ou -1 si
 * `engine`/`rules_dir` est NULL. */
int detection_load_rules(detection_engine_t *engine, const char *rules_dir);

/* Feeds one event to every rule. Time comes from event->timestamp_ms, never
 * from the system clock. Returns 0 on success, negative on error. */
int detection_process_event(detection_engine_t *engine, const event_t *event);

#endif /* SIEM_DETECTION_H */
