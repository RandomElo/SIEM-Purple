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
- Décisions : stockage en SQLite et non SQLite — seul SQLite est installé
  dans le Docker (dev + runtime), rien de postgres (ni lib `libpq`, ni serveur,
  ni service dans `docker-compose`). `storage.h` inchangé : le `dsn` devient un
  chemin de fichier (ou `:memory:` en test). Requêtes préparées uniquement
  (anti-injection SQL), comme exigé par le `CLAUDE.md` du module.
- À faire / à signaler : implémenter `add_alert`/`list_alerts` et
  `add_rejected`/`list_rejected` (même logique que les events) ; faire valider
  le choix SQLite à trois (proposé à Eloi sur Discord) ; mettre à jour les
  textes qui disent encore SQLite (README, `storage/CLAUDE.md`) — fichiers
  partagés, à corriger ensemble.

## 2026-10-27 : storage — alertes et lignes rejetées

- Demande : compléter le storage avec les alertes et les lignes rejetées.
- Fait : `storage_add_alert`/`storage_list_alerts` et
  `storage_add_rejected`/`storage_list_rejected` en SQLite, avec tests Unity
  (aller-retour). TDD RED puis GREEN. 6/6 tests storage verts, 9/9 au total.
- Fichiers : `backend/src/storage/storage.c`,
  `backend/src/storage/tests/test_storage.c`.
- Décisions : les `event_ids` d'une alerte sont sérialisés en texte
  "11,22,33" dans une colonne TEXT (SQLite ne stocke pas de tableau), relus en
  les redécoupant aux virgules. Toujours en requêtes préparées.
- À faire / à signaler : storage complet (events + alertes + rejected). Restent
  la détection et le scoreur (domaine B). Choix SQLite toujours à valider à trois.

## 2026-10-27 : detection — regle brute force SSH

- Demande : demarrer le moteur de detection avec une premiere regle.
- Fait : moteur (`detection_create`/`detection_destroy`/
  `detection_process_event`) + regle brute force SSH en fenetre glissante
  (5 echecs d'auth d'une meme IP en 30 s -> alerte `ssh_bruteforce` HIGH).
  TDD RED -> GREEN, 4 tests (1 cas positif + 3 cas negatifs : sous le seuil,
  echecs trop etales, 2 IP comptees a part). 10/10 au total.
- Fichiers : `backend/src/detection/detection.c`,
  `backend/src/detection/tests/test_detection.c`,
  `backend/src/detection/CMakeLists.txt`.
- Decisions : un etat par IP (horodatages des echecs, purges hors fenetre),
  remis a zero apres une alerte pour ne pas re-alerter en boucle. Le temps vient
  de `event->timestamp_ms`, jamais de l'horloge. Reglages (seuil 5, fenetre
  30 s) en `#define`. Les `event_ids` de l'alerte sont les ids des echecs.
- A faire / a signaler : regles suivantes (port scan, signatures, correlation)
  puis le scoreur. A valider avec Eloi : que le pipeline stocke les events AVANT
  de les passer a la detection, pour que `event->id` soit rempli dans les alertes.

## 2026-10-27 : scorer — matrice de confusion

- Demande : finir la partie coeur avec le scoreur.
- Fait : `scorer_compute` lit la verite terrain (JSONL, via cJSON) et la
  confronte aux alertes -> vrais positifs / faux negatifs / faux positifs +
  temps de detection moyen. TDD RED -> GREEN, 4 tests (TP, FN, FP, hors
  fenetre). 11/11 au total.
- Fichiers : `backend/src/scorer/scorer.c`,
  `backend/src/scorer/tests/test_scorer.c`,
  `backend/src/scorer/CMakeLists.txt`.
- Decisions : appariement alerte<->action sur la technique (alert.rule ==
  technique) + fenetre [start_ms, end_ms + 5 s]. Pas d'appariement sur l'IP
  (alert_t ne la contient pas). Une alerte ne matche qu'une action (tableau
  used). mean_detection_ms = moyenne sur les vrais positifs.
- A faire / a signaler : PARTIE COEUR COMPLETE (storage + detection + scoreur).
  La regle d'appariement du scoreur etait "a trancher en phase 0" -> a valider
  a trois. Autres regles de detection (port scan, correlation) possibles ensuite.

## 2026-10-27 : docs — stockage SQLite acte (au lieu de PostgreSQL)

- Demande : l'equipe a valide SQLite sur Discord (Pepito : "modifie bien les
  docs"), remplacer les mentions PostgreSQL.
- Fait : PostgreSQL -> SQLite dans le README, docs/pile-technique.md et
  storage/CLAUDE.md ; commentaire de storage_open dans storage.h (contrat)
  passe a un chemin SQLite, dans un commit a part (regle des contrats).
- Fichiers : `README.md`, `docs/pile-technique.md`,
  `backend/src/storage/CLAUDE.md`, `backend/include/siem/storage.h`,
  `log_agent/farah.md`.
- Decisions : SQLite acte a trois. Pas touche aux tests d'app d'Eloi (DSN
  `postgresql://` encore presentes, son perimetre) ni aux journaux des autres.
- A faire / a signaler : Eloi doit mettre a jour les DSN de test dans
  `backend/src/app/tests/` (`postgresql://...` -> chemin SQLite).

## 2026-11-04 : detection — regle port scan

- Demande : ajouter une 2e regle de detection (feuille de route etape 5).
- Fait : regle `port_scan` (N cibles host:port DISTINCTES sondees par une IP
  dans une fenetre de 10 s -> alerte MEDIUM). Emission d'alerte factorisee
  (`raise_alert`) partagee avec le brute force. TDD RED -> GREEN, 3 tests en
  plus (scan detecte, meme port repete = pas un scan, scan trop etale). 12/12.
- Fichiers : `backend/src/detection/detection.c`,
  `backend/src/detection/tests/test_detection.c`.
- Decisions : la regle se declenche sur les events `EVENT_PORT_SCAN` de source
  `SOURCE_NETWORK`, comptage des cibles DISTINCTES (10 ports differents = scan,
  10 fois le meme port = non). Seuil 10 / fenetre 10 s en `#define`.
- A faire / a signaler : a valider avec Thomas/Eloi : que le collecteur reseau
  emet bien un `EVENT_PORT_SCAN` par port sonde (sinon adapter le type d'entree).

## 2026-11-04 : detection — correlation multi-sources (chaines d'attaque)

- Demande : relier les attaques entre elles (feuille de route etape 6).
- Fait : correlation port scan -> brute force. Quand une IP a declenche une
  alerte port_scan puis un ssh_bruteforce dans les 2 min, le moteur emet une 3e
  alerte `attack_chain` (HIGH, confiance 0.95) avec un `chain_id` unique reliant
  les deux phases ; ses event_ids couvrent le scan + le brute force. TDD
  RED -> GREEN, 3 tests (chaine detectee, brute force seul = pas de chaine,
  scan trop ancien = pas de chaine). 12/12.
- Fichiers : `backend/src/detection/detection.c`,
  `backend/src/detection/tests/test_detection.c`.
- Decisions : chaque IP memorise sa derniere alerte scan (horodatage + ids).
  `chain_id` part de 1 (0 = pas de chaine, comme le dit alert.h). Fenetre de
  correlation 2 min, en `#define`. Chaine consommee apres emission (pas de spam).
- A faire / a signaler : le scoreur pourra scorer `attack_chain` plus haut
  qu'un event isole (deja prevu dans le README).

## 2026-11-04 : storage — archivage (purge vers fichier)

- Demande : finir le storage avec l'archivage mentionne dans storage/CLAUDE.md.
- Fait : `storage_archive(storage, before_ms, dir_path, out_count)` exporte les
  events et alertes anterieurs a before_ms vers un fichier JSON Lines
  (`archive-<before>.jsonl`, via cJSON), puis les supprime de la base. TDD
  RED -> GREEN, 2 tests (export + purge, puis cas "rien a archiver"). 12/12.
- Fichiers : `backend/include/siem/storage.h` (CONTRAT, commit a part),
  `backend/src/storage/storage.c`, `backend/src/storage/tests/test_storage.c`,
  `backend/src/storage/CMakeLists.txt` (ajout cJSON), `backend/src/storage/CLAUDE.md`.
- Decisions : format JSON Lines au lieu de "ZIP" (pas de lib zip installee, et le
  but = empecher la base de grossir, atteint). Suppression via requetes
  preparees. Si l'export echoue, rien n'est supprime ; si rien n'est assez
  vieux, pas de fichier vide. CONTRAT storage.h modifie (ajout storage_archive).
- A faire / a signaler : CHANGEMENT DE CONTRAT (storage.h) a annoncer aux deux
  autres ; c'est `app` (Eloi) qui appellera `storage_archive` periodiquement.
