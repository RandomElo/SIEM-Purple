# TODO du domaine C (Exposition)

Tenu par Eloi. Couvre `backend/src/api/`, `backend/src/app/` et `frontend/`.

## Fait

- [x] Sérialisation JSON (`api_json.c`) : événement, alerte, score, message
  live `{"kind": "alert", "data": ...}`, conformes à `contracts/api.md`.
- [x] Handlers REST indépendants du serveur (`api_handlers.c`) : `since` et
  `limit` (défaut 100, plafond 1000), erreurs `{"error": ...}` en 400/500/503.
- [x] Câblage de l'app (`app_pipeline.c`) : événement → stockage → détection,
  alerte → stockage → score → message live, sous mutex.
- [x] Configuration (`app_config.c`) : `SIEM_DB_DSN`, `SIEM_RUNS_DIR`,
  `SIEM_API_PORT`, et choix de la vérité terrain du run le plus récent.
- [x] Frontend : Vite + React + TS + Tailwind + Recharts + Vitest, pages
  timeline, alertes (live), score, chaînes ; mode données factices
  (`VITE_USE_MOCKS`). Profil `frontend` retiré du compose.
- [x] `make front-test` et `make front-lint`.
- [x] `detection_ms` (et le 503 de `/api/score`) définis dans `contracts/api.md`.
- [x] Projet passé en GPL v2 (compatibilité avec mongoose).
- [x] mongoose 7.23 téléchargé au build et vérifié par SHA-256
  (`backend/third_party/`), serveur `api_server.c`
  (REST, CORS, préflight, 404/405, WebSocket `/ws/live`).
- [x] Boucle principale `app_run.c` ; API publiée sur `127.0.0.1:8080` seulement.
- [x] Crashs ASan aléatoires corrigés : `make test` lance ctest sous
  `setarch -R` (service `dev` en `seccomp=unconfined`).
- [x] Lignes rejetées : contrat (`GET /api/rejected`, `siem/rejected.h`,
  callback `on_reject` des collecteurs, stockage), API, app et page `/rejected`.
- [x] Front : WebSocket partagé avec reconnexion et indicateur d'état,
  timeline rafraîchie toutes les 5 s, vérification visuelle (captures).

## Bloqué

- [ ] `main.c` : `app_config_from_env()`, gestionnaires de SIGINT/SIGTERM qui
  lèvent le drapeau d'arrêt, puis `app_run()`. Attend les modules A
  (collecteurs) et B (stockage, détection, scoreur), sans lesquels
  l'exécutable ne se lie pas.
