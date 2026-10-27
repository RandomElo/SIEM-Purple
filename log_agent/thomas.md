## 2026-10-25 : Ajout du parser JSONL agent

- Demande : Ajouter le parsing de la télémétrie JSONL du poste afin de produire des événements `event_t`.
- Fait : Ajout des tests pour `new_process`, `outbound_conn`, les JSON invalides et les champs obligatoires manquants. Ajout du parser JSONL correspondant.
- Fichiers : `backend/src/parsers/parser_agent_json.c`, `backend/src/parsers/parser_agent_json.h`, `backend/src/parsers/tests/test_parser_agent_json.c`, `backend/src/parsers/CMakeLists.txt`.
- Décisions : Le parser produit un `event_t` et conserve les champs JSON dans `details_json`. La conversion vers PostgreSQL reste du ressort du module de stockage.
- À faire / à signaler : Vérifier avec les deux autres développeurs les choix de sévérité et le raccordement du collecteur.