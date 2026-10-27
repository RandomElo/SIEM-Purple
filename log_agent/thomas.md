## 2026-10-25 : Ajout du parser JSONL agent

- Demande : Ajouter le parsing de la télémétrie JSONL du poste afin de produire des événements `event_t`.
- Fait : Ajout des tests pour `new_process`, `outbound_conn`, les JSON invalides et les champs obligatoires manquants. Ajout du parser JSONL correspondant.
- Fichiers : `backend/src/parsers/parser_agent_json.c`, `backend/src/parsers/parser_agent_json.h`, `backend/src/parsers/tests/test_parser_agent_json.c`, `backend/src/parsers/CMakeLists.txt`.
- Décisions : Le parser produit un `event_t` et conserve les champs JSON dans `details_json`. La conversion vers PostgreSQL reste du ressort du module de stockage.
- À faire / à signaler : Vérifier avec les deux autres développeurs les choix de sévérité et le raccordement du collecteur.

## 2026-10-27 : Liaison du collecteur JSONL au pipeline

- Demande : Relier les données JSONL parsées au pipeline afin de permettre leur enregistrement dans la base SQLite.
- Fait : Ajout du collecteur `agent.jsonl`, parsing de chaque ligne avec `parser_parse_agent_json()`, transmission des événements valides au callback `collector_event_cb` et transmission des lignes invalides au callback `collector_reject_cb`. Ajout des tests du collecteur et déclaration de la cible dans CMake.
- Fichiers : `backend/src/collectors/collector_agent_json.c`, `backend/src/collectors/collector_agent_json.h`, `backend/src/collectors/tests/test_collector_agent_json.c`, `backend/src/collectors/CMakeLists.txt`.
- Décisions : Le collecteur ne dialogue pas directement avec SQLite. Il transmet les `event_t` au pipeline, qui appelle ensuite `storage_add_event()`. Les lignes invalides sont transmises comme `rejected_line_t`.
- À faire / à signaler : Le raccordement du programme principal à `app_run()`, ainsi que l’intégration finale de `siem_collectors` et `siem_storage` dans l’exécutable, restent à effectuer par le domaine C.

Tests exécutés :
make test : succès
make lint : code de retour 0