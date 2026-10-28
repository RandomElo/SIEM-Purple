## 2026-10-25 : Ajout du parser JSONL agent

- Demande : Ajouter le parsing de la télémétrie JSONL du poste afin de produire des événements `event_t`.
- Fait : Ajout des tests pour `new_process`, `outbound_conn`, les JSON invalides et les champs obligatoires manquants. Ajout du parser JSONL correspondant.
- Fichiers : `backend/src/parsers/parser_agent_json.c`, `backend/src/parsers/parser_agent_json.h`, `backend/src/parsers/tests/test_parser_agent_json.c`, `backend/src/parsers/CMakeLists.txt`.
- Décisions : Le parser produit un `event_t` et conserve les champs JSON dans `details_json`. La conversion vers SQLite reste du ressort du module de stockage.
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

## 2026-10-27 : Préparation de l’intégration SQLite et vérification du flux

- Demande : Relier les événements JSONL parsés au stockage SQLite et vérifier le fonctionnement réel avec Docker et le laboratoire.
- Fait : Vérification du flux `agent.jsonl` → collecteur → parser → `event_t` → pipeline → `storage_add_event()` → SQLite. Vérification de la configuration du service `siem` avec `SIEM_DB_DSN=/var/lib/siem/siem.db`, `SIEM_RUNS_DIR=/var/lib/siem/runs` et `SIEM_API_PORT=8080`. Le build backend et le démarrage du SIEM fonctionnent après l’intégration du scoreur.
- Fichiers : `docker-compose.yml`, `backend/src/app/main.c`, `backend/src/app/CMakeLists.txt`, `backend/src/scorer/CMakeLists.txt`.
- Décisions : La base utilisée est SQLite. Le parser et le collecteur ne dialoguent pas directement avec SQLite ; le pipeline applicatif appelle `storage_add_event()`. Les fichiers Docker Compose et le démarrage de l’application restent des surfaces partagées ou relevant du domaine C.
- À faire / à signaler : Le scénario `host_recon` échoue avec le code 127 car `lab/bank/poste_default/postex/host_recon.sh` utilise Bash alors que `lab/bank/poste_default/Dockerfile` n’installe pas le paquet `bash`. Ajouter Bash à l’image du poste, reconstruire `cible-poste`, relancer le scénario, puis vérifier `agent.jsonl`, `/api/events` et la base SQLite.

## 2026-10-28 : Validation du flux JSONL vers SQLite

- Demande : Vérifier que les attaques du laboratoire sont détectées, parsées et enregistrées dans la base SQLite.
- Fait : Correction de l’image Docker du poste avec l’installation de Bash et conversion des scripts du laboratoire au format Linux. Exécution réussie du scénario `host_recon`. Les événements `new_process` sont écrits dans `agent.jsonl`, lus par le SIEM, parsés en `event_t`, enregistrés dans SQLite puis retournés par `GET /api/events`.
- Fichiers : `lab/bank/poste_default/Dockerfile`, scripts `lab/bank/poste_default/postex/`, configuration Docker et fichiers du pipeline déjà intégrés.
- Décisions : La base utilisée est SQLite, stockée dans `/var/lib/siem/siem.db` via le volume Docker `siem-data`. La présence d’identifiants `id` dans la réponse de l’API confirme l’insertion des événements par `storage_add_event()`.
- Vérifications : Le scénario `host_recon` s’exécute correctement. L’API retourne des événements avec `source: "agent"`, `type: "new_process"`, `raw` et `details`. Le fichier `agent.jsonl` est visible depuis le conteneur du poste et depuis le conteneur SIEM.
- À faire / à signaler : Tester également les événements `outbound_conn` avec le scénario `reverse_shell`. Le dashboard est accessible sur `http://localhost:5173` lorsqu’il est démarré avec `docker compose up -d frontend` ou `make up`.

## 2026-10-28 : Validation du stockage des événements agent

- Demande : Confirmer que les événements produits par une attaque sont parsés puis enregistrés dans SQLite.
- Fait : Le scénario `host_recon` s’exécute correctement. Les événements `new_process` sont écrits dans `agent.jsonl`, lus par le collecteur, parsés en `event_t`, enregistrés dans SQLite et retournés par `GET /api/events`.
- Vérification : La réponse de l’API contient des identifiants générés par SQLite (`id`), `source: "agent"`, `type: "new_process"`, l’acteur `cible-poste`, la cible correspondant à `exe`, la ligne originale dans `raw` et les champs détaillés dans `details`.
- Résultat : Le flux `attaque → agent.jsonl → parser → pipeline → SQLite → API` est fonctionnel.
- À faire / à signaler : `GET /api/alerts` retourne encore `[]` et `GET /api/score` répond `score not computed yet`. Cela signifie qu’aucune règle de détection n’a encore produit d’alerte pour les événements testés ; ce point est indépendant du parser et du stockage.