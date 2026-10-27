# Journal de l'agent : Farah

## 2026-10-27 : storage — persistance SQLite des events

- Demande : implémenter le stockage du cœur (domaine B) pour débloquer Thomas
  (parser en attente), en TDD.
- Fait : module storage en SQLite — `storage_open`/`storage_close`,
  `storage_add_event`, `storage_list_events`, `storage_free_list`, avec leurs
  tests Unity (base jetable `:memory:`). RED d'abord (squelette à -1), puis
  GREEN (8/8 tests verts). Alertes et lignes rejetées pas encore faites.
- Fichiers : `backend/src/storage/storage.c`,
  `backend/src/storage/CMakeLists.txt`,
  `backend/src/storage/tests/test_storage.c`, `log_agent/farah.md`.
- Décisions : stockage en SQLite et non PostgreSQL — seul SQLite est installé
  dans le Docker (dev + runtime), rien de postgres (ni lib `libpq`, ni serveur,
  ni service dans `docker-compose`). `storage.h` inchangé : le `dsn` devient un
  chemin de fichier (ou `:memory:` en test). Requêtes préparées uniquement
  (anti-injection SQL), comme exigé par le `CLAUDE.md` du module.
- À faire / à signaler : implémenter `add_alert`/`list_alerts` et
  `add_rejected`/`list_rejected` (même logique que les events) ; faire valider
  le choix SQLite à trois (proposé à Eloi sur Discord) ; mettre à jour les
  textes qui disent encore PostgreSQL (README, `storage/CLAUDE.md`) — fichiers
  partagés, à corriger ensemble.
