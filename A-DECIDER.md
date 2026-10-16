# À décider en équipe

Tout ce qui doit être tranché à trois, de préférence pendant la phase 0, avant
de travailler chacun de son côté. La colonne « Proposition » reprend ce qui est
déjà en brouillon dans le dépôt : on peut la valider telle quelle ou la changer.
Remplissez la colonne « Décision », puis reportez le choix dans le fichier
concerné.

## 1. Équipe et organisation

| #   | Question                                                          | Proposition                                                                      | Décision |
| --- | ----------------------------------------------------------------- | -------------------------------------------------------------------------------- | -------- |
| 1.1 | Qui prend chaque domaine (A. Ingestion, B. Cœur, C. Exposition) ? | À inscrire dans le tableau du README                                             |          |
| 1.2 | Qui prend le labo, en plus de son domaine ?                       | Celui dont le domaine est le plus léger au début                                 |          |
| 1.3 | Quel domaine pour la personne qui utilise Claude web ?            | A (parsers) : fonctions pures, peu de fichiers par tâche                         |          |
| 1.4 | Qui crée le dépôt GitHub, public ou privé ?                       |                                                                                  |          |
| 1.5 | Licence                                                           | MIT (suggéré dans le README)                                                     |          |
| 1.6 | Où se suivent les tâches ?                                        | GitHub Projects : À faire / En cours / Fini                                      |          |
| 1.7 | Où prévient-on d'un changement de contrat ?                       | Un canal dédié (Discord, groupe…)                                                |          |
| 1.8 | Point de synchronisation régulier ?                               | Un court point par semaine                                                       |          |
| 1.9 | Première fonctionnalité de bout en bout                           | `ssh_bruteforce` : labo → auth.log → parser → règle → alerte → score → dashboard |          |

## 2. Workflow et qualité

| #   | Question                                                              | Proposition                                                         | Décision |
| --- | --------------------------------------------------------------------- | ------------------------------------------------------------------- | -------- |
| 2.1 | Ajouter une CI GitHub Actions (build, tests, lint à chaque push) ?    | Oui, sans bloquer les push : elle signale seulement                 |          |
| 2.2 | Langue des commits                                                    | Français, préfixés par le module (`parsers: ...`)                   |          |
| 2.3 | Nomenclature des fichiers et fonctions                                | Celle de `CLAUDE.md`                                                |          |
| 2.4 | Style C                                                               | `.clang-format` actuel (LLVM, indentation 4, 100 colonnes)          |          |
| 2.5 | Règles clang-tidy                                                     | `.clang-tidy` actuel (analyzer, bugprone, performance, portability) |          |
| 2.6 | Bibliothèques externes : paquets Debian ou code copié dans le dépôt ? | cJSON par apt, mongoose copié (un seul fichier)                     |          |
| 2.7 | Où ranger le code tiers copié, et qui en est responsable ?            | `backend/third_party/`, fichier partagé                             |          |

## 3. Schéma d'événement (`backend/include/siem/event.h`)

| #   | Question                                                                             | Proposition                                                                              | Décision |
| --- | ------------------------------------------------------------------------------------ | ---------------------------------------------------------------------------------------- | -------- |
| 3.1 | Format du timestamp. Le README dit « monotone », le brouillon utilise l'heure réelle | Epoch en millisecondes UTC (comparable à la vérité terrain)                              |          |
| 3.2 | Liste des sources                                                                    | `auth`, `network`, `web`, `agent`                                                        |          |
| 3.3 | Liste des types d'événements de départ                                               | `auth_fail`, `auth_success`, `port_scan`, `new_process`, `outbound_conn`, `http_request` |          |
| 3.4 | Qui fixe la sévérité d'un événement : le parser ou la détection ?                    |                                                                                          |          |
| 3.5 | Champs texte : taille fixe ou allocation dynamique ?                                 | Taille fixe (128 / 1024 octets), plus simple et sans fuite                               |          |
| 3.6 | `details` : chaîne JSON ou structure par source ?                                    | Chaîne JSON (`details_json`)                                                             |          |
| 3.7 | Que fait un parser d'une ligne illisible ?                                           | Il renvoie une erreur, la ligne est comptée et ignorée                                   |          |

## 4. Interfaces des modules (`backend/include/siem/*.h`)

| #    | Question                                                                  | Proposition                                    | Décision |
| ---- | ------------------------------------------------------------------------- | ---------------------------------------------- | -------- |
| 4.1  | Ingestion temps réel : un thread par source ou une boucle `epoll` ?       | Un thread par source, plus simple à écrire     |          |
| 4.2  | Qui protège les accès concurrents (stockage, détection) ?                 | `main.c` (domaine C), avec un mutex            |          |
| 4.3  | Comment choisir les collecteurs actifs et leurs chemins ?                 | Fichier de config ou variables d'environnement |          |
| 4.4  | Règles de détection : codées en C ou décrites dans un fichier de config ? | En C au début, fichier plus tard               |          |
| 4.5  | Seuils des règles (N événements en T secondes)                            | À fixer règle par règle, dans les tests        |          |
| 4.6  | Que veut dire `confidence` dans une alerte, comment la calculer ?         |                                                |          |
| 4.7  | Combien d'événements au maximum dans une alerte ?                         | 32 (`ALERT_EVENTS_MAX`)                        |          |
| 4.8  | Stockage : SQLite ou fichier append-only (le README cite les deux) ?      | SQLite                                         |          |
| 4.9  | Durée de conservation des événements                                      | Pas de purge au début                          |          |
| 4.10 | Le stockage renvoie des tableaux alloués : bon modèle de mémoire ?        | Oui, libérés par `storage_free_list()`         |          |

## 5. Scoreur et vérité terrain (`contracts/ground-truth.md`, `scorer.h`)

| #   | Question                                                          | Proposition                                                                                                 | Décision |
| --- | ----------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------- | -------- |
| 5.1 | Quand une alerte correspond-elle à une action ?                   | Même technique, même attaquant ou cible, et alerte entre le début et la fin de l'action plus une marge      |          |
| 5.2 | Valeur de cette marge                                             | 60 secondes                                                                                                 |          |
| 5.3 | Qu'est-ce qu'un faux positif ?                                    | Une alerte qui ne correspond à aucune action                                                                |          |
| 5.4 | Temps de détection : à partir du début ou de la fin de l'action ? | Du début                                                                                                    |          |
| 5.5 | Champs de la vérité terrain                                       | Ceux du brouillon (`id`, `technique`, `mitre`, `attacker`, `target`, `start_ms`, `end_ms`, `expected_type`) |          |
| 5.6 | Comment nomme-t-on une session de test (run) ?                    | `lab/runs/<AAAA-MM-JJ_HHMM>/`                                                                               |          |
| 5.7 | Le score se calcule sur quel run, et quand ?                      | Sur demande, `/api/score?run=<nom>`                                                                         |          |

## 6. API et dashboard (`contracts/api.md`)

| #   | Question                          | Proposition                                                   | Décision |
| --- | --------------------------------- | ------------------------------------------------------------- | -------- |
| 6.1 | Port de l'API                     | 8080                                                          |          |
| 6.2 | Pagination                        | `since` (ms) et `limit`                                       |          |
| 6.3 | Format des erreurs                | `{"error": "message"}` avec le code HTTP adapté               |          |
| 6.4 | Authentification                  | Aucune, l'API n'écoute que sur la machine locale              |          |
| 6.5 | CORS                              | Autoriser `http://localhost:5173` en développement            |          |
| 6.6 | Messages du WebSocket             | `{"kind": "alert", "data": {...}}`, d'autres `kind` plus tard |          |
| 6.7 | Pages du dashboard                | Timeline, alertes, score par technique, chaînes d'attaque     |          |
| 6.8 | Front : routing et gestion d'état | React Router, état local et hooks (pas de librairie d'état)   |          |

## 7. Labo (`contracts/lab.md`, `lab/`)

| #   | Question                                                 | Proposition                                                                        | Décision |
| --- | -------------------------------------------------------- | ---------------------------------------------------------------------------------- | -------- |
| 7.1 | Les trois cibles                                         | `cible-ssh` (sshd), `cible-web` (nginx), `cible-poste` (poste Linux)               |          |
| 7.2 | Applications vulnérables sur les cibles ?                | Mots de passe faibles sur ssh, une application web vulnérable (DVWA ou équivalent) |          |
| 7.3 | Format de la télémétrie de `cible-poste` (`agent.jsonl`) | Une ligne JSON par évènement, champs communs `type`/`timestamp_ms`/`host` ; `new_process` (pid, ppid, user, exe, cmdline) et `outbound_conn` (pid, proc, dest_ip, dest_port, proto). Détail : `lab/bank/poste_default/README.md`. À confirmer avec le domaine A avant de le figer dans `contracts/lab.md`. |          |
| 7.4 | Comment la produire (script maison, auditd, autre) ?     | Agent maison léger en Python (`bank/poste_default/agent.py`), sonde `/proc`                 |          |
| 7.5 | Outils de l'attaquant                                    | nmap, hydra, curl                                                                  |          |
| 7.6 | Langage des scénarios                                    | Bash, ou Python si la logique devient complexe                                     |          |
| 7.7 | Premières techniques à scénariser                        | `port_scan`, `ssh_bruteforce`, `web_scan`                                          |          |
| 7.8 | Format des logs nginx                                    | `combined`                                                                         |          |

## 8. Fixtures (`contracts/fixtures/`)

| #   | Question                                    | Proposition                                                                                    | Décision |
| --- | ------------------------------------------- | ---------------------------------------------------------------------------------------------- | -------- |
| 8.1 | Format des fixtures                         | Fichiers JSON Lines, lus avec cJSON dans les tests                                             |          |
| 8.2 | Qui écrit les premières ?                   | Chacun celles de ce qu'il produit (A les événements, B les alertes, le labo la vérité terrain) |          |
| 8.3 | Échantillons de logs réels pour les parsers | Récupérés depuis le labo, anonymisés                                                           |          |
