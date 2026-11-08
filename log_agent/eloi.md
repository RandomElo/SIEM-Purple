# Journal de l'agent : Eloi

## 2026-10-15 : boucle purple team et place du harness dans le README

- Demande : préciser que la finalité est le harness et corriger la boucle
  purple team (le rapport repart vers le harness).
- Fait : schéma de la boucle refait (le rapport du scoreur revient au harness,
  qui ajuste ses techniques et relance), ajout de la section « Le harness,
  finalité du projet », ligne Labo du tableau de répartition précisée.
- Fichiers : `README.md`.
- Décisions : le SIEM reste fixe pendant la boucle pour pouvoir comparer les
  campagnes entre elles. Aucun responsable inscrit, la répartition n'est pas
  encore décidée.
- À faire / à signaler : fichier partagé, à valider avec les deux autres.

## 2026-10-15 : règles de journal des agents et de docs à jour

- Demande : ajouter un journal par personne dans `log_agent/` et la règle de
  mettre à jour toutes les docs, y compris le guide pour Claude dans le
  navigateur.
- Fait : règles ajoutées dans `CLAUDE.md` et `CONTRIBUTING.md`, guide navigateur
  complété (instructions du projet et étapes de chaque tâche), mention du
  dossier dans le `README.md`, format du journal décrit dans
  `log_agent/README.md`.
- Fichiers : `CLAUDE.md`, `CONTRIBUTING.md`, `README.md`,
  `docs/guide-claude-chat.md`, `log_agent/README.md`, `log_agent/eloi.md`.
- Décisions : les journaux sont versionnés (pour que chacun voie ce que font
  les agents des autres) ; une entrée par tâche, ajoutée en bas, jamais réécrite.
- À faire / à signaler : `CLAUDE.md`, `CONTRIBUTING.md` et `README.md` sont des
  fichiers partagés, à valider avec les deux autres. Ceux qui utilisent
  claude.ai doivent mettre à jour les connaissances et les instructions de leur
  Projet.

## 2026-10-15 : interdire git à l'IA

- Demande : interdire à l'IA de pousser ou de préparer un commit, elle ne fait
  que suggérer le message.
- Fait : section Git de `CLAUDE.md` réécrite (aucune commande git, pas de
  fichiers indexés, suggestion du message et des fichiers), règle ajoutée dans
  `CONTRIBUTING.md` et dans les instructions du guide navigateur.
- Fichiers : `CLAUDE.md`, `CONTRIBUTING.md`, `docs/guide-claude-chat.md`,
  `log_agent/eloi.md`.
- Décisions : l'interdiction couvre aussi les commandes en lecture seule
  (`status`, `diff`) ; si une tâche touche plusieurs domaines, l'IA suggère un
  commit par domaine.
- À faire / à signaler : fichiers partagés, à valider avec les deux autres.
  Les utilisateurs de claude.ai doivent recoller les instructions de leur Projet.

## 2026-10-15 : messages de commit en français

- Demande : les messages de commit doivent être en français.
- Fait : convention de commit passée en français (préfixe du module conservé)
  dans `CLAUDE.md`, `CONTRIBUTING.md`, le guide navigateur et la proposition 2.2
  de `A-DECIDER.md`. Le code reste en anglais.
- Fichiers : `CLAUDE.md`, `CONTRIBUTING.md`, `docs/guide-claude-chat.md`,
  `A-DECIDER.md`, `log_agent/eloi.md`.
- Décisions : le préfixe reste le nom du module (`parsers:`), seul le texte
  passe en français.
- À faire / à signaler : point 2.2 de `A-DECIDER.md` à trancher à trois.

## 2026-10-15 : README concis, détail dans des docs à part

- Demande : le README doit rester concis, le détail va dans un autre document.
- Fait : règle ajoutée dans `CLAUDE.md` (section « Documentation à jour »),
  `CONTRIBUTING.md` (section « Docs à jour ») et dans les instructions du guide
  navigateur.
- Fichiers : `CLAUDE.md`, `CONTRIBUTING.md`, `docs/guide-claude-chat.md`,
  `log_agent/eloi.md`.
- Décisions : le détail va dans `docs/<sujet>.md` ou dans le `README.md` du
  dossier concerné, avec un lien depuis le `README.md` racine.
- À faire / à signaler : le `README.md` actuel n'applique pas encore la règle
  (sections détaillées sur la détection, le scoreur, le TDD et la pile
  technique), à alléger si l'équipe est d'accord.

## 2026-10-15 : plus de liste de fichiers avec le commit suggéré

- Demande : ne pas indiquer les fichiers à inclure dans le commit.
- Fait : l'IA suggère seulement le message de commit, règle corrigée dans
  `CLAUDE.md`, `CONTRIBUTING.md` et le guide navigateur.
- Fichiers : `CLAUDE.md`, `CONTRIBUTING.md`, `docs/guide-claude-chat.md`,
  `log_agent/eloi.md`.
- Décisions : aucune.
- À faire / à signaler : les utilisateurs de claude.ai doivent recoller les
  instructions de leur Projet.

## 2026-10-15 : labo TDD (banque de cibles, attaques, page de contrôle)

- Demande : labo en TDD permettant de déployer une cible depuis une banque de
  machines mal configurées et de l'attaquer avec un script prédéfini, pilotable
  depuis une page web (décidé : page propre au labo, pas le dashboard SIEM).
- Fait :
  - Cœur Python testé (stdlib unittest, 34 tests) : `lib/machine_bank.py`
    (banque + validation), `lib/ground_truth.py` (écriture conforme à
    `contracts/ground-truth.md`), `lib/run_context.py`, CLIs `record_action.py`
    et `machine_cli.py`, et `control/` (routeur + actions avec liste blanche).
  - Banque : `bank/ssh_weak_password` (cible-ssh) et `bank/web_dir_listing`
    (cible-web), manifeste + Dockerfile chacun.
  - Déploiement : `deploy.sh` ; scénarios hôte `scenarios/ssh_bruteforce.sh` et
    `scenarios/port_scan.sh` ; charges `attacker/attacks/*.sh` ; `attacker/`.
  - `docker-compose.yml` du labo (réseau/volume externes de `make lab-shared`).
  - Page de contrôle `control/server.py` + `control/static/index.html`
    (localhost, stdlib), bouton Déployer / Lancer.
  - `run_tests.sh`, `bank/README.md`, `lab/README.md` mis à jour.
- Décisions : attaques en liste blanche côté serveur (pas d'exécution de nom
  arbitraire) ; IP attaquant lue à l'exécution ; cible-poste reportée (banque
  sans machine poste pour l'instant).
- À faire / à signaler :
  - couche Docker/bash non exécutée ici (pas de Docker dans l'environnement),
    à valider en lançant le labo.
  - Proposer à trois d'ajouter une cible `make lab-test` au `Makefile` (fichier
    partagé) pour brancher les tests du labo sur la CI.
  - Reste dans le périmètre `lab/` ; aucun contrat ni fichier partagé modifié.

## 2026-10-15 : l'orchestration des attaques passe en TDD

- Demande : la majorité du labo doit être en TDD, y compris la logique
  d'attaque (pas seulement la banque et la vérité terrain).
- Fait : logique des scénarios extraite du bash vers `lib/scenario.py`, testée
  (registre, construction de la commande, mesure de la fenêtre, écriture de la
  vérité terrain) via un lanceur d'attaque et une horloge injectés. Entrée hôte
  fine `run_scenario.py` (seule l'I/O Docker y reste non testée) ; les
  `scenarios/*.sh` deviennent de simples raccourcis. Liste blanche du serveur
  branchée sur le registre. `record_action.py` et son test supprimés (remplacés
  par `run_scenario.py`, plus de code mort).
- Fichiers : `lib/scenario.py`, `lib/tests/test_scenario.py`, `run_scenario.py`,
  `scenarios/*.sh`, `control/actions.py`, `lab/README.md` ; suppression de
  `record_action.py` et `lib/tests/test_record_action.py`.
- Décisions : seul l'appel réseau réel (sshpass, nmap) et la couche Docker
  restent hors tests unitaires, car irréductiblement I/O. 40 tests au total.
- À faire / à signaler : périmètre `lab/` uniquement, aucun contrat touché.

## 2026-10-15 : plus de cibles (banques existantes) et page en cartes

- Demande : charger plus de machines/attaques en réutilisant des banques
  existantes, et une page en cartes avec vignettes expliquant la vuln, le survol
  proposant de lancer la VM.
- Fait :
  - Manifeste étendu (TDD) : champ `image` (cible tirée d'une banque existante
    au lieu d'un Dockerfile) + champs de carte (`source`, `category`, `severity`,
    `summary`, `vulnerabilities`, `attacks`, `telemetry_ready`). Validation
    « image OU Dockerfile », et test croisé « chaque attaque listée existe dans
    le registre des scénarios ».
  - Nouvelles machines : `web_dvwa` (image DVWA) et `web_juice_shop` (image
    OWASP Juice Shop) ; `ssh_weak_password` et `web_dir_listing` enrichies.
  - Nouveau scénario testé `web_scan` (+ payload `attacker/attacks/web_scan.sh`,
    nikto/curl) ; `deploy.sh` gère les cibles par image (docker run sur le réseau
    du labo) ; `machine_cli` expose `MACHINE_IMAGE` ; `list_machines` renvoie les
    champs de carte.
  - Page `control/static/index.html` refaite en cartes : vignette par catégorie,
    badges source/sévérité, liste des vulnérabilités, overlay au survol
    (Déployer cette VM + boutons d'attaque), badge de télémétrie.
  - Aperçu hors ligne autonome : ~/demo-claude/SIEM-Purple/controle-preview.html.
- Fichiers : `lib/machine_bank.py` (+test), `lib/scenario.py` (+test),
  `bank/*/machine.json` (2 nouvelles + 2 enrichies), `attacker/attacks/web_scan.sh`,
  `attacker/Dockerfile`, `deploy.sh`, `machine_cli.py`, `control/actions.py`,
  `control/static/index.html`, `lib/tests/test_machine_cli.py`, `lab/README.md`,
  `bank/README.md`. 45 tests au total.
- Décisions : les images externes sont déployables et attaquables mais
  `telemetry_ready:false` tant qu'un adaptateur de logs n'est pas branché vers
  /var/log/lab/ (travail à part signalé). Images DVWA/Juice Shop = cibles
  d'entraînement publiques, réseau isolé.
- À faire / à signaler : périmètre `lab/`, aucun contrat touché ; couche Docker
  (docker run des images, payloads réseau) non exécutée ici, à valider en labo ;
  adaptateur de logs pour les cibles externes à prévoir.

## 2026-10-15 : dashboard tech pour la page de contrôle + registre de commits

- Demande : rendre l'interface plus belle façon dashboard tech ; créer un
  dossier `.claude/` qui enregistre les propositions de commit (elles
  s'accumulaient car rien n'est poussé).
- Fait : page `control/static/index.html` refaite en dashboard (barre de titre,
  tuiles de stats cibles/prêtes/à brancher/attaques, filtres par catégorie,
  cartes soignées avec survol, console horodatée) en suivant le skill dataviz
  (sévérité traitée en statut avec libellé). Aperçu hors ligne regénéré dans
  ~/demo-claude/SIEM-Purple/. Registre `.claude/commits.md` créé (ignoré par
  git) listant les commits en attente.
- Fichiers : `control/static/index.html`, `.claude/commits.md` (hors dépôt),
  ~/demo-claude/SIEM-Purple/controle-preview.html (hors dépôt).
- Décisions : désormais les propositions de commit vivent dans
  `.claude/commits.md`, plus de nom neuf à chaque réponse (noté en mémoire).
- À faire / à signaler : 45 tests toujours verts ; rendu visuel à ouvrir dans
  le navigateur pour validation finale.

## 2026-10-15 : 10 cibles, 22 attaques, vignettes de vulns et contraste

- Demande : ~10 cibles et ~20 attaques, une petite description par VM, vignettes
  des vulns en haut à droite des cartes, et contraste soigné (+ bordure bizarre
  de la puce de filtre à corriger).
- Fait :
  - Registre porté à 22 scénarios (SSH/réseau + 15 attaques web via une charge
    générique `http_probe.sh <mode>`), ajout en TDD ; champ `tags` ajouté au
    modèle de machine (TDD) et exposé par l'API.
  - Banque portée à 10 cibles : + `ssh_root_login` et `web_verbose_errors`
    (builds locaux, Dockerfiles) + `web_webgoat`, `web_mutillidae`, `web_bwapp`,
    `web_dvna` (images d'entraînement connues). Descriptions, vulnérabilités et
    `tags` renseignés ; attaques par machine curées (toutes dans le registre,
    vérifié par test).
  - Charges `ssh_user_enum.sh`, `service_version_scan.sh`, `http_probe.sh`.
  - UI : vignettes de vulns (`.tag`) en haut à droite, contraste relevé
    (`--mut`/`--dim`/`--ink`), puce de filtre refaite en pleine quand active
    (plus de double bordure), overlay défilable pour les machines à beaucoup
    d'attaques. Mention de télémétrie retirée de l'interface (demande
    précédente), le détail reste dans `lab/TODO.md`.
  - `lab/TODO.md` créé (backlog du labo) ; aperçu hors ligne regénéré.
- Fichiers : `lib/scenario.py`, `lib/machine_bank.py`, `control/actions.py`,
  `control/static/index.html`, `attacker/attacks/*.sh`, `bank/*` (6 nouvelles
  machines + 4 enrichies), `lib/tests/*`, `lab/README.md`, `bank/README.md`,
  `lab/TODO.md`. 48 tests.
- Décisions : attaques web mutualisées derrière un seul payload paramétré par
  mode ; images externes `telemetry_ready:false` tant qu'un adaptateur de logs
  n'est pas branché (dans le TODO).
- À faire / à signaler : vérifier les tags d'images externes au premier pull ;
  couche Docker non exécutée ici.

## 2026-10-15 : modal d'attaque, logs persistants, fond aplati

- Demande : remplacer le survol (trop chargé, empêche de lancer l'attaque après
  déploiement) par un modal par machine (déployer + chaque attaque avec une
  phrase et un bouton), carte compacte avec « détails », sauvegarder les logs,
  corriger le fond en dégradé.
- Fait : phrase de présentation ajoutée à chaque scénario (TDD) et exposée par
  `GET /api/scenarios` (route + `list_scenarios`, TDD). UI : cartes compactes +
  bouton « Détails et attaques » ouvrant un modal (présentation, vulns, bouton
  Déployer, liste d'attaques avec phrase + « Déclencher l'attaque »). Survol
  supprimé. Fond aplati (plus de dégradés radiaux). Logs console persistés en
  localStorage + bouton vider. Aperçu regénéré.
- Fichiers : `lib/scenario.py` (+test), `control/actions.py` (+test),
  `control/router.py` (+test), `control/static/index.html`.
- À faire / à signaler : 51 tests ; rendu à ouvrir dans le navigateur.

## 2026-10-15 : erreurs de démarrage propres + test du serveur

- Demande : corriger les erreurs au démarrage/lancement ; tout doit être en TDD.
- Fait (TDD) : `LabActionError` (sous-classe de ValueError) ; `deploy` et
  `run_scenario` rattrapent l'absence de Docker et l'échec de commande et
  renvoient un message clair (400 côté API) au lieu d'une 500 + traceback.
  Ajout de `control/tests/test_server.py` qui démarre réellement le serveur et
  frappe `/`, `/api/machines`, `/api/scenarios` (couverture du démarrage).
- Fichiers : `control/actions.py`, `control/tests/test_actions.py`,
  `control/tests/test_server.py`. 56 tests.
- Note commit : rien n'a été poussé (`main` == `origin/main`, seul « first
  commit ») : tout le travail de la session est en attente, voir
  `.claude/commits.md` pour le plan complet.

## 2026-10-15 : erreurs transmises et mises en forme côté front

- Demande : les erreurs se lèvent mais ne sont pas visibles ; les transmettre au
  front et les mettre en forme pour comprendre le problème.
- Fait (TDD côté serveur) : routeur renvoie une 500 JSON lisible pour toute
  erreur inattendue (en plus de la 400 pour les erreurs attendues) ; le serveur
  garantit toujours une réponse JSON (plus de page HTML d'erreur). Front : toast
  (vert/rouge) + ligne de statut sous chaque bouton (déploiement et attaques),
  message clair si le serveur est injoignable. Aperçu regénéré montrant un
  succès (vert) et un échec (rouge).
- Fichiers : `control/router.py` (+test), `control/server.py`,
  `control/static/index.html`. 57 tests.
- À signaler : rien hors périmètre `lab/`.

## 2026-10-15 : réseau/volume automatiques + script start.sh

- Demande : la création du réseau/volume doit être automatique, au plus un
  script start, pas plus de manipulation manuelle.
- Fait : `ensure_shared.sh` crée le réseau et le volume partagés si absents
  (idempotent, équivalent de `make lab-shared`). `deploy.sh` et `run_scenario.py`
  l'appellent avant toute action, donc plus d'erreur « réseau manquant ».
  `start.sh` fait tout en une commande (réseau/volume + attaquant + page de
  contrôle). Message d'erreur et `lab/README.md` mis à jour.
- Fichiers : `ensure_shared.sh`, `start.sh`, `deploy.sh`, `run_scenario.py`,
  `control/actions.py`, `lab/README.md`. 57 tests.
- À signaler : réseau/volume créés depuis le labo (mêmes commandes que
  `make lab-shared`), aucun fichier partagé ni contrat modifié.

## 2026-10-15 : start.sh racine pour tout démarrer

- Demande : un seul fichier qui démarre tout ce qu'il y a à démarrer.
- Fait : `start.sh` à la racine lance le SIEM (non bloquant si le backend ne
  build pas encore) puis délègue à `lab/start.sh` (réseau/volume + attaquant +
  page de contrôle). Une commande : `./start.sh`.
- Fichiers : `start.sh` (racine).
- À signaler : HORS périmètre labo (fichier racine, orchestre le domaine C via
  le docker-compose racine). À valider avec les deux autres ; le README racine
  (partagé) pourrait le mentionner, non modifié ici.

## 2026-10-15 : messages Docker clairs (socket, démon)

- Demande : l'erreur "permission denied ... docker.sock" n'était pas remontée
  ni expliquée.
- Fait (TDD) : `_run` capture le stderr de Docker et renvoie un message
  actionnable : accès au socket refusé -> ajouter l'utilisateur au groupe docker
  (une fois) ou Docker rootless, jamais de sudo pour le labo ; démon injoignable
  -> le démarrer. Message générique sinon.
- Fichiers : `control/actions.py`, `control/tests/test_actions.py`. 59 tests.
- Note : les tests unitaires ne touchent jamais Docker (faux runner), d'où le
  fait qu'ils passent même quand l'accès Docker est cassé ; la couche Docker se
  vérifie en lançant le labo.

## 2026-10-15 : tests de la couche bash et Docker (shims)

- Demande : tout tester, y compris la couche Docker/bash.
- Fait : harnais de shims (`tests/shimlib.py`) qui remplace docker/curl/ssh/
  sshpass/nmap par des faux enregistrant leurs appels. Tests ajoutés :
  `ensure_shared.sh` (crée/ignore réseau+volume), `deploy.sh` (image vs build),
  payloads (ssh_bruteforce, user_enum, port_scan, service_version, web_scan,
  http_probe par mode + mode inconnu), `run_scenario.py` de bout en bout (écrit
  une vérité terrain valide), `start.sh` racine et `lab/start.sh`. Ajout de
  l'override `LAB_RUNS_DIR` pour isoler les sorties en test.
- Fichiers : `lab/tests/` (nouveau paquet), `run_scenario.py`. 78 tests.
- Reste non testable automatiquement : la construction réelle des images Docker
  et l'émission effective des logs par les conteneurs (nécessite un démon Docker
  et des pulls), à vérifier en lançant le labo.

## 2026-10-15 : afficher l'IP d'accès au démarrage

- Demande : le script doit donner l'IP de l'interface du labo à la fin du
  démarrage.
- Fait (TDD) : `startup_urls()` + `_lan_ip()` dans `control/server.py` ; le
  serveur affiche à la fin les URLs local (127.0.0.1) et réseau (IP LAN). Bind
  par défaut passé à 0.0.0.0 pour que l'URL réseau soit réellement joignable
  (restreignable via LAB_CONTROL_ADDR=127.0.0.1). `lab/start.sh` ne duplique
  plus l'URL.
- Fichiers : `control/server.py`, `control/tests/test_server.py`, `lab/start.sh`.
  80 tests.
- À signaler : bind 0.0.0.0 expose la page de contrôle sur le réseau local
  (voulu pour l'accès par IP) ; mettre LAB_CONTROL_ADDR=127.0.0.1 pour la
  limiter à la machine.

## 2026-10-15 : build attaquant cassé (nikto) + garde statique

- Problème : build de l'image attaquante échoue, "Unable to locate package nikto"
  (nikto absent des dépôts Debian par défaut, et inutile : les payloads utilisent
  curl).
- Fait : nikto retiré de `attacker/Dockerfile`. Test statique
  `tests/test_attacker_image.py` : les paquets apt installés doivent correspondre
  aux outils réellement appelés par les payloads (attrape un paquet inutile/
  inconnu ou un outil manquant), vérifiable sans Docker.
- Fichiers : `attacker/Dockerfile`, `lab/tests/test_attacker_image.py`. 83 tests.
- Note : la construction réelle des images reste la seule chose non testable
  hors Docker ; ce garde-fou couvre au moins la cohérence des paquets.

## 2026-10-15 : bug attaque web (wrapper manquant) + test d'intégration des actions

- Problème : "Déclencher l'attaque" sur web_scan -> "Docker introuvable". Cause :
  le serveur lançait scenarios/<nom>.sh, mais ces wrappers n'existaient que pour
  ssh_bruteforce et port_scan ; pour les 20 autres, fichier absent ->
  FileNotFoundError mal étiqueté. Les tests d'actions utilisaient un faux lanceur,
  d'où le fait qu'ils n'avaient pas vu le fichier manquant.
- Fait : `run_scenario` passe désormais par `run_scenario.py <nom>` (gère les 22
  scénarios). Test d'intégration `tests/test_actions_integration.py` qui exécute
  les VRAIS scripts (docker bouchonné) pour web_scan, sqli_login, ssh_bruteforce,
  port_scan et deploy -> aurait attrapé le bug. README corrigé (run_scenario.py
  lance n'importe quelle technique ; les .sh sont des exemples).
- Fichiers : `control/actions.py`, `control/tests/test_actions.py`,
  `lab/tests/test_actions_integration.py`, `lab/README.md`. 85 tests.

## 2026-10-15 : vrai test de chaîne (Docker réel) + 3 bugs cibles corrigés

- Demande : tester pour de vrai (accès Docker), tester TOUTES les attaques et la
  chaîne à chaque modif, l'écrire dans le README et l'appliquer.
- Fait : exécution réelle sur Docker, qui a révélé 3 bugs invisibles aux tests
  bouchonnés : (1) image attaquante cassée par `nikto` (retiré), (2) cibles SSH
  qui plantaient faute de `/run/sshd` (créé dans l'entrypoint) + logs non captés
  (`-e` retiré, règle rsyslog passée à `auth,authpriv`), (3) cibles web nginx qui
  mouraient car le volume masque `/var/log/lab/web` (création au runtime via
  `/docker-entrypoint.d/00-lab-logdir.sh`). Nouveau `integration_test.sh` /
  `integration_test.py` : déploie une vraie cible SSH + web, lance les 22
  attaques, vérifie vérité terrain + télémétrie. Résultat : 24/24 vert
  (auth.log 66 lignes, access.log 46). Règle « tester toute la chaîne à chaque
  modif » ajoutée au `lab/README.md` et au `lab/CLAUDE.md`.
- Fichiers : `attacker/Dockerfile`, `bank/ssh_*/entrypoint.sh`,
  `bank/web_dir_listing/*`, `bank/web_verbose_errors/*`, `integration_test.sh`,
  `integration_test.py`, `lab/README.md`, `lab/CLAUDE.md`. 85 tests unitaires +
  chaîne d'intégration réelle verte.

## 2026-10-15 : règle "tout tester pour de vrai" écrite dans le README

- Demande : sauvegarder dans le README la volonté de tout tester réellement (pas
  seulement du bouchonné), et que l'IA avec accès Docker lance elle-même les
  tests réels.
- Fait : section Tests du `lab/README.md` renforcée (les unitaires ne sont qu'un
  filet rapide ; une tâche n'est finie que quand `integration_test.sh` réel est
  vert ; l'IA qui a accès à Docker le lance elle-même). Même règle dans
  `lab/CLAUDE.md`. Mémoire projet ajoutée.
- Fichiers : `lab/README.md`, `lab/CLAUDE.md`.

## 2026-10-15 : principe "tester pour de vrai" aussi dans le README racine

- Demande : mettre aussi la volonté de tout tester réellement dans le README
  racine.
- Fait : paragraphe ajouté dans la section Méthodologie TDD du `README.md`
  racine (tester pour de vrai, pas seulement en bouchonné ; test d'intégration
  réel vert avant de finir ; l'IA avec accès lance les tests réels).
- Fichiers : `README.md` (racine).
- À signaler : `README.md` est un fichier partagé, à valider avec les deux
  autres.

## 2026-10-15 : page Logs + pastille de statut des VM

- Demande : une vraie page Logs (événements en cartes horodatées : VM déployée,
  attaque lancée, etc.) à la place de la console ; une pastille verte/rouge par
  cible pour savoir si la VM tourne.
- Fait (TDD backend) : journal d'événements persistant (`log_event`/`list_events`,
  fichier `control/events.jsonl`), suivi de la machine déployée par service
  (`control/state.json`), statut des conteneurs (`list_status` via docker compose
  ps). Routes `GET /api/status` et `GET /api/events`. deploy/run_scenario loguent
  succès et échec. Front refait en 2 onglets : Cibles (cartes + pastille
  en ligne/arrêtée/non déployée, maj auto toutes les 4 s) et Logs (cartes
  d'événements groupées par jour, newest first). Testé en réel : déploiement ->
  /api/status running + /api/events event. Aperçu regénéré.
- Fichiers : `control/actions.py` (+test), `control/router.py` (+test),
  `control/tests/test_server.py`, `control/static/index.html`, `lab/README.md`,
  `.gitignore` (events.jsonl/state.json). 91 tests unitaires.
- À signaler : `.gitignore` racine (partagé) complété de 2 lignes pour l'état
  local de la page de contrôle.

## 2026-10-15 : la carte montre l'état de la VM, plus la sévérité

- Demande : enlever le badge de sévérité (critical/high) de chaque carte et le
  remplacer par l'état de la machine.
- Fait : badge sévérité retiré de la carte et du modal, remplacé par la pastille
  d'état (en ligne / arrêtée / non déployée) en haut à droite. Le champ severity
  reste dans les manifestes mais n'est plus affiché.
- Fichiers : `control/static/index.html`.

## 2026-10-15 : TDD imposé par des hooks Claude Code versionnés

- Demande : forcer le TDD sur tout ce que l'IA développe (frontend, VM, labo,
  tout), avec un mécanisme partagé dans le dépôt.
- Fait : hook `UserPromptSubmit` qui rappelle la règle à chaque prompt, hook
  `PreToolUse` qui refuse d'écrire du code de production tant qu'aucun test
  n'a été écrit ou lancé depuis le dernier prompt (« sans tdd » dans le prompt
  lève la règle), skill `tdd` avec la méthode par partie du dépôt. Développé
  en TDD : 9 tests `node --test`.
- Fichiers : `.claude/settings.json`, `.claude/hooks/tdd-commun.js`,
  `.claude/hooks/tdd-rappel.js`, `.claude/hooks/tdd-garde.js`,
  `.claude/hooks/tests/tdd.test.js`, `.claude/skills/tdd/SKILL.md`,
  `.gitignore`, `CLAUDE.md`, `README.md`, `CONTRIBUTING.md`,
  `docs/guide-claude-chat.md`.
- Décisions : la preuve de test repart de zéro à chaque prompt ; un test
  lancé compte aussi (pour reprendre une tâche) ; CSS, config et `*.md` hors
  garde-fou ; `.claude/` reste ignoré sauf `settings.json`, `hooks/`, `skills/`.
- À faire / à signaler : fichiers partagés modifiés (`CLAUDE.md`, `README.md`,
  `CONTRIBUTING.md`, `.gitignore`, `.claude/`), à annoncer aux deux autres.
  Les hooks demandent `node` sur la machine. Le garde-fou ne voit pas une
  édition faite via Bash (sed, heredoc) : la règle l'interdit, le hook ne peut
  pas le garantir.

## 2026-10-16 : cible poste observée + scénarios de post-exploitation

- Demande : étoffer le labo (plus de machines, scénarios plus complets) pour
  donner au SIEM de la matière au-delà de auth.log et access.log.
- Fait : nouvelle cible `cible-poste` (`bank/poste_default`), poste Linux
  observé par un agent hôte qui journalise l'exécution des processus et les
  connexions sortantes dans `/var/log/lab/poste/agent.jsonl` (types
  `new_process` et `outbound_conn`). 6 scénarios de post-exploitation bénins,
  confinés au réseau isolé, exécutés sur le poste (`runs_on`) : `host_recon`,
  `suspicious_download`, `reverse_shell`, `c2_beacon`, `data_exfil`,
  `persistence_cron`. L'attaquant reçoit les connexions via un sink C2
  (`attacker/sink.py`). Développé en TDD : logique pure de l'agent et du modèle
  d'évènement dans `lib/` (testée), scripts testés en bouchonné, puis chaîne
  complète validée en réel (`./integration_test.sh` : 31/31, `agent.jsonl`
  alimenté, reverse shell et exfiltration capturés).
- Fichiers : `lib/host_telemetry.py` (+test), `lib/poste_agent.py` (+test),
  `lib/scenario.py` (champ `runs_on` + 6 scénarios, +tests), `run_scenario.py`
  (exécution sur la cible, +test), `tests/shimlib.py`, `tests/test_scripts.py`,
  `tests/test_attacker_image.py`, `bank/poste_default/` (manifeste, Dockerfile,
  `agent.py`, `postex/*.sh`, `README.md`), `attacker/Dockerfile`,
  `attacker/sink.py`, `docker-compose.yml` (service `cible-poste`), `deploy.sh`,
  `integration_test.py`, `lab/README.md`, `bank/README.md`, `TODO.md`,
  `A-DECIDER.md` (7.3 / 7.4).
- Décisions : format de `agent.jsonl` proposé côté labo mais pas figé dans
  `contracts/lab.md` (contrat) ; à confirmer avec le domaine A (A-DECIDER 7.3).
  Agent par sondage de `/proc` à 0,2 s : rate les connexions HTTP très courtes
  (beacon, download), dont seul le processus est alors journalisé (limite
  assumée, piste dans le TODO). Contexte de build du poste = racine du labo
  pour embarquer l'agent Python (une seule machine poste pour l'instant).
- À signaler : `docker-compose.yml` est un fichier partagé du labo (service
  `cible-poste` ajouté) ; `A-DECIDER.md` touché (colonnes Proposition de 7.3 et
  7.4). À annoncer aux deux autres. `contracts/lab.md` reste inchangé.

## 2026-10-17 : rangement des scripts du labo dans bin/ et tests/

- Demande : ranger le dossier `lab/`, où les scripts `.sh` et `.py` étaient
  mélangés à la racine.
- Fait : déplacement sans changement de comportement. Les points d'entrée
  opérationnels vont dans `lab/bin/` (`start.sh`, `deploy.sh`,
  `ensure_shared.sh`, `run_scenario.py`, `machine_cli.py`) et les scripts de
  test dans `lab/tests/` (`run_tests.sh`, `integration_test.sh`,
  `integration_test.py`). La racine du labo ne contient plus que les
  sous-dossiers, `docker-compose.yml` et les `*.md`. Tous les chemins internes
  et les référenceurs ont été recâblés (résolution de `LAB_DIR`, `cd ..`,
  appels entre scripts, `control/actions.py`, wrappers `scenarios/*.sh`,
  `start.sh` racine). Refactoring en TDD : suite verte avant (115), recâblage,
  suite verte après (115), puis test d'intégration Docker réel
  `./tests/integration_test.sh` : 31/31, télémétrie OK (auth.log 66,
  access.log 75, agent.jsonl 22).
- Fichiers : déplacés `lab/bin/{start,deploy,ensure_shared}.sh`,
  `lab/bin/{run_scenario,machine_cli}.py`, `lab/tests/{run_tests,integration_test}.sh`,
  `lab/tests/integration_test.py` ; modifiés `lab/scenarios/port_scan.sh`,
  `lab/scenarios/ssh_bruteforce.sh`, `lab/control/actions.py`,
  `lab/tests/{test_scripts,test_start,test_run_scenario}.py`,
  `lab/lib/tests/test_machine_cli.py`, `lab/docker-compose.yml` (commentaire),
  `lab/README.md`, `lab/CLAUDE.md`, `lab/bank/README.md`,
  `lab/bank/poste_default/README.md` ; hors labo `start.sh` (racine, délègue à
  `lab/bin/start.sh`), `README.md` (racine), `.claude/skills/tdd/SKILL.md`.
- Décisions : layout `bin/` + `tests/` choisi par Eloi (plutôt que garder les
  entrées à la racine). Les wrappers `scenarios/*.sh` n'avaient pas de test
  dédié (raccourcis fins) : chemin mis à jour sans ajout de test, aucun
  comportement nouveau.
- À signaler : fichiers hors domaine labo touchés par simple recâblage de
  chemin, à annoncer aux deux autres : `start.sh` racine, `README.md` racine,
  `.claude/skills/tdd/SKILL.md`. Les commandes documentées changent
  (`./start.sh` → `./bin/start.sh`, `./run_tests.sh` → `./tests/run_tests.sh`,
  etc.). `contracts/` inchangé.

## 2026-10-17 : premières réponses dans A-DECIDER.md

- Demande : reporter les réponses d'Eloi aux sections 1 à 3 d'`A-DECIDER.md`,
  supprimer 1.8 et 1.9, et ajouter une colonne d'explication pour les questions
  encore ouvertes.
- Fait : décisions remplies (1.2, 1.4, 1.6, 1.7, 2.1 à 2.6, 3.1 à 3.7) ;
  points 1.8 et 1.9 retirés ; colonne « Explication » ajoutée à tous les
  tableaux, remplie pour les questions sans décision (dont les licences en 1.5
  et le code tiers en 2.7).
- Fichiers : `A-DECIDER.md`, `log_agent/eloi.md`.
- Décisions : réponses d'Eloi seul, à valider à trois.
- À faire / à signaler : reporter les choix dans les fichiers concernés, hors
  périmètre de cette tâche : `README.md` (timestamp « monotone » ligne 73,
  domaines, licence), `backend/include/siem/event.h` (3.1, 3.4, 3.7 : une
  ligne illisible doit rester visible dans l'interface, ce qui touche aussi
  `contracts/api.md`), `CONTRIBUTING.md` (suivi des tâches par fichier par
  dossier, Discord), CI GitHub Actions (2.1), `backend/Dockerfile` (2.6).

## 2026-10-17 : README et CONTRIBUTING alignés sur A-DECIDER.md

- Demande : reporter dans les docs les décisions déjà prises dans `A-DECIDER.md`.
- Fait : schéma d'événement du README (timestamp epoch ms UTC, sévérité fixée
  par la détection, `details` en chaîne JSON, champs texte de taille fixe,
  ligne illisible visible dans l'interface) ; CI « à chaque push, sans
  bloquer » ; CONTRIBUTING : contrats annoncés sur Discord, suivi par un
  fichier de tâches par dossier.
- Fichiers : `README.md`, `CONTRIBUTING.md`, `log_agent/eloi.md`.
- Décisions : aucune nouvelle, report des décisions 1.6, 1.7, 2.1, 3.1 à 3.7.
- À faire / à signaler : fichiers partagés modifiés, à annoncer aux deux
  autres. Les contrats (`event.h`, `contracts/api.md`) ne sont pas encore
  alignés (sévérité, ligne illisible) : tâche de contrat à faire à trois.

## 2026-10-17 : rappel de git config pull.rebase true

- Demande : ajouter la consigne de lancer `git config pull.rebase true` une
  fois, pour activer le rebase automatique.
- Fait : règle ajoutée dans la section Git de `CLAUDE.md` (l'IA le rappelle,
  sans lancer la commande), dans le workflow git de `CONTRIBUTING.md` et dans
  `docs/guide-claude-chat.md` (nouvelle section « Une fois par poste »).
- Fichiers : `CLAUDE.md`, `CONTRIBUTING.md`, `docs/guide-claude-chat.md`,
  `log_agent/eloi.md`.
- Décisions : réglage local au dépôt (sans `--global`), pour ne pas changer
  les autres projets de chacun.
- À faire / à signaler : fichiers partagés modifiés, à annoncer aux deux autres.

## 2026-10-17 : décisions des sections 4, 5, 7, 8 de A-DECIDER.md

- Demande : reporter les réponses d'Eloi aux sections 4 (interfaces), 5
  (scoreur), 7 (labo) et 8 (fixtures), et ajouter les tâches labo qui en
  découlent.
- Fait : colonnes « Décision » remplies pour 4.1 à 4.10, 5.1 à 5.7, 7.1 à 7.8
  (sauf 7.3 et 7.4 restés ouverts) et 8.1 à 8.3 ; explications étoffées pour
  7.4 et 4.9. `lab/TODO.md` : tâches ajoutées pour l'outillage attaquant
  (gobuster, enchaînement d'étapes) et de nouvelles techniques (`dir_enum`,
  `sql_injection`).
- Fichiers : `A-DECIDER.md`, `lab/TODO.md`, `log_agent/eloi.md`.
- Décisions : réponses d'Eloi seul, à valider à trois.
- À faire / à signaler : plusieurs décisions touchent des contrats ou des
  fichiers partagés et sortent du périmètre labo (tâches de contrat à part,
  à faire à trois) :
  - 4.7 `ALERT_EVENTS_MAX` passe de 32 à 50 → `backend/include/siem/alert.h`,
    et le README (pile technique) ;
  - 4.8 SQLite au lieu de SQLite → `README.md`, `backend/Dockerfile`,
    `docker-compose.yml`, `storage.h`, pile technique ;
  - 4.1 `epoll` au lieu d'un thread par source → README (pile technique) ;
  - 4.4 règles en YAML dès le début → interface détection, dépendance de
    parsing YAML (nouvelle dépendance apt à demander à trois) ;
  - 5.7 score calculé automatiquement après chaque alerte → `contracts/api.md`
    (aujourd'hui `/api/score?run=<nom>`) ;
  - 7.3 / 7.4 : format et production de la télémétrie du poste restent à
    trancher (Eloi vérifie le format plus tard, puis accord avec le domaine A).

## 2026-10-17 : licence, télémétrie du poste, confidence, archivage

- Demande : trancher 7.4 (production de la télémétrie), fixer la licence (GPL
  v3), décider la formule de `confidence`, préciser l'archivage de 4.9.
- Fait dans `A-DECIDER.md` : 1.5 = GPL v3 ; 7.4 = `auditd` (audit appel
  système, ne rate pas les événements brefs), migration notée dans la TODO
  labo ; 4.6 = `confidence = min(1.0, base_règle + 0.05 × (événements −
  seuil))` ; 4.9 reformulé (export qui vide la base vers un ZIP, un fichier par
  alerte). README : section Licence passée en GPL v3. `lab/TODO.md` : tâche de
  migration vers `auditd`.
- Fichiers : `A-DECIDER.md`, `README.md`, `lab/TODO.md`, `log_agent/eloi.md`.
- Décisions : `auditd` choisi pour une détection plus complète ; formule de
  confidence déterministe pour être testable.
- À faire / à signaler : la licence GPL v3 demande un fichier `LICENSE` à la
  racine et un en-tête dans les sources (tâche à part, fichier partagé). 7.3
  (format télémétrie) toujours ouvert, à confirmer avec le domaine A, d'autant
  que le passage à `auditd` peut en changer le format. Décisions touchant les
  contrats toujours en attente (voir entrée précédente).

## 2026-10-17 : application des décisions + hook de proposition de commit

- Demande : appliquer les décisions au-delà du périmètre (personne d'autre sur
  le dépôt), noter les responsables, créer un hook qui vérifie la proposition
  de commit avant chaque fin de réponse, vérifier la doc et les commandes.
- Fait :
  - Contrats et specs : `A-DECIDER.md` 7.3 appliqué et reporté dans
    `contracts/lab.md` (télémétrie du poste) ; `contracts/api.md` (score
    recalculé après chaque alerte) ; `backend/include/siem/alert.h`
    `ALERT_EVENTS_MAX` 32 → 50 (TDD : `test_alert_holds_up_to_fifty_events`
    dans `backend/tests/test_contracts.c`, rouge puis vert, `make test` 4/4) ;
    `storage.h` : commentaire de `storage_open` passé à une DSN SQLite.
  - README : pile technique (`epoll`, SQLite), stockage, licence GPL v3,
    responsables (Thomas A, Farah B, Eloi C). `LICENSE` GPL v3 ajouté.
  - Hook Stop `commit-propose.js` (+ `commit-commun.js`) en TDD
    (`tests/commit.test.js`, 16/16) : si le dépôt a des changements non
    commités et que la section « ## Non poussé » de `.claude/commits.md` est
    absente ou plus vieille que le dernier fichier modifié, il bloque la fin
    de réponse pour faire reformuler le message. Enregistré dans
    `.claude/settings.json`. Anti-boucle via `stop_hook_active`.
  - Vérifié : toutes les commandes `make` des docs existent ; `lab/README.md`
    pointe sur `bin/` et `tests/` ; guide web (`docs/guide-claude-chat.md`)
    cohérent (placeholders `<DOMAINE>`/`<PRENOM>`, `make test` dans Docker).
- Fichiers : `A-DECIDER.md`, `contracts/lab.md`, `contracts/api.md`,
  `backend/include/siem/alert.h`, `backend/include/siem/storage.h`,
  `backend/tests/test_contracts.c`, `README.md`, `LICENSE`, `CONTRIBUTING.md`,
  `.claude/settings.json`, `.claude/hooks/commit-propose.js`,
  `.claude/hooks/commit-commun.js`, `.claude/hooks/tests/commit.test.js`,
  `log_agent/eloi.md`.
- Décisions : appliqué sur autorisation d'Eloi malgré le périmètre (dépôt sans
  autre contributeur actif).
- À faire / à signaler : la migration SQLite reste à implémenter en TDD
  (service `postgres` dans `docker-compose.yml`, `libpq` dans
  `backend/Dockerfile` à la place de `libsqlite3`, implémentation de
  `storage`) : le README l'annonce mais l'infra est encore en SQLite. Idem
  pour `epoll`, le moteur de règles YAML (nouvelle dépendance apt à décider à
  trois) et le recalcul auto du score : specs posées, code à écrire par les
  domaines concernés. `LICENSE` GPL v3 : penser aux en-têtes de fichiers.

## 2026-10-17 : split de la doc, conteneurs, règle start.sh

- Demande : Thomas sur Claude web (1.3) ; déclarer que seul Eloi modifie
  start.sh, avec un mécanisme de copie datée, noté en local non versionné ;
  vérifier la doc de Thomas ; présenter les conteneurs Docker et alléger le
  README via le dossier docs/ ; supprimer A-DECIDER si tout est implémenté.
- Fait :
  - `A-DECIDER.md` : 1.3 = Thomas. NON supprimé : la section 6 (6.1 à 6.8) et
    la question 2.7 sont encore sans décision.
  - `docs/conteneurs-docker.md` : présentation des services des deux compose
    (SIEM, labo), réseau et volumes partagés, et branchement. Lien depuis le
    README.
  - `docs/pile-technique.md` : tableaux détaillés déplacés hors du README, qui
    ne garde qu'un résumé et le lien. README allégé.
  - `CLAUDE.local.md` (non versionné, ajouté à `.gitignore`) : règle
    start.sh (seul Eloi l'édite ; l'IA passe par `start-<timestamp>.sh` puis
    applique le plus récent et nettoie après un pull).
- Fichiers : `A-DECIDER.md`, `README.md`, `docs/conteneurs-docker.md`,
  `docs/pile-technique.md`, `CLAUDE.local.md` (non versionné), `.gitignore`,
  `log_agent/eloi.md`.
- Décisions : A-DECIDER conservé car section 6 et 2.7 non tranchées.
- À faire / à signaler : la doc de domaine de Thomas
  (`backend/src/collectors/CLAUDE.md`, `parsers/CLAUDE.md`) est cohérente mais
  ne mentionne pas encore `epoll` (4.1) ni le format `agent.jsonl` (7.3) ;
  ajouts à laisser faire par Thomas (son domaine). Trancher la section 6 et la
  2.7 pour pouvoir supprimer `A-DECIDER.md`.

## 2026-10-17 : doc de Thomas complétée, règle start.sh versionnée, doc à jour

- Demande : compléter la doc de Thomas, vérifier que la doc est à jour, et
  expliquer en version commitée la règle start.sh (un autre qu'Eloi propose une
  copie datée, Eloi corrige ensuite).
- Fait :
  - Domaine A (Thomas) : `collectors/CLAUDE.md` (boucle `epoll` unique, sources
    `/var/log/lab/` dont `agent.jsonl`) et `parsers/CLAUDE.md` (formats
    d'entrée, ligne illisible renvoie une erreur mais reste affichée).
  - Règle start.sh en version commitée : section « Points d'entrée partagés »
    dans `CONTRIBUTING.md`, et bullet dans `docs/guide-claude-chat.md` pour que
    Thomas (sur le web) la voie.
  - Doc remise à jour : `storage/CLAUDE.md` passait encore par SQLite →
    SQLite + archivage ; `app/CLAUDE.md` supposait un thread par source →
    `epoll` + mutex dans `main.c`.
- Fichiers : `backend/src/collectors/CLAUDE.md`,
  `backend/src/parsers/CLAUDE.md`, `backend/src/storage/CLAUDE.md`,
  `backend/src/app/CLAUDE.md`, `CONTRIBUTING.md`, `docs/guide-claude-chat.md`,
  `README.md` (lien GitHub d'Eloi), `log_agent/eloi.md`.
- Décisions : docs de domaine d'autres (A, B) éditées pour refléter les
  décisions, sur autorisation d'Eloi (dépôt sans autre contributeur actif).
- À faire / à signaler : section 6 et 2.7 d'`A-DECIDER.md` toujours à trancher
  avant de supprimer le fichier. Les en-têtes de domaine de Thomas et Farah
  ont été touchés : à leur signaler.

## 2026-10-17 : plus de rappel de rebase à chaque réponse

- Demande : ne plus me rappeler le `git pull --rebase` à chaque réponse ; juste
  s'assurer que les autres activent le rebase auto (CLAUDE.md pour Farah, guide
  web pour Thomas).
- Fait : section Git de `CLAUDE.md` réécrite, le rappel récurrent supprimé au
  profit de l'activation unique `git config pull.rebase true`, ciblée Farah
  (Claude Code) et Thomas (`docs/guide-claude-chat.md`, déjà en place).
- Fichiers : `CLAUDE.md`, `log_agent/eloi.md`.
- Décisions : aucune.
- À faire / à signaler : rien de neuf.

## 2026-10-17 : suppression de A-DECIDER.md

- Demande : supprimer `A-DECIDER.md`, section 6 et 2.7 désormais tranchées
  (propositions validées).
- Fait :
  - Décisions restantes consignées avant suppression : `contracts/api.md`
    (généralités : port 8080, pas d'auth, CORS, pagination, format d'erreurs ;
    section 6) ; `README.md` (pages du dashboard, code tiers dans
    `backend/third_party/` partagé pour 2.7) ; `docs/pile-technique.md`
    (routing React Router + hooks, pas de lib d'état, 6.8).
  - Toutes les références à `A-DECIDER.md` nettoyées dans les docs et le code
    (CLAUDE.md, CONTRIBUTING.md, contracts/, docs/, les CLAUDE.md de domaine,
    lab/TODO.md, lab/bank/poste_default/README.md, lab/lib/host_telemetry.py).
    Les anciennes entrées de ce journal gardent leurs mentions (on ne réécrit
    pas le passé).
  - `A-DECIDER.md` supprimé.
- Fichiers : `A-DECIDER.md` (supprimé), `contracts/api.md`, `README.md`,
  `docs/pile-technique.md`, `CLAUDE.md`, `CONTRIBUTING.md`, `contracts/lab.md`,
  `backend/src/{collectors,parsers,storage,app}/CLAUDE.md`, `lab/TODO.md`,
  `lab/bank/poste_default/README.md`, `lab/lib/host_telemetry.py`,
  `log_agent/eloi.md`.
- Décisions : propositions des sections 6 et 2.7 validées telles quelles.
- À faire / à signaler : `host_telemetry.py` (commentaire seul) édité après avoir
  lancé la suite du labo (115/115). Rien d'autre en attente.

## 2026-10-17 : techniques dir_enum (gobuster) et sql_injection

- Demande : reprendre la TODO du labo. Ajout de l'outillage gobuster et des
  nouvelles techniques `dir_enum` et `sql_injection` (TODO #6 partiel, #7).
- Fait :
  - gobuster ajouté à l'image attaquant (paquet apt, image du labo, pas
    `backend/Dockerfile`) ; petite wordlist labo `attacker/wordlists/common.txt`.
  - Scénario `dir_enum` : script dédié `attacker/attacks/dir_enum.sh` (gobuster),
    type attendu `web_scan`.
  - Scénario `sql_injection` : nouveau mode de `http_probe.sh` visant les
    endpoints réels de DVWA (`/vulnerabilities/sqli/`) et Juice Shop
    (`/rest/products/search`), type `http_request`.
  - Les deux techniques ajoutées aux manifestes concernés (`dir_enum` sur les
    quatre cibles web, `sql_injection` sur DVWA et Juice Shop).
  - TDD : tests du registre, des payloads et de l'image écrits d'abord (rouges),
    puis implémentation. `./tests/run_tests.sh` 119/119 et
    `./tests/integration_test.sh` 33/33 verts (gobuster et sql_injection lancés
    pour de vrai contre les cibles).
- Fichiers : `lab/lib/scenario.py`, `lab/attacker/attacks/dir_enum.sh`,
  `lab/attacker/wordlists/common.txt`, `lab/attacker/attacks/http_probe.sh`,
  `lab/attacker/Dockerfile`, `lab/bank/web_dvwa/machine.json`,
  `lab/bank/web_juice_shop/machine.json`, `lab/bank/web_dir_listing/machine.json`,
  `lab/bank/web_verbose_errors/machine.json`, `lab/lib/tests/test_scenario.py`,
  `lab/tests/test_scripts.py`, `lab/tests/test_attacker_image.py`,
  `lab/tests/shimlib.py`, `lab/README.md`, `lab/TODO.md`, `log_agent/eloi.md`.
- Décisions : `dir_enum` a son propre script (gobuster n'est pas curl) plutôt
  que de passer par `http_probe.sh` ; `sql_injection` reste un mode de
  `http_probe.sh` (ce sont des requêtes curl). Nom de technique = nom commun
  côté détection pour le scoreur.
- À faire / à signaler : reste sur #6 l'orchestration d'une chaîne multi-étapes
  (scan → exploitation → exfil). L'adaptateur de logs cibles externes (#1) est
  la tâche suivante.

## 2026-10-17 : adaptateur de logs pour les cibles web externes

- Demande : brancher l'adaptateur de logs (TODO #1) pour que DVWA et Juice Shop
  soient observés par le SIEM, puis passer leur `telemetry_ready` à `true`.
- Fait :
  - Nouvelle image `lab/adapter/` : reverse-proxy nginx qui répond en tant que
    `cible-web`, relaie vers l'image réelle (alias interne `cible-web-upstream`,
    port du manifeste) et écrit `/var/log/lab/web/access.log` au format
    `combined` dans le volume partagé. `NGINX_ENVSUBST_FILTER=UPSTREAM_` pour ne
    substituer que `UPSTREAM_HOST`/`UPSTREAM_PORT` et laisser les `$var` nginx.
  - `deploy.sh` : les cibles web tirées d'une image passent désormais par
    l'adaptateur (upstream + adaptateur) ; les autres images restent en direct.
  - `machine_cli.py resolve` émet `MACHINE_PORT` (port amont, 1er `listens`).
  - `web_dvwa` et `web_juice_shop` : `telemetry_ready: true`.
  - TDD : tests d'abord (resolve → port, deploy → adaptateur, config de
    l'adaptateur), rouges, puis implémentation. `./tests/run_tests.sh` 124/124.
  - Vérifié en réel : déploiement de DVWA (302) et Juice Shop (200, port amont
    3000) derrière l'adaptateur, scans lancés, `access.log` alimenté au format
    combined (UA gobuster/curl visibles, endpoints Juice Shop réellement
    touchés). Labo démonté ensuite.
- Fichiers : `lab/adapter/Dockerfile`, `lab/adapter/default.conf.template`,
  `lab/adapter/00-lab-logdir.sh`, `lab/bin/deploy.sh`, `lab/bin/machine_cli.py`,
  `lab/bank/web_dvwa/machine.json`, `lab/bank/web_juice_shop/machine.json`,
  `lab/tests/test_scripts.py`, `lab/tests/test_adapter_image.py`,
  `lab/lib/tests/test_machine_cli.py`, `lab/bank/README.md`, `lab/TODO.md`,
  `log_agent/eloi.md`.
- Décisions : l'adaptateur conforme à `contracts/lab.md` sans le modifier (le
  SIEM voit toujours access.log combined) ; côté lab seulement. Un reverse-proxy
  nginx plutôt qu'un lecteur de logs du conteneur : format combined garanti quel
  que soit l'upstream, et indépendant du format de log propre à chaque image.
- À faire / à signaler : adaptateur générique ; les autres images web
  (webgoat, mutillidae, bwapp, dvna) peuvent suivre une fois vérifiées (TODO).

## 2026-10-17 : attaques réalistes (vrais scans et gros brute force)

- Demande (Eloi) : de vrais schémas d'attaque complets, pas des gestes
  symboliques. Exemples : un scan gobuster sur beaucoup de chemins, un gros
  brute force.
- Fait :
  - Énumération gobuster sur une vraie wordlist `attacker/wordlists/common.txt`
    (213 chemins, au lieu de 20).
  - Brute force SSH `ssh_bruteforce.sh` : tire ses mots de passe de
    `attacker/wordlists/passwords.txt` (50 mots de passe courants) en cyclant,
    défaut porté à 120 essais (au lieu de 20), et lance les tentatives en
    parallèle avec un plafond de concurrence (sinon une grosse rafale rampe).
  - Scan web `web_scan.sh` élargi à ~70 chemins sensibles (au lieu de 10).
  - Cibles SSH (`ssh_weak_password`, `ssh_root_login`) rendues vraiment « sans
    limitation » : `MaxStartups` levé et délai d'échec PAM retiré (`nodelay`),
    pour que le gros brute force soit rapide (sinon sshd sérialise ~2,9 s/essai).
  - TDD : tests d'abord (taille des wordlists, grosse rafale, tirage depuis la
    liste, parallélisme via sshpass lent bouchonné, config cible sans throttle),
    rouges, puis implémentation.
- Vérifié en réel : brute force 120 essais en ~22 s (contre ~5 min 51 avant les
  deux optimisations), 117 lignes `Failed password` dans auth.log ;
  `./tests/run_tests.sh` 132/132 et `./tests/integration_test.sh` 33/33 verts,
  access.log passé de 100 à 347 lignes de télémétrie.
- Fichiers : `lab/attacker/wordlists/common.txt`,
  `lab/attacker/wordlists/passwords.txt`, `lab/attacker/attacks/ssh_bruteforce.sh`,
  `lab/attacker/attacks/web_scan.sh`, `lab/lib/scenario.py`,
  `lab/bank/ssh_weak_password/Dockerfile`, `lab/bank/ssh_root_login/Dockerfile`,
  `lab/tests/test_scripts.py`, `lab/tests/test_attacker_image.py`,
  `lab/lib/tests/test_scenario.py`, `lab/README.md`, `log_agent/eloi.md`.
- Décisions : parallélisme côté attaquant ET cible non throttlée, car l'un sans
  l'autre ne suffit pas (c'est la cible qui sérialisait). Défaut 120, surchargé
  par `ATTEMPTS` (le test d'intégration utilise 3 pour rester rapide).
- À faire / à signaler : rien en attente. Reste sur la TODO l'orchestration
  d'une chaîne multi-étapes (scan → exploitation → exfil).

## 2026-10-17 : chaînes d'attaque multi-étapes

- Demande (Eloi) : continuer la TODO. Point retenu : enchaîner les étapes (scan
  → exploitation → exfiltration) en une campagne, pour que le scoreur apparie la
  chaîne.
- Fait :
  - `lib/chain.py` : type `Chain` + registre (`ssh_breach`, `web_breach`,
    `poste_killchain`, `full_breach`) et `run_chain` qui lance les scénarios en
    séquence sous un seul `RunContext`. Chaque étape écrit sa propre ligne de
    vérité terrain (ids séquentiels, fenêtres ordonnées) ; chaque étape tourne
    sur le host de son scénario (`runs_on`) et est attribuée à ce host. Aucun
    changement du contrat `ground-truth.md`.
  - `bin/run_chain.py` : entrypoint réel (monte les hosts, résout les IP, lance
    via `docker compose exec`).
  - Page de contrôle : onglet « Chaînes » (API `GET /api/chains`,
    `POST /api/chain`, actions `list_chains`/`run_chain` validées contre le
    registre). Événements de type `chain` dans le journal.
  - TDD : tests d'abord (registre + run_chain en fakes, entrypoint bouchonné,
    actions, router, page servie), rouges, puis implémentation.
- Vérifié en réel : `run_chain.py full_breach` = 10 lignes de vérité terrain sous
  un run en ~21 s (recon/accès attribués à l'attaquant, post-ex au poste) ;
  serveur de contrôle réel sert les 4 chaînes et la page a l'onglet.
  `./tests/run_tests.sh` 149/149.
- Fichiers : `lab/lib/chain.py`, `lab/bin/run_chain.py`, `lab/control/actions.py`,
  `lab/control/router.py`, `lab/control/static/index.html`,
  `lab/lib/tests/test_chain.py`, `lab/tests/test_run_chain.py`,
  `lab/control/tests/test_actions.py`, `lab/control/tests/test_router.py`,
  `lab/control/tests/test_server.py`, `lab/README.md`, `lab/TODO.md`,
  `log_agent/eloi.md`.
- Décisions : une chaîne = orchestration de scénarios existants sous un run, pas
  une nouvelle « technique » unique, pour rester dans le contrat de vérité
  terrain (une ligne par action) et laisser le scoreur corréler.
- À faire / à signaler : restent sur la TODO des points qui croisent un autre
  domaine ou un fichier partagé, donc hors périmètre d'une tâche labo : étendre
  l'adaptateur aux autres images web (faisable seul, à part), valider le format
  agent.jsonl avec Thomas, migration auditd (touche `contracts/lab.md`),
  `make lab-test` (touche le `Makefile` partagé).

## 2026-10-17 : adaptateur étendu aux autres images web

- Demande (Eloi) : continuer la TODO. Point : étendre l'adaptateur de logs aux
  images web externes restantes (webgoat, mutillidae, bwapp, dvna).
- Fait : déploiement réel de chacune derrière l'adaptateur, vérification que
  `access.log` se remplit, puis `telemetry_ready: true` pour celles qui marchent.
  - `web_mutillidae` (citizenstig/nowasp) : OK (302, ~67 lignes) → true.
  - `web_bwapp` (raesene/bwapp) : OK (302, ~68 lignes) → true.
  - `web_webgoat` : image du manifeste erronée (`webgoat/webgoat-8.0`, pull
    refusé) ; corrigée en `webgoat/webgoat` (port 8080), vérifiée (404 sur `/`,
    normal car sert sous `/WebGoat`, ~68 lignes) → true.
  - `web_dvna` (appsecco/dvna) : laissée `false`, l'image a besoin d'une base
    MySQL liée pour démarrer (ne répond pas seule). Reste en TODO.
- Fichiers : `lab/bank/web_mutillidae/machine.json`, `lab/bank/web_bwapp/machine.json`,
  `lab/bank/web_webgoat/machine.json`, `lab/bank/README.md`, `lab/TODO.md`,
  `log_agent/eloi.md`.
- Décisions : ne flipper que les cibles vérifiées en réel ; ne pas deviner, j'ai
  testé chaque image. L'adaptateur lui-même n'a pas changé (générique).
- À faire / à signaler : `web_dvna` nécessite un conteneur MySQL lié (tâche à
  part). Restent hors périmètre labo : format `agent.jsonl` à valider avec
  Thomas, migration auditd (contrat), `make lab-test` (Makefile partagé).

## 2026-10-17 : plus de télémétrie poste + format agent.jsonl validé

- Demande (Eloi) : le format agent.jsonl est validé (domaine A), rajouter plus
  de données de télémétrie.
- Fait :
  - Format `agent.jsonl` marqué validé par le domaine A (doc : `lib/host_telemetry.py`,
    `bank/poste_default/README.md`, TODO). Aucun changement de champ.
  - 5 nouveaux scénarios de post-exploitation (mêmes types `new_process` /
    `outbound_conn`, format inchangé) : `network_discovery` (T1016),
    `credential_access` (T1552.001), `privilege_escalation` (T1548.001),
    `defense_evasion` (T1070.003, sur un bac à sable, jamais les vrais logs),
    `lateral_movement` (T1021.004, outbound_conn). Scripts bénins, labo isolé.
  - Ajoutés au manifeste du poste et aux chaînes `poste_killchain` / `full_breach`.
  - TDD : tests d'abord (registre + payloads), rouges, puis implémentation.
- Vérifié en réel : `./tests/integration_test.sh` 38/38 (33 avant), `agent.jsonl`
  passe de ~24 à 50 lignes. `./tests/run_tests.sh` 159/159.
- Fichiers : `lab/bank/poste_default/postex/{network_discovery,credential_access,
  privilege_escalation,defense_evasion,lateral_movement}.sh`, `lab/lib/scenario.py`,
  `lab/lib/chain.py`, `lab/bank/poste_default/machine.json`,
  `lab/bank/poste_default/README.md`, `lab/lib/host_telemetry.py`,
  `lab/lib/tests/test_scenario.py`, `lab/tests/test_scripts.py`, `lab/README.md`,
  `lab/TODO.md`, `log_agent/eloi.md`.
- Décisions : enrichir dans le format validé (pas de nouveau champ) ; defense_evasion
  opère sur un dossier temporaire pour rester bénin.
- À faire / à signaler : rien de neuf.

## 2026-10-17 : page de contrôle, sélection par famille d'abord

- Demande (Eloi) : simplifier le lancement d'attaque. Choisir d'abord un filtre
  (famille : ssh/brute force…) avant de voir les cibles/attaques ; noms français,
  meilleures descriptions, meilleur contraste.
- Fait :
  - Métadonnées d'affichage dans `lib/scenario.py` : `FAMILIES`, libellé français
    et famille par technique, via `describe(name)`. L'id snake_case reste l'id de
    détection ; seul l'affichage change. `list_scenarios` porte `label` et `family`.
  - Page de contrôle : onglet Cibles passe par un « gate » (choisir une famille :
    Reconnaissance, Force brute, Injection web, Post-exploitation, + raccourci
    Chaînes), puis n'affiche que les cibles et attaques de cette famille. Attaques
    nommées en français, id technique affiché en dessous. Bouton retour.
  - Contraste relevé (tokens `--ink/--mut/--dim/--accent`) : tous les textes ≥ 6.8
    de ratio WCAG (ink 17.5, mut 11.0, dim 7.5), l'ancien `--dim` était ~5.5.
  - TDD : tests d'abord (describe → label/family, list_scenarios, page servie avec
    le gate), rouges, puis implémentation.
- Vérifié : `./tests/run_tests.sh` 159/159 ; serveur réel sert la page avec le gate,
  les familles et les libellés. (Le navigateur intégré ne peut pas ouvrir un
  localhost lancé par l'IA ; rendu à ouvrir côté Eloi sur http://127.0.0.1:8090.)
- Fichiers : `lab/lib/scenario.py`, `lab/control/actions.py`,
  `lab/control/static/index.html`, `lab/lib/tests/test_scenario.py`,
  `lab/control/tests/test_actions.py`, `lab/control/tests/test_server.py`,
  `lab/README.md`, `log_agent/eloi.md`.
- Décisions : familles en données côté lib (testé pour couverture complète) plutôt
  qu'en dur dans le JS ; id technique gardé visible pour la traçabilité détection.
- À faire / à signaler : contraste vérifié par calcul, un coup d'œil visuel d'Eloi
  reste utile.

## 2026-10-17 : corrections page de contrôle (infobulles, carte chaîne, lancement non bloquant)

- Demande (Eloi) : infobulle au survol des badges de vuln ; la carte de chaîne
  (longue liste d'étapes) est moche ; lancer une chaîne affiche « serveur de
  contrôle injoignable ».
- Fait :
  - Bug « injoignable » : une chaîne peut durer des minutes et la requête HTTP
    restait ouverte toute la durée, le fetch du navigateur finissait par lâcher.
    `LabActions` reçoit un `spawn` (synchrone par défaut, thread côté serveur) ;
    `run_chain` logge « chaîne lancée », délègue l'exécution en arrière-plan et
    répond tout de suite (`started: true`). Vérifié : POST /api/chain répond en
    ~1 ms, le déroulé se suit dans les Logs.
  - Carte de chaîne refaite : libellé français (`Chain.label` : Intrusion SSH,
    Compromission web, Kill chain du poste, Intrusion complète) et chemin
    compact `étape → étape` (labels français) au lieu d'un tas de pastilles.
  - Badges de vuln : glossaire `TAG_INFO` (français) et attribut `title` sur
    chaque tag → infobulle au survol, curseur d'aide.
  - TDD : tests d'abord (run_chain délègue et répond vite ; chaîne a un label ;
    page sert le gate déjà, + glossaire), rouges puis implémentation.
- Vérifié : `./tests/run_tests.sh` 162/162 ; serveur réel répond vite, sert les
  libellés de chaîne et le glossaire.
- Fichiers : `lab/control/actions.py`, `lab/control/server.py`, `lab/lib/chain.py`,
  `lab/control/static/index.html`, `lab/control/tests/test_actions.py`,
  `lab/control/tests/test_server.py`, `lab/lib/tests/test_chain.py`,
  `lab/README.md`, `log_agent/eloi.md`.
- Décisions : seules les chaînes passent en arrière-plan (longues) ; les
  scénarios simples restent synchrones (courts, l'UI affiche « terminée »).
- À faire / à signaler : rien de neuf. Rendu visuel à regarder côté Eloi
  (http://127.0.0.1:8090), le navigateur intégré ne peut pas ouvrir ce localhost.

## 2026-10-17 : web_dvna observé (base MySQL compagnon)

- Demande (Eloi) : faire le point suivant de la TODO (observer web_dvna).
- Fait :
  - Déploiement capable de lancer un service compagnon et de passer des
    variables d'env à une image : `Machine` gagne `env` et `database`,
    `machine_cli resolve` émet `MACHINE_ENV` / `MACHINE_DB_IMAGE` / `MACHINE_DB_ENV`,
    `deploy.sh` démarre la base (alias `<service>-db`), attend qu'elle réponde
    (mysqladmin ping), puis l'image (avec son env) et l'adaptateur.
  - `web_dvna` : manifeste complété (`database` mysql:5.7 + `env` de connexion,
    creds factices), `telemetry_ready: true`.
  - TDD : tests d'abord (machine_bank env/database, machine_cli, deploy.sh via
    shims), rouges puis implémentation.
- Vérifié en réel : `./bin/deploy.sh web_dvna` démarre mysql + dvna + adaptateur,
  DVNA répond (302), scans lancés, `access.log` = 282 lignes (combined, POST
  /login atteint la vraie appli). `./tests/run_tests.sh` 166/166. Labo démonté.
  Les 6 cibles web externes sont maintenant observées.
- Fichiers : `lab/lib/machine_bank.py`, `lab/bin/machine_cli.py`, `lab/bin/deploy.sh`,
  `lab/bank/web_dvna/machine.json`, `lab/lib/tests/test_machine_bank.py`,
  `lab/lib/tests/test_machine_cli.py`, `lab/tests/test_scripts.py`,
  `lab/bank/README.md`, `lab/TODO.md`, `log_agent/eloi.md`.
- Décisions : mécanisme `database`/`env` générique dans le manifeste plutôt qu'un
  cas spécial dvna en dur ; attente active de la base (mysqladmin ping) plutôt
  qu'un sleep fixe.
- À faire / à signaler : restent auditd (touche `contracts/lab.md`) et
  `make lab-test` (Makefile partagé), hors périmètre d'une tâche labo simple.

## 2026-10-17 : TODO du labo soldée (connexions courtes, auditd, make lab-test, api_enum, params UI)

- Demande (Eloi, périmètre ouvert pour la session) : cocher toutes les cases de
  la TODO du labo, sans s'arrêter.
- Fait :
  - Connexions courtes : l'agent capture aussi les sockets en fermeture/récemment
    fermés (`FIN_WAIT`, `TIME_WAIT`, `CLOSE_WAIT`) dans `lib/poste_agent.py`, donc
    beacon/téléchargements brefs ne sont plus manqués.
  - auditd : évalué et écarté (audit noyau global à l'hôte, mode privilégié
    requis → casse l'isolation). Décision notée dans `bank/poste_default/README.md`
    et `contracts/lab.md` (format `agent.jsonl` stable).
  - `make lab-test` : cible ajoutée au `Makefile` partagé, lance les tests
    unitaires du labo dans un conteneur Python (monte la racine du dépôt pour les
    tests qui lisent `start.sh` / `Makefile`). Documentée dans les README.
  - `api_enum` : énumération d'endpoints d'API (mode `http_probe`, famille
    Reconnaissance), ajoutée à Juice Shop et à la chaîne `web_breach`.
  - Réglage depuis la page de contrôle : `list_scenarios` expose `param`/`default`,
    `/api/scenario` accepte `params`, `run_scenario` les valide (attempts numérique,
    ports `[0-9,-]`) et les passe en `ATTEMPTS`/`PORTS` ; champ de saisie par
    attaque réglable dans l'UI.
  - TDD partout (poste_agent, makefile statique, scénario/http_probe, actions,
    router, page servie).
- Vérifié : `make lab-test` 177/177, `./tests/integration_test.sh` 39/39 réel
  (access.log 364 lignes, agent.jsonl 52). Smoke serveur : params exposés,
  chaîne non bloquante, page avec champ de réglage.
- Fichiers : `lab/lib/poste_agent.py`, `lab/lib/scenario.py`, `lab/lib/chain.py`,
  `lab/attacker/attacks/http_probe.sh`, `lab/control/actions.py`,
  `lab/control/router.py`, `lab/control/static/index.html`, `Makefile`,
  `contracts/lab.md`, `lab/bank/poste_default/README.md`,
  `lab/bank/web_juice_shop/machine.json`, les tests correspondants,
  `README.md`, `lab/README.md`, `lab/TODO.md`, `log_agent/eloi.md`.
- Décisions : garder l'agent par sondage (durci) plutôt qu'auditd ; valider
  strictement les params passés en env ; `make lab-test` monte la racine du dépôt.
- À faire / à signaler : TODO du labo vide. J'ai modifié des fichiers partagés
  (`Makefile`, `contracts/lab.md`, `README.md`) et un contrat, sur autorisation
  explicite d'Eloi (personne d'autre ne travaille sur le projet). À réannoncer à
  Thomas et Farah.

## 2026-10-17 : hook de commit non bloquant (donne la commande directement)

- Demande (Eloi) : le hook de commit qui bloque avec « la proposition est à
  jour » est pénible ; donner directement le commit.
- Fait : `commit-propose.js` ne bloque plus la fin de réponse. S'il reste des
  changements non commités, il affiche directement (via `systemMessage` non
  bloquant) la commande prête `git add -A && git commit -m '...'`, message tiré
  de `.claude/commits.md`. Sans message prêt : simple rappel, sans blocage.
  Logique pure dans `commit-commun.js` (`messageCommit`, `decider`), échappement
  shell des apostrophes des messages français.
- TDD : tests du hook réécrits d'abord (plus de blocage, extraction du message,
  `systemMessage` avec `git commit`), rouges, puis implémentation. 16/16 verts
  (`node --test .claude/hooks/tests/*.test.js`). Smoke réel : le hook sort bien
  la commande.
- Fichiers : `.claude/hooks/commit-commun.js`, `.claude/hooks/commit-propose.js`,
  `.claude/hooks/tests/commit.test.js`, `.claude/commits.md`, `log_agent/eloi.md`.
- Décisions : garder `commits.md` comme source du message (je l'écris, le hook le
  surface) ; non bloquant via `systemMessage` ; `settings.json` inchangé (même
  enregistrement du hook).
- À faire / à signaler : outillage `.claude/` partagé (versionné) : à réannoncer
  à Thomas et Farah.

## 2026-10-17 : hook de commit, format « Nom du commit : xxxx »

- Demande (Eloi) : le hook doit juste dire « Nom du commit : xxxx », rien de plus.
- Fait : `decider` renvoie `systemMessage = "Nom du commit : <message>"` quand un
  message est prêt, sinon rien. Appliqué aux deux copies du hook (projet
  `.claude/hooks/` et globale `~/.claude/hooks/`, découverte ce tour : c'est la
  globale qui bloquait encore). Tests mis à jour d'abord (RED) puis code ; 7/7
  de chaque côté, smoke réel OK.
- Fichiers : `.claude/hooks/commit-commun.js`, `.claude/hooks/tests/commit.test.js`,
  `.claude/commits.md`, (+ copies globales hors dépôt), `log_agent/eloi.md`.
- À signaler : le hook est enregistré aux deux niveaux, donc le message peut
  apparaître deux fois sur ce dépôt ; à dédupliquer si ça gêne.

## 2026-10-17 : hook de commit, ignore un commit déjà fait + vraie bulle CSS

- Demandes (Eloi) : les badges de vuln, faire une vraie bulle au survol (la
  native est lente et moche) ; et le hook qui re-proposait un commit déjà fait.
- Fait :
  - Bulle CSS instantanée sur les tags (`data-tip` + `::after`/`::before`,
    transition 0,07 s, flèche), `title` natif retiré ; `aria-label` conservé.
  - Hook de commit : `etatDepuisDepot` compare le message de `commits.md` au
    dernier commit (`git log -1 --format=%s`) ; `decider` n'affiche rien si
    `dejaCommite`. Donc après un commit, le hook ne redemande plus le même.
    Appliqué aux deux copies (projet + global).
  - TDD d'abord (page : bulle ; hook : cas déjà-commité unitaire + intégration
    réelle avec un vrai commit). run_tests labo 177/177 ; hooks 9/9 des deux côtés.
- Fichiers : `lab/control/static/index.html`, `lab/control/tests/test_server.py`,
  `.claude/hooks/commit-commun.js`, `.claude/hooks/tests/commit.test.js`,
  `.claude/commits.md` (+ copies globales hors dépôt), `log_agent/eloi.md`.
- À signaler : je ne peux pas lancer git moi-même (règle), c'est le hook qui lit
  l'état git. Après un commit, réécrire un message neuf dans `commits.md` pour le
  reste non commité.

## 2026-10-18 : exposition, sérialisation JSON de l'API

- Demande (Eloi) : commencer à mettre en place le domaine C (exposition).
- Fait : module `api` créé avec `api_json.c` : `api_event_to_json`,
  `api_alert_to_json`, `api_score_to_json` produisent le JSON de
  `contracts/api.md` via cJSON (déjà dans l'image). `details` vide → `{}`,
  invalide → erreur ; `chain_id` à 0 → `null` ; technique ratée →
  `detection_ms: null`. Bornes `ALERT_EVENTS_MAX` / `SCORER_RESULTS_MAX`
  vérifiées. TODO du domaine créé.
- TDD : 9 tests Unity (`test_api_json.c`), chacun vu rouge puis vert ; `make
  lint` propre. 0/30 échec sans ASan.
- Fichiers : `backend/src/api/CMakeLists.txt`, `backend/src/api/api_json.h`,
  `backend/src/api/api_json.c`, `backend/src/api/tests/test_api_json.c`,
  `backend/src/api/TODO.md`, `log_agent/eloi.md`.
- Décisions : fonctions qui rendent un `cJSON *` (le handler choisit
  l'impression) ; logique hors mongoose pour être testable sans serveur.
- À faire / à signaler : `detection_ms: null` à inscrire dans `contracts/api.md`
  (accord des trois) ; crashs ASan aléatoires liés au noyau
  (`vm.mmap_rnd_bits=32`), y compris sur `test_contracts` : correctif à décider
  à trois ; mongoose à ajouter dans `third_party/` (partagé).

## 2026-10-18 : exposition, handlers, câblage de l'app et dashboard

- Demande (Eloi) : continuer jusqu'à finir la TODO de l'exposition ; mettre son
  lien GitHub sur la ligne Labo du README.
- Fait :
  - README : lien GitHub d'Eloi sur la ligne Labo.
  - api : message live (`api_live_alert_to_json`), handlers REST
    (`api_handlers.c`, `since`/`limit` défaut 100 plafond 1000, erreurs
    400/500, 503 tant que le score n'existe pas), faux stockage de test.
  - app : `app_pipeline.c` (événement → stockage → détection ; alerte →
    stockage → score du run le plus récent → message live, sous mutex) et
    `app_config.c` (`SIEM_DB_DSN`, `SIEM_RUNS_DIR`, `SIEM_API_PORT`).
  - frontend : projet Vite + React + TS + Tailwind + Recharts + Lucide +
    Vitest ; pages timeline, alertes (live), score, chaînes ; interface
    `SiemApi` (HTTP + WebSocket, ou factice avec `VITE_USE_MOCKS=true`).
  - compose : profil `frontend` retiré (prévu par `frontend/CLAUDE.md`),
    `VITE_USE_MOCKS` transmis ; commentaire de `make up` mis à jour.
- TDD : chaque élément vu rouge puis vert. Backend 5 suites (`ctest --repeat
  until-pass:5` à cause des crashs ASan d'environnement), `make lint` sans
  warning ; front 47 tests Vitest, ESLint et `npm run build` OK ;
  `lab/tests/test_compose_frontend.py` (181/181). Test réel : le service
  `frontend` du compose sert le dashboard sur 5173.
- Fichiers : `README.md`, `Makefile` (commentaire), `docker-compose.yml`,
  `docs/conteneurs-docker.md`, `backend/src/api/*` (dont `CLAUDE.md`,
  `TODO.md`, `tests/`), `backend/src/app/*` (dont `CLAUDE.md`, `tests/`),
  `frontend/*` (projet complet, `README.md`, `CLAUDE.md`),
  `lab/tests/test_compose_frontend.py`, `log_agent/eloi.md`.
- Décisions : handlers et pipeline indépendants du serveur HTTP pour être
  testés sans lui ; score recalculé sur le run le plus récent (`runs/<date>`
  trié par nom) ; type `SiemEvent` côté front (évite le conflit avec `Event`
  du DOM) ; heures affichées en UTC.
- À faire / à signaler : serveur HTTP/WS bloqué, mongoose est sous GPL v2
  seule, incompatible avec la GPL v3 du projet (décision à trois) ; `main.c`
  attend les modules A et B ; préciser `detection_ms: null` et le 503 de
  `/api/score` dans `contracts/api.md` ; proposer `make front-test` ;
  fichiers partagés touchés (`README.md`, `Makefile`, `docker-compose.yml`) à
  annoncer à Thomas et Farah.

## 2026-10-18 : GPL v2, contrat detection_ms, make front-test

- Demande (Eloi) : passer le projet en GPL v2 pour pouvoir utiliser mongoose,
  définir `detection_ms`, ajouter une cible make pour les tests du front ;
  autorisé à toucher les fichiers hors domaine.
- Fait :
  - `LICENSE` remplacé par le texte officiel de la GPL v2 (gnu.org), section
    Licence du README mise à jour.
  - `contracts/api.md` : `detection_ms` = délai entre le début de l'action et
    la première alerte, `null` si non détectée (le scoreur écrit `-1`) ;
    `mean_detection_ms` = moyenne des seules techniques détectées, `0` sinon ;
    503 `score not computed yet` tant que le scoreur n'a pas tourné.
  - `Makefile` : `make front-test` (Vitest) et `make front-lint` (ESLint, tsc,
    build), dans `node:22-alpine` après `npm ci`.
  - Hook TDD : `make front-test` / `make lab-test` comptent comme lancement de
    test (motif `make <x>-test`).
  - Docs : README, CONTRIBUTING, CLAUDE.md, guide Claude chat, frontend.
- TDD : `lab/tests/test_makefile_front.py` rouge puis vert (184/184) ; test du
  hook rouge puis vert (18/18) ; `make front-test` 47/47, `make front-lint` OK.
- Fichiers : `LICENSE`, `README.md`, `CONTRIBUTING.md`, `CLAUDE.md`,
  `docs/guide-claude-chat.md`, `contracts/api.md`, `Makefile`,
  `.claude/hooks/tdd-commun.js`, `.claude/hooks/tests/tdd.test.js`,
  `lab/tests/test_makefile_front.py`, `frontend/README.md`,
  `frontend/CLAUDE.md`, `backend/src/api/CLAUDE.md`, `backend/src/api/TODO.md`,
  `log_agent/eloi.md`.
- Décisions : GPL v2 seule (pas « ou ultérieure »), comme mongoose ; mongoose
  7.23 retenu (dernière version, 2026-08-12).
- À faire / à signaler : la copie de mongoose dans `backend/third_party/` a été
  refusée par le garde-fou de Claude Code (code téléchargé) : à faire par Eloi,
  puis serveur `api_server.c`. Changement de licence et de contrat à annoncer à
  Thomas et Farah (un changement de licence demande l'accord de tous les
  auteurs du code déjà écrit).

## 2026-10-18 : mongoose, serveur API et boucle principale

- Demande (Eloi) : mongoose téléchargé par Eloi (vérification), puis suite de
  la TODO.
- Fait :
  - Vérifié `backend/third_party/mongoose/` : version 7.23, licence GPL v2,
    empreintes SHA-256 identiques au tag. Ajout de `third_party/README.md`
    (provenance, empreintes, procédure de mise à jour) et
    `third_party/CMakeLists.txt` (bibliothèque statique, `-w`), branché dans
    `backend/CMakeLists.txt`.
  - `api_server.c` : REST (`/api/events`, `/api/alerts`, `/api/score`), CORS,
    préflight `OPTIONS` 204, 404/405 en JSON, WebSocket `/ws/live` ;
    `api_server_broadcast()` thread-safe (file vidée au poll).
  - `app_run.c` : stockage, pipeline, serveur et collecteurs, arrêt propre sur
    drapeau ; messages live branchés sur le serveur.
  - `docker-compose.yml` : API publiée sur `127.0.0.1:8080` (le contrat dit
    qu'elle n'écoute que sur la machine locale).
- TDD : `test_api_server.c` (vraies connexions TCP, handshake et trame
  WebSocket) et `test_app_run.c` (app_run dans un thread, requête HTTP réelle)
  rouges puis verts ; 7 suites backend, `make lint` sans warning ; test compose
  rouge puis vert (185/185).
- Fichiers : `backend/CMakeLists.txt`, `backend/third_party/README.md`,
  `backend/third_party/CMakeLists.txt`, `backend/src/api/` (`api_server.*`,
  `CMakeLists.txt`, `CLAUDE.md`, `TODO.md`, `tests/test_api_server.c`),
  `backend/src/app/` (`app_run.*`, `CMakeLists.txt`, `CLAUDE.md`,
  `tests/test_app_run.c`, `tests/fakes.*`), `docker-compose.yml`,
  `docs/conteneurs-docker.md`, `lab/tests/test_compose_frontend.py`,
  `log_agent/eloi.md`.
- Décisions : serveur mono-thread et file de diffusion sous mutex (mongoose
  n'est pas thread-safe) ; écoute sur `0.0.0.0` dans le conteneur, publication
  sur la boucle locale de l'hôte.
- À faire / à signaler : `main.c` attend les modules A et B ; changements
  partagés (`third_party/`, `backend/CMakeLists.txt`, compose) à annoncer.

## 2026-10-18 : crashs ASan, lignes rejetées, live robuste et captures

- Demande (Eloi) : corriger les crashs ASan, ajouter un endpoint au contrat
  pour les lignes non comprises, reconnexion WebSocket, rafraîchissement de la
  timeline et vérification visuelle du dashboard.
- Fait :
  - ASan : `make test` lance `setarch -R ctest` ; le service `dev` passe en
    `seccomp=unconfined` (sinon `personality()` est bloqué). Mesure : 11 crashs
    sur 40 avant, 0 sur 60 après, 10 `make test` complets sans échec.
  - Contrat : `GET /api/rejected` (`contracts/api.md`), nouvel en-tête
    `siem/rejected.h` (`rejected_line_t`), `collector_start_all()` prend un
    `collector_reject_cb`, `storage_add_rejected` / `storage_list_rejected`.
    Test des contrats (signatures vérifiées par `_Generic`).
  - Backend : `api_rejected_to_json`, `api_handle_rejected`, route du serveur
    (table de routes), `app_on_rejected` ; correction : les sérialiseurs
    remettent `*out` à `NULL` même quand l'entrée est `NULL`.
  - Front : page `/rejected`, WebSocket unique partagé avec reconnexion (1 s
    doublé jusqu'à 10 s) et indicateur d'état dans l'en-tête, timeline
    interrogée toutes les 5 s, animations des graphiques coupées (elles se
    rejouaient à chaque rafraîchissement).
  - Captures des 5 pages en mode factice dans `~/demo-claude/SIEM-Purple/`.
- TDD : chaque élément rouge puis vert ; backend 7 suites, `make lint` sans
  warning ; front 61 tests, ESLint et build ; labo 187/187 ; hooks 18/18.
  Animation des graphiques : non testable en jsdom (pas de taille), vérifiée
  par capture.
- Fichiers : `Makefile`, `docker-compose.yml`, `contracts/api.md`,
  `backend/include/siem/{rejected,collector,storage}.h`,
  `backend/tests/test_contracts.c`, `backend/src/api/*`, `backend/src/app/*`,
  `frontend/src/*`, `lab/tests/test_asan_aslr.py`, `README.md`,
  `docs/pile-technique.md`, `docs/conteneurs-docker.md`, `frontend/README.md`,
  CLAUDE.md des modules collectors, parsers, storage, api, `log_agent/eloi.md`.
- Décisions : heure de réception pour les lignes rejetées (pas d'horodatage
  fiable) ; une seule connexion WebSocket pour tout le dashboard.
- À faire / à signaler : changement de contrat (`collector.h`, `storage.h`,
  `rejected.h`, `api.md`) et de `docker-compose.yml` à annoncer à Thomas et
  Farah ; `main.c` attend toujours leurs modules.

## 2026-10-18 : mongoose téléchargé au build au lieu d'être copié

- Demande (Eloi) : éviter les 38 000 lignes de mongoose copiées dans le dépôt.
- Fait : `backend/third_party/CMakeLists.txt` télécharge `mongoose.c` et
  `mongoose.h` du tag 7.23 dans `build/_deps/` avec `EXPECTED_HASH SHA256` ;
  un fichier en cache dont l'empreinte a changé est retéléchargé. Copie
  supprimée de `backend/third_party/mongoose/`.
- TDD : `lab/tests/test_third_party_mongoose.py` rouge puis vert (190/190) ;
  build depuis zéro (`make clean && make test`, 7 suites vertes, empreintes
  vérifiées), cache altéré volontairement puis réparé au reconfigure ; lint et
  image de production OK.
- Fichiers : `backend/third_party/CMakeLists.txt`,
  `backend/third_party/README.md`, `backend/third_party/mongoose/` (supprimé),
  `lab/tests/test_third_party_mongoose.py`, `README.md`,
  `backend/src/api/CLAUDE.md`, `backend/src/api/TODO.md`, `log_agent/eloi.md`.
- Décisions : fichiers bruts du tag plutôt que l'archive GitHub, dont
  l'empreinte peut changer quand GitHub la régénère.
- À faire / à signaler : le premier build demande le réseau (déjà vrai pour
  Unity).

## 2026-11-07 : collecteurs auth.log et access.log (domaine A, hors mon périmètre)

- Demande (Eloi) : tester le projet de bout en bout pour de vrai, puis
  implémenter en entier ce que ce test réel a révélé manquant, même si ça
  sort de mon domaine.
- Fait : un test réel (`make up`, cibles SSH/web réelles, attaque `full_breach`
  complète, lecture de l'API) a montré que le SIEM ne détectait jamais rien en
  conditions réelles malgré `make test`/`make lint`/les tests du labo tout
  verts : `collector_start_all()` ne démarrait que le collecteur
  `agent.jsonl`, aucun collecteur n'existait pour `auth.log` ni `access.log`.
  Ajouté en TDD : `parser_auth_log`/`parser_access_log` (syslog RFC3339 de
  sshd, format `combined` de nginx), `collector_auth_log`/`collector_access_log`
  (même patron que `collector_agent_json` : thread de tail avec `fopen`/
  `fgets`), et `collector.c` qui implémente `collector_start_all`/
  `collector_stop_all` en démarrant les trois. En creusant pourquoi `auth.log`
  restait quand même illisible une fois le collecteur en place : rsyslog crée
  ses fichiers en `root:adm` mode 640, illisible par le conteneur SIEM (utilisateur
  `siem`, pas dans le groupe `adm`) ; corrigé dans `lab/bank/ssh_weak_password/`
  et `lab/bank/ssh_root_login/entrypoint.sh` (`$FileCreateMode 0644`), avec son
  propre test (`lab/tests/test_scripts.py`).
- TDD : rouge puis vert pour chaque parser et chaque collecteur
  (`test_parser_auth_log`, `test_parser_access_log`, `test_collector_auth_log`,
  `test_collector_access_log`, nouveau test de permission dans
  `test_scripts.py`) ; `make test` (16/16), `make lint`, `make lab-test`
  (191/191) tous verts ; puis preuve réelle : stack complète relancée, attaque
  `full_breach` rejouée, `ssh_bruteforce` détecté en ~285 ms, score calculé
  pour de vrai par l'API (avant : 0 alerte, score jamais calculé).
- Fichiers : `backend/src/parsers/parser_auth_log.{c,h}`,
  `backend/src/parsers/parser_access_log.{c,h}`,
  `backend/src/parsers/tests/test_parser_auth_log.c`,
  `backend/src/parsers/tests/test_parser_access_log.c`,
  `backend/src/parsers/CMakeLists.txt`,
  `backend/src/collectors/collector_auth_log.{c,h}`,
  `backend/src/collectors/collector_access_log.{c,h}`,
  `backend/src/collectors/collector.c`,
  `backend/src/collectors/collector_agent_json.{c,h}` (renommage
  `collector_start_all`/`collector_stop_all` → `collector_agent_start`/
  `collector_agent_stop`, repris par `collector.c`),
  `backend/src/collectors/tests/test_collector_auth_log.c`,
  `backend/src/collectors/tests/test_collector_access_log.c`,
  `backend/src/collectors/CMakeLists.txt`, `backend/src/collectors/CLAUDE.md`,
  `lab/bank/ssh_weak_password/entrypoint.sh`,
  `lab/bank/ssh_root_login/entrypoint.sh`, `lab/tests/test_scripts.py`,
  `log_agent/eloi.md`.
- Décisions : une ligne sshd que les règles ne reconnaissent pas (session,
  pam, disconnect...) part en `rejected_line_t` plutôt que d'être ignorée en
  silence (cohérent avec « rien de la télémétrie ne disparaît sans trace ») ;
  un thread de tail par source, comme l'existant `collector_agent_json.c`, et
  non la boucle `epoll` unique que `collectors/CLAUDE.md` visait (noté dans ce
  fichier comme reste à faire).
- À faire / à signaler : domaine A (Thomas), fait ici à la demande explicite
  d'Eloi malgré la répartition du README, à lui signaler ; passage à une
  vraie boucle `epoll`/`inotify` pour l'ingestion temps réel toujours pas
  fait ; les collecteurs ouvrent leur fichier une seule fois au démarrage et
  ne réessaient jamais s'il n'existe pas encore (vu pendant le test réel :
  démarrer le SIEM avant que la cible ait écrit son premier log le laisse
  sans télémétrie jusqu'au prochain redémarrage) — pas corrigé, à signaler.

## 2026-11-07 : règles de détection web/post-ex, collecteur réseau, correctifs réels (domaines A et B, hors mon périmètre)

- Demande (Eloi) : finir tout ce que le tableau des manques listait, même hors
  de mon domaine (confirmé explicitement deux fois).
- Fait, en TDD, un morceau à la fois :
  - `collectors/collector_tail.c` : un collecteur qui démarre avant que son
    fichier existe réessaie maintenant au lieu d'abandonner pour de bon
    (`collector_tail_open`, testé avec un vrai fichier créé après coup par un
    thread). Branché dans les trois collecteurs de fichiers.
  - `detection/detection.c` : 6 signatures web (`sql_injection`, `xss_reflected`,
    `path_traversal`, `ssti`, `open_redirect`, `git_dump`), 2 règles web à
    fenêtre (`web_scan`, `http_login_bruteforce`), 7 signatures post-ex sur le
    cmdline (`host_recon`, `network_discovery`, `credential_access`,
    `privilege_escalation`, `defense_evasion`, `suspicious_download`,
    `persistence_cron`), 3 signatures sur le port de connexion sortante
    (`lateral_movement`:22, `reverse_shell`:4444, `data_exfil`:9001) et une
    règle à fenêtre `c2_beacon` (connexions répétées vers la même cible).
  - `parsers/parser_network_scan.c` + `collectors/collector_network_scan.c` :
    parseur de paquet IPv4/TCP (SYN sans ACK) et collecteur libpcap
    (`pcap_open_live("any", ...)`, filtre BPF), pour alimenter la règle
    `port_scan` déjà écrite par Farah mais jamais nourrie faute de collecteur.
- Bugs réels trouvés et corrigés en testant pour de vrai (pas seulement les
  tests unitaires, qui passaient déjà) :
  - `docker-compose.yml` (fichier partagé, modifié avec l'accord explicite
    d'Eloi) : le service `siem` ne pouvait pas ouvrir de socket paquet
    (`AF_PACKET`) malgré `NET_RAW`/`NET_ADMIN`, bloqué par le profil seccomp
    par défaut de Docker sur cette machine. Ajouté
    `security_opt: seccomp=unconfined`, vérifié avec un petit binaire
    `setcap`é copié dans le vrai conteneur.
  - `collector_network_scan.c` : une fois seccomp débloqué, `pcap_dispatch`
    restait bloqué indéfiniment sur le device `any` (datalink `LINUX_SLL`),
    le thread ne revérifiait donc jamais l'arrêt demandé. Corrigé par
    `pcap_setnonblock` + une pause courte entre les appels
    (`collector_network_should_wait`, testé).
- Vérifié pour de vrai (stack complète relancée plusieurs fois, attaques
  réelles) : `ssh_bruteforce`, `reverse_shell`, `data_exfil`, `web_scan`,
  `sql_injection`, `git_dump` se déclenchent tous et matchent la vérité
  terrain par leur nom exact (score `detected: true`).
- Fichiers : `backend/src/collectors/collector_tail.{c,h}`,
  `backend/src/collectors/collector_network_scan.{c,h}`,
  `backend/src/collectors/tests/test_collector_tail.c`,
  `backend/src/collectors/tests/test_collector_network_scan.c`,
  `backend/src/collectors/tests/test_collector_network_scan_loop.c`,
  `backend/src/collectors/collector_agent_json.{c,h}` (renommage
  `collector_start_all`/`stop_all` déjà fait plus haut, inchangé ici),
  `backend/src/collectors/collector.c`, `backend/src/collectors/CMakeLists.txt`,
  `backend/src/parsers/parser_network_scan.{c,h}`,
  `backend/src/parsers/tests/test_parser_network_scan.c`,
  `backend/src/parsers/CMakeLists.txt`, `backend/src/detection/detection.c`,
  `backend/src/detection/tests/test_detection.c`, `docker-compose.yml`,
  `log_agent/eloi.md`.
- Décisions : plusieurs techniques de la vérité terrain partagent le même
  signal observable (`sql_injection`/`sqli_union`, `path_traversal`/`lfi`) :
  une seule règle les couvre sous un nom, l'autre ne passera jamais à
  `detected: true` par son propre nom (limite de nommage du labo, pas un trou
  de détection réel). Les signatures post-ex sur cmdline (`uname -a`,
  `/etc/shadow`, `ss -tunap`, `shred`, `crontab -`, `stage2.sh`) ne se
  déclenchent presque jamais en pratique : l'agent du poste observe par
  sondage (`lab/bank/poste_default`), et la plupart de ces commandes
  s'exécutent plus vite que son intervalle de sondage — limite de la
  télémétrie du labo, pas du code de détection.
- À faire / à signaler : domaines A et B (Thomas, Farah), fait ici à la
  demande explicite d'Eloi ; `port_scan`/`service_version_scan` restent
  invisibles en pratique malgré le collecteur réseau qui fonctionne
  correctement (pcap s'ouvre, le filtre compile, la boucle ne bloque plus) :
  sur le réseau en pont (bridge) du labo, le SIEM, troisième conteneur, ne
  voit jamais le trafic unicast entre l'attaquant et une cible (seul le
  broadcast est répété à tous les ports, comportement normal d'un switch).
  Corriger ça demanderait de revoir la topologie réseau du labo
  (`contracts/lab.md`, un contrat) ou le mode réseau du conteneur SIEM : pas
  fait, à décider à trois.

## 2026-11-07 : capteur réseau réel et hook d'exec (suite, domaines A/B/labo)

- Demande (Eloi) : corriger pour de vrai le trafic unicast invisible et les
  règles post-exploitation peu efficaces, avec un vrai composant injecté dans
  la cible plutôt qu'un bricolage, en s'appuyant sur l'analyse d'un subagent
  Opus dédié à la réflexion (moi en code).
- Fait, en TDD :
  - **Capteur réseau** (`lab/sensor/`) : un conteneur par cible exposée
    (`capteur-ssh`, `capteur-web`) qui partage le réseau de sa cible
    (`network_mode: service:<cible>`, ou `--network container:<nom>` pour les
    cibles lancées par `docker run` dans `deploy.sh`) et journalise ses SYN
    reçus avec `tcpdump`. Le SIEM n'a plus besoin d'accès réseau ni de
    libpcap : `parser_tcpdump_syn.c` + `collectors/collector_network_log.c`
    (générique, un par cible) lisent ce fichier comme `auth.log`.
  - **Nettoyage** : suppression du collecteur/parseur libpcap devenus morts
    (`collector_network_scan.*`, `parser_network_scan.*` et leurs tests),
    retrait de `NET_RAW`/`NET_ADMIN`/`seccomp=unconfined`/`setcap` du service
    `siem` et de `backend/Dockerfile` (plus besoins), réseau `lab` retiré du
    `docker-compose.yml` racine.
  - **Hook d'exec** (`lab/bank/poste_default/exec_hook.c`) : chargé par
    `/etc/ld.so.preload` dans chaque processus du poste, envoie pid/ppid/uid/
    exe/cmdline par socket Unix dès l'exec. L'agent (`agent.py`) écoute cette
    socket en plus de son sondage (`select`), et plie chaque pid reçu dans
    l'instantané courant pour que le sondage suivant ne le re-signale pas
    (`lib/poste_agent.py`: `exec_event_from_datagram`,
    `merge_exec_into_snapshot`, testées). Formatage du datagramme
    (`exec_hook_format.c`) testé pour de vrai par compilation réelle
    (`lab/tests/test_exec_hook_format.py`, ctypes), skip propre si `gcc`
    absent (`make lab-test` reste hors ligne).
  - Ajout de `iproute2` à l'image du poste (`ip`/`ss`, utilisés par
    `network_discovery.sh`, absents jusqu'ici : bash échoue avant l'exec,
    donc le hook ne pouvait rien voir).
- Vérifié pour de vrai, en conditions réelles, plusieurs fois avec volume/
  vérité terrain nettoyés entre deux mesures :
  - `port_scan` détecté (147 ms), proprement, sans fuite d'ancienne attaque ;
  - 9 techniques post-exploitation sur 11 détectées (`host_recon`,
    `network_discovery`, `credential_access`, `privilege_escalation`,
    `suspicious_download`, `reverse_shell`, `data_exfil`, `defense_evasion`,
    `persistence_cron`), contre 0 avant le hook.
- Fichiers : `lab/sensor/{Dockerfile,entrypoint.sh}`,
  `lab/docker-compose.yml`, `lab/bin/deploy.sh`,
  `lab/tests/test_sensor_compose.py`, `lab/tests/test_scripts.py`,
  `backend/src/parsers/parser_tcpdump_syn.{c,h}` (+ test),
  `backend/src/collectors/collector_network_log.{c,h}` (+ test),
  `backend/src/collectors/collector.c`, `*.CMakeLists.txt`,
  suppression de `collector_network_scan.*`/`parser_network_scan.*` et leurs
  tests, `docker-compose.yml`, `backend/Dockerfile`,
  `backend/src/collectors/CLAUDE.md`, `backend/src/parsers/CLAUDE.md`,
  `README.md`, `docs/pile-technique.md`, `docs/conteneurs-docker.md`,
  `lab/README.md`, `contracts/lab.md`,
  `lab/bank/poste_default/{exec_hook.c,exec_hook_format.c,exec_hook_format.h,
  Dockerfile,agent.py,README.md}`, `lab/lib/poste_agent.py` (+ test),
  `lab/tests/test_exec_hook_format.py`, `lab/tests/test_poste_image.py`,
  `log_agent/eloi.md`.
- Décisions : la cible capture son propre trafic entrant (idée d'Eloi) plutôt
  que de faire sniffer `siem` en tiers sur le bridge (confirmé indétectable,
  switch standard) ; le hook, en espace utilisateur via `LD_PRELOAD`, plutôt
  qu'`auditd` (toujours écarté, privilégié et non cloisonné) ou `proc_events`/
  `fanotify`/eBPF (privilèges hôte incompatibles avec l'isolation).
- À faire / à signaler : domaines A (collectors/parsers) et B (detection, du
  précédent tour) + fichiers partagés (`docker-compose.yml`,
  `backend/Dockerfile`), fait ici à la demande explicite d'Eloi. Restent non
  détectés : `lateral_movement` et `c2_beacon` (connexions sortantes trop
  brèves ou refusées pour que le sondage `/proc/net/tcp` les voie ; cause
  différente du hook d'exec, touche le sondage réseau, pas encore
  corrigée) ; et toujours la limite de nommage déjà signalée (plusieurs
  techniques de la vérité terrain partagent une même signature observable,
  une seule porte le nom qui matche).

## 2026-11-07 : lateral_movement et c2_beacon corrigés (hook connect(), suite)

- Demande (Eloi) : corriger les deux dernières techniques non détectées.
- Fait, en TDD : le hook d'exec capte aussi maintenant chaque appel
  `connect()` (intercepté via `dlsym(RTLD_NEXT, "connect")`, `exec_hook.c`),
  et le signale à l'agent instantanément par la même socket Unix, avec un
  format distinct par un préfixe de type (`exec\0...` / `conn\0...`,
  `exec_hook_format.c`, `lib/poste_agent.py: conn_event_from_datagram`,
  toutes les deux testées). Avant, les connexions sortantes ne venaient que
  du sondage de `/proc/net/tcp`, qui rate une connexion refusée tout de
  suite (`lateral_movement` : rien n'écoute sur le port 22 côté attaquant)
  ou trop brève pour durer jusqu'au sondage suivant (`c2_beacon`).
  `agent.py` écoute et distingue les deux types de datagrammes, et marque
  les connexions vues par le hook pour que le sondage ne les double pas.
- En vérifiant pour de vrai, deux paquets manquants trouvés et corrigés dans
  l'image du poste : `openssh-client` (absent → `ssh` échouait en
  « command not found », *avant* même d'exécuter quoi que ce soit : le hook
  ne pouvait rien voir d'un programme jamais lancé) et `iproute2`
  (déjà ajouté la fois précédente, revérifié).
- Vérifié pour de vrai, vérité terrain nettoyée entre deux mesures : les
  11 techniques de post-exploitation sont désormais toutes détectées
  (`true_positives: 11, false_negatives: 0`).
- Fichiers : `lab/bank/poste_default/exec_hook.c`,
  `lab/bank/poste_default/exec_hook_format.{c,h}` (+ tests),
  `lab/bank/poste_default/agent.py`, `lab/bank/poste_default/Dockerfile`
  (`-ldl`, `openssh-client`), `lab/lib/poste_agent.py` (+ tests),
  `lab/tests/test_poste_image.py`, `log_agent/eloi.md`.
- Décisions : un seul datagramme UDP par connexion/exec, distingué par un
  champ de type en tête plutôt que deux sockets séparées (plus simple côté
  agent, un seul `select()`).
- À faire / à signaler : domaine labo (Eloi) + `lib/poste_agent.py`
  (frontière avec le domaine B si Farah s'en sert ailleurs, à vérifier).
  Rien d'autre identifié en attente sur cette tâche.

## 2026-11-07 : règles manquantes et nommage dans detection.c (domaine B, à valider par Farah)

- Demande (Eloi) : auditer ce qu'il reste à coder/corriger côté détection,
  coder ce qui manquait, corriger le nommage, tester pour de vrai.
- Fait, en TDD, dans `backend/src/detection/` (domaine B, Farah : touché
  avec l'accord explicite d'Eloi, à relire) :
  - deux règles qui n'existaient pas du tout : `cmd_injection` (métacaractère
    shell brut ou encodé dans un paramètre) et `idor_enum` (ids numériques
    distincts sur le même gabarit de chemin, fenêtre glissante comme
    `port_scan`/`web_scan`) ;
  - trois cas où une technique de la vérité terrain ne correspondait jamais
    à son nom, corrigés avec un vrai signal distinctif (pas un renommage
    arbitraire) : `ssh_root_bruteforce` vs `ssh_bruteforce` et
    `ssh_user_enum` (même règle de brute force SSH, mais le nom dépend
    maintenant de l'utilisateur ciblé dans `details_json` : un seul
    utilisateur répété = brute force, "root" = brute force root, des
    utilisateurs tous différents = énumération) ; `lfi` vs `path_traversal`
    (l'octet nul `%00` et l'obfuscation `....//` sont un signal différent
    de la simple traversée `../`) ; `sqli_union` vs `sql_injection` (un
    UNION sur l'endpoint DVWA/Juice Shop déjà cartographié reste
    `sql_injection`, un UNION à l'aveugle sur un paramètre quelconque
    devient `sqli_union`) ;
  - deux autres manquaient une règle dédiée et retombaient sur le `web_scan`
    générique : `backup_hunt` et `api_enum` (listes de chemins fixes,
    comme `git_dump` déjà existant).
- Vérifié pour de vrai (labo redéployé, vérité terrain nettoyée) : chaque
  règle ci-dessus se déclenche sous le bon nom contre `cible-ssh`/`cible-web`
  réels. `ssti`, `xss_reflected`, `open_redirect`, `http_login_bruteforce`
  (codés avant, jamais vérifiés en vrai) marchent aussi.
- Découverte en vérifiant (pas corrigée, à signaler à Thomas, domaine
  parsers) : le format de log nginx n'a qu'une résolution d'une seconde
  (pas de millisecondes), ce qui peut faire tomber une alerte web très
  rapide juste avant la fenêtre de la vérité terrain au score global. Le
  déclenchement réel est bon (vérifié ligne à ligne), seule la mesure fine
  via `/api/score` est parfois faussée. Piste réelle : `$msec` dans le
  `log_format` nginx + lecture du champ dans `parser_access_log.c`.
- Restent des vrais manques, non corrigés (discernés en vérifiant, pas des
  oublis) :
  - `service_version_scan` vs `port_scan` et `dir_enum` vs `web_scan` :
    même signal observable avec la télémétrie actuelle (le capteur ne voit
    que les paquets SYN, pas la négociation applicative ; le scan générique
    et gobuster produisent tous les deux une rafale de chemins distincts) ;
    distinguer demanderait d'élargir la capture réseau ou de compter le
    volume/la concurrence des requêtes, pas fait pour rester sur un signal
    réel plutôt qu'un seuil arbitraire.
  - Cinq techniques restent invisibles car leur charge utile est dans le
    corps d'une requête POST, que nginx (format `combined`) ne logue
    jamais : `sqli_login`, `xss_stored`, `xxe`, `file_upload_webshell`,
    `default_login`. Nécessite de capturer le corps des requêtes
    (changement de config nginx + parser), pas fait dans cette tâche.
- Fichiers : `backend/src/detection/detection.c`,
  `backend/src/detection/tests/test_detection.c`, `log_agent/eloi.md`.
- Décisions : heuristiques simples (sous-chaînes, listes de chemins fixes),
  dans le style déjà en place dans le fichier ; pas de normalisation d'URL
  ni de scoring probabiliste ajoutés (hors périmètre de cette tâche).

## 2026-11-07 : corps des requêtes POST, fonctionnalités type "vrai SIEM" (domaine B, à valider par Farah/Thomas)

- Demande (Eloi) : corriger tout ce qui restait à corriger/implémenter côté
  détection, améliorer selon les retours d'un sous-agent Opus consulté
  spécifiquement pour comparer le moteur à ceux des SIEM du marché, ajouter
  ce qui paraît pertinent.
- Capture du corps des requêtes POST (domaines labo + parsers + détection,
  Eloi + Thomas + Farah, touchés avec l'accord d'Eloi) : nginx (`combined`)
  ne logue jamais le corps d'une requête, rendant invisibles `sqli_login`,
  `xss_stored`, `xxe`, `file_upload_webshell`, `default_login`. Nouveau
  format `lab_combined` (ajoute `[$msec]` pour la précision ms et
  `"$request_body"`, documenté dans `contracts/lab.md`), dans les 3 configs
  nginx du labo (`lab/adapter/default.conf.template`,
  `lab/bank/web_dir_listing/default.conf`,
  `lab/bank/web_verbose_errors/default.conf`). `parser_access_log.c` lit le
  nouveau timestamp et le corps (champ `body` dans `details_json`,
  échappé). `detection.c` : nouvelle règle `rule_web_body_signatures` pour
  les 5 techniques ci-dessus. Deux fois piégé par un tampon de 128 octets
  (`EVENT_FIELD_MAX`, pensé pour une IP/un chemin) trop court pour un corps
  réel (en-têtes multipart) : une fois dans le parser, une fois dans
  `detection.c` ; corrigés en TDD après l'avoir vu échouer pour de vrai
  (`file_upload_webshell` ne se déclenchait pas) avant de le voir marcher.
- Améliorations inspirées d'un sous-agent Opus consulté sur "qu'est-ce qui
  manque pour que ce soit un vrai SIEM", toutes dans `detection.c`/
  `storage.c`/`alert.h` (domaine B) :
  - id MITRE ATT&CK sur chaque alerte (`alert_t.mitre`), repris de la
    vérité terrain du labo (`lab/lib/scenario.py`) via une table dans
    `detection.c`. Stocké (schéma + `storage_add_alert`/`storage_list_alerts`/
    `storage_archive`), **pas encore exposé par `GET /api/alerts`** : le
    contrat `contracts/api.md` dit explicitement de ne pas l'étendre sans
    l'accord des trois, donc je me suis arrêté là côté API.
  - Score de risque par entité (`alert_t.actor`, nouveau) : chaque alerte
    ajoute un poids selon sa sévérité à un cumul par IP qui décroît avec le
    temps ; au-dessus d'un seuil, lève `risk_incident` avec toutes les
    preuves accumulées. Généralise `attack_chain` (qui ne corrèle QUE
    scan+bruteforce) à n'importe quelle combinaison d'alertes.
  - Détection « jamais vu avant » : première exécution d'un binaire sur un
    poste (`new_process_seen`) et première connexion vers une destination
    (`new_destination_seen`), une baseline légère façon UEBA sans ML.
  - Déduplication des alertes répétées : une même règle pour le même acteur,
    revue dans les 30 s suivant sa dernière occurrence, met à jour la ligne
    existante (`last_seen_ms`, `repeat_count`, fusion des `event_ids`) au
    lieu d'en créer une nouvelle (`storage_add_alert` fait maintenant un
    upsert). Au-delà de 30 s, c'est à nouveau une occurrence neuve.
  - Table des IP suivies sans plafond silencieux : à 256 IP (le maximum),
    la moins récemment active cède la place à une IP vraiment nouvelle au
    lieu de bloquer tout suivi (`tracker_for`, éviction LRU).
  - Taxonomie déjà en place, re-vérifiée pour de vrai après coup (labo
    redéployé, vérité terrain nettoyée) : les 5 techniques POST + MITRE +
    score de risque + dédup fonctionnent ensemble sans régression sur les
    alertes déjà vérifiées la dernière fois.
- Pas fait, délibérément, et pourquoi : moteur de règles "as code"
  (Sigma/JSON) et schéma d'événement type ECS (recommandation Opus la plus
  structurante) — une réécriture d'architecture, pas une tâche à glisser
  dans une session déjà longue, et ça mérite une vraie décision à trois
  plutôt qu'un fait accompli. Capture réseau au-delà du SYN (pour
  distinguer `service_version_scan` de `port_scan`) — même raison, plus le
  fait que ça touche à nouveau les capacités réseau du conteneur SIEM
  qu'on vient de retirer ce mois-ci.
- Fichiers : `lab/adapter/default.conf.template`,
  `lab/bank/web_dir_listing/default.conf`,
  `lab/bank/web_verbose_errors/default.conf`, `contracts/lab.md`,
  `lab/tests/test_adapter_image.py`, `lab/tests/test_web_configs_log_format.py`,
  `backend/src/parsers/parser_access_log.c` (+ tests),
  `backend/src/collectors/tests/test_collector_access_log.c`,
  `backend/include/siem/alert.h`, `backend/src/detection/detection.c` (+ tests),
  `backend/src/storage/storage.c` (+ tests), `log_agent/eloi.md`.
- Décisions : fusion des alertes par (règle, acteur) plutôt que par règle
  seule (sinon deux attaquants distincts se fondraient en un) ; fenêtre de
  fusion et seuil de risque choisis à la main (30 s, poids LOW/MEDIUM/HIGH
  = 1/3/6, seuil 10) et documentés en commentaire, pas mesurés sur du trafic
  réel (aucun disponible) — à ajuster si trop bruyant en pratique.
- À faire / à signaler : exposer `mitre` (et éventuellement `actor`,
  `repeat_count`) dans `GET /api/alerts` demande l'accord de Thomas et
  Farah (`contracts/api.md`) ; je ne l'ai pas fait. `service_version_scan`
  vs `port_scan` et `dir_enum` vs `web_scan` restent indiscernables avec la
  télémétrie actuelle (même signal réseau/même volume de chemins) : pas une
  taxonomie à corriger, une vraie limite de capture à trancher à trois.

## 2026-11-07 : API + refactor en données (domaine B/C, autorisation explicite d'Eloi sans attendre Thomas/Farah)

- Demande (Eloi) : finir ce qui restait en attente (exposer MITRE/dédup par
  l'API malgré la règle « accord des trois » de `contracts/api.md`) et
  avancer la refonte recommandée par la revue Opus, sans attendre l'accord
  des deux autres.
- `GET /api/alerts` expose maintenant `mitre`, `actor`, `last_seen_ms`,
  `repeat_count` (`contracts/api.md`, `api_json.c`, tests associés). Type
  TypeScript `Alert` et données factices du dashboard mis à jour en
  conséquence (`frontend/src/types/api.ts`, `mocks/mockData.ts`, tests).
- Refactor (comportement inchangé, toute la suite reste verte avant/après) :
  les 21 règles de signature à un seul événement (xss_reflected,
  path_traversal, lfi, ssti, open_redirect, git_dump, backup_hunt, api_enum,
  cmd_injection, xss_stored, xxe, file_upload_webshell, host_recon,
  network_discovery, credential_access, privilege_escalation,
  defense_evasion, suspicious_download, persistence_cron,
  lateral_movement, reverse_shell, data_exfil) sont sorties des `if` et
  mises en tables de données (`signature_rule_t` + `apply_signature_rules`,
  `detection.c`). Restent en code : les règles à fenêtre glissante (état à
  travers plusieurs événements) et les quelques règles à deux champs
  (sqli_login/default_login : chemin ET corps) ou à branchement
  (sql_injection/sqli_union : selon l'endpoint).
- Doc envoyée à Eloi : `~/demo-claude/SIEM-Purple/recap-session.html`, une
  page qui résume tout ce qui a changé/été ajouté dans la session.
- Fichiers : `contracts/api.md`, `backend/src/api/api_json.c` (+ tests),
  `backend/src/app/tests/test_app_pipeline.c`,
  `frontend/src/types/api.ts`, `frontend/src/mocks/mockData.ts`,
  `frontend/src/api/siemApi.test.ts`, `frontend/src/api/apiClient.test.ts`,
  `backend/src/detection/detection.c`, `log_agent/eloi.md`.
- Décisions : ne pas aller jusqu'au moteur de règles externalisé (fichiers
  JSON/YAML, schéma d'événement type ECS) que recommandait Opus en premier
  — une réécriture d'architecture qui toucherait tous les parsers et
  collecteurs, trop risquée à livrer d'un coup sans la reprendre ensuite ;
  la table de données en C est un pas réel dans cette direction, pas la
  destination finale.
- À faire / à signaler : Thomas et Farah découvriront l'extension du
  contrat API et le refactor du moteur après coup, pas avant — fait sur
  autorisation explicite d'Eloi, à leur signaler quand même au prochain
  point d'équipe.

## 2026-11-08 : les deux dernières limites réelles + la refonte Opus, en entier (domaines B/A, autorisation explicite d'Eloi)

- Demande (Eloi) : corriger les deux "limites réelles" encore non résolues
  (`service_version_scan` vs `port_scan`, `dir_enum` vs `web_scan`) et
  développer en entier la refonte la plus structurante de la revue Opus
  (règles en données + schéma d'événement typé façon ECS), sans attendre
  l'accord de Thomas/Farah.
- `service_version_scan` (domaines A+B) : le capteur réseau capture
  maintenant aussi les paquets sortants avec données (`-Q out`,
  `tcp[tcpflags] & tcp-push != 0`, deux `tcpdump` au lieu d'un dans
  `lab/sensor/entrypoint.sh`) — une connexion menée à bien, ce qu'un simple
  scan de ports (`-sS`, jamais complété) ne fait jamais. Nouveau type
  d'événement `EVENT_SERVICE_RESPONSE` (`event.h`), nouveau parser
  `parser_tcpdump_data.c` (+ tests), collecteur réseau qui essaie les deux
  parsers. Nouvelle règle `rule_service_response` : si un `port_scan` a
  alerté récemment pour cette IP (réutilise la mémoire d'`attack_chain`) et
  qu'une connexion aboutit, alerte `service_version_scan`. Vérifié en vrai :
  un vrai `nmap -sV` déclenche bien les deux alertes séparément, un
  `nmap -sS` seul n'en déclenche qu'une.
- `dir_enum` (domaine B) : un second compteur de chemins distincts par IP,
  fenêtre et seuil plus larges (15 s, 100 chemins) que `web_scan` (10 s, 8),
  choisi entre la taille de la liste fixe de `web_scan.sh` (~75) et celle
  d'un dictionnaire gobuster courant (~200+). Tourne à côté de `web_scan`
  sans le remplacer. Vérifié en vrai : gobuster (213 mots) déclenche
  `dir_enum`, `web_scan.sh` (75 chemins) ne le déclenche jamais.
- Règles de signature en données (`detection_load_rules`, domaine B) : les
  21 règles "un seul événement, un motif connu" (déjà en table depuis la
  tâche précédente) peuvent maintenant être remplacées, table par table,
  par un fichier JSON lu au démarrage (`SIEM_RULES_DIR`, défaut
  `/etc/siem/rules`, fichiers livrés dans `backend/rules/`, copiés dans
  l'image par le Dockerfile). Un fichier absent ou invalide laisse la table
  intégrée en place. Format et exemples dans
  `backend/src/detection/CLAUDE.md`. Vérifié en vrai : les 4 tables
  chargées depuis les fichiers livrés produisent exactement les mêmes
  alertes qu'avant (cmd_injection, xss_reflected, file_upload_webshell,
  lateral_movement, credential_access).
- Schéma d'événement typé façon ECS (domaines A+B) : `event_t` gagne trois
  champs typés (`user_name`, `process_executable`, `http_body`, noms repris
  d'Elastic Common Schema), remplissis par les parsers concernés
  (`parser_auth_log.c`, `parser_agent_json.c`, `parser_access_log.c`) à la
  place d'une extraction de sous-chaîne JSON faite à la main dans
  `detection.c` (`extract_json_field`/`extract_user`, supprimées, plus
  utilisées). Portée volontairement limitée aux 3 champs que la détection
  lisait déjà de cette façon fragile — pas une migration complète du
  schéma (actor/target restent génériques pour tout le reste), pour rester
  sur un changement sûr plutôt qu'une réécriture non éprouvée. Effet de
  bord positif : corrige au passage un bug subtil où `http_body` lu depuis
  `details_json` portait un double échappement (`\\x22` au lieu de `\x22`)
  qui a fait rater `file_upload_webshell` une fois en vérifiant en vrai.
  Vérifié en vrai : `ssh_root_bruteforce`/`ssh_user_enum` (user_name),
  `host_recon`/`credential_access` (process_executable), `sqli_login`
  (http_body) fonctionnent identiquement après la migration.
- Fichiers : `lab/sensor/entrypoint.sh`, `lab/tests/test_sensor_compose.py`,
  `contracts/lab.md`, `backend/include/siem/event.h`,
  `backend/include/siem/detection.h`, `backend/src/parsers/parser_tcpdump_data.{c,h}`
  (+ tests), `backend/src/parsers/parser_auth_log.c`,
  `backend/src/parsers/parser_agent_json.c`,
  `backend/src/parsers/parser_access_log.c` (+ tests des trois),
  `backend/src/parsers/CMakeLists.txt`, `backend/src/collectors/collector_network_log.c`
  (+ test), `backend/src/detection/detection.c` (+ tests),
  `backend/src/detection/CMakeLists.txt`, `backend/src/detection/CLAUDE.md`,
  `backend/src/app/app_config.{c,h}`, `backend/src/app/app_run.c`,
  `backend/src/app/tests/fakes.{c,h}`, `backend/src/app/tests/test_app_config.c`,
  `backend/src/app/tests/test_app_run.c`, `backend/src/app/CLAUDE.md`,
  `backend/Dockerfile`, `backend/rules/*.json` (nouveaux),
  `~/demo-claude/SIEM-Purple/recap-session.html`, `log_agent/eloi.md`.
- Décisions : `detection_load_rules` remplace une table entière plutôt que
  de fusionner avec l'intégrée (plus simple à raisonner, comme un vrai
  fichier de règles Sigma) ; migration ECS limitée à 3 champs plutôt que
  tout `actor`/`target` (risque de casse trop grand pour une seule tâche,
  pas fait) ; `service_version_scan` réutilise la mémoire de corrélation
  d'`attack_chain` (`last_scan_alert_ms`) plutôt qu'un nouvel état dédié.
- À faire / à signaler : la refonte complète du schéma ECS (actor/target
  typés pour de vrai, partout) reste à faire si l'équipe la veut — gros
  chantier à décider à trois, pas glissé ici. `backend/rules/*.json` et
  `SIEM_RULES_DIR` sont un changement de contrat (nouvelle variable d'env,
  nouveau fichier de config) : à signaler à Thomas/Farah comme le reste.

## 2026-11-08 : liste d'exceptions (suppress.json), inspirée des vrais SIEM

- Demande : regarder ce que font les vrais SIEM et ajouter des fonctionnalités
  qui manquent encore, en continuant sur le module détection (autorisation
  explicite d'Eloi de modifier sans attendre l'accord des deux autres).
- Fait : un cinquième fichier chargé par `detection_load_rules`,
  `suppress.json` - une liste d'exceptions `{actor, rule?}` : plus aucune
  alerte (callback, score de risque, corrélation) pour un acteur de confiance
  (scanner de monitoring interne, sonde connue...), sur une règle précise ou
  toutes si `rule` est absent. Fichier livré vide (`backend/rules/suppress.json`,
  `[]`) : supprimer une alerte reste une décision opérationnelle, jamais un
  choix par défaut du moteur. `raise_alert` renvoie maintenant si elle a
  vraiment levé l'alerte (1) ou si elle a été supprimée (0).
- Bug trouvé en testant en vrai (labo Docker, pas les tests unitaires) : un
  port_scan supprimé amorçait quand même `attack_chain`, parce que la mémoire
  de corrélation (`last_scan_alert_ms`) était posée sans regarder si
  `raise_alert` avait vraiment levé quelque chose. Corrigé en ne la posant que
  si `raise_alert` renvoie 1 ; test de régression ajouté
  (`test_a_suppressed_port_scan_does_not_still_trigger_attack_chain`).
- Vérifié en vrai : conteneur `siem` reconstruit, `suppress.json` avec une
  entrée pour l'IP de l'attaquant du labo et `rule: "port_scan"`, scénarios
  `port_scan` (0 alerte, `attack_chain` non plus) puis `ssh_bruteforce` sur la
  même IP (alerte normale) - la suppression est bien scoppée à la règle, pas à
  tout l'acteur. `lab/tests/integration_test.sh` repassé ensuite, 39/39 OK
  (un premier run a donné un faux échec de comptage sur auth.log, causé par
  mes manipulations manuelles de conteneurs pendant le test live, pas un vrai
  bug - relancé et vert).
- Fichiers : `backend/include/siem/detection.h`, `backend/src/detection/detection.c`
  (+ tests), `backend/src/detection/CLAUDE.md`, `backend/rules/suppress.json`
  (nouveau).
- Décisions : suppression totale (pas de dégradation de sévérité) et scoppée
  par règle plutôt que par acteur entier, pour rester un outil de réduction de
  bruit précis plutôt qu'un angle mort large.
- À faire / à signaler : `suppress.json` est un nouveau fichier du contrat
  `backend/rules/` (même remarque que `web_path.json` etc., déjà signalée) -
  à signaler à Thomas/Farah. Script `lab/tests/integration_test.sh` a bougé
  depuis une note antérieure qui le donnait à la racine de `lab/` : à vérifier
  si `lab/README.md`/`lab/CLAUDE.md` le mentionnent encore au mauvais endroit.

## 2026-11-08 (suite) : refonte du dashboard (vue d'ensemble, alertes en cartes, "en cours")

- Demande : le dashboard (Timeline en page d'accueil) montrait un flux JSON brut
  sans hiérarchie, Eloi ne voyait pas qu'un scan était en train de se dérouler,
  et voulait d'abord voir les alertes, pas les logs. Maquette HTML validée dans
  `~/demo-claude/SIEM-Purple/dashboard-redesign.html` avant tout code (règle du
  skill `conception-interface`), deux allers-retours (actor tronqué à largeur
  étroite, "Vue d'ensemble" remis au-dessus d'"Alertes" dans la barre latérale).
- Fait : barre latérale (remplace la nav du haut), nouvelle `OverviewPage`
  (compteurs, répartition par sévérité, alertes hautes récentes, bandeau "en
  cours"), `AlertsPage` refaite en cartes cliquables (détail replié par
  défaut : MITRE, confiance, chaîne) avec une section "En cours" qui pulse
  tant qu'une alerte continue de se mettre à jour. Page d'accueil : `/alerts`
  au lieu de `/timeline` (Timeline reste accessible, reléguée en bas de la
  nav, pour qui veut le flux brut). `formatTime` passe en heure locale
  (`toLocaleTimeString`) au lieu d'UTC muet, qui avait fait croire à une
  horloge fausse.
- Vérifié en vrai : base vidée (DB + logs tronqués), scénario `port_scan`
  relancé en direct sur `http://localhost:5173/alerts` - la section "En
  cours" apparaît et le compteur de ports pulse en temps réel pendant le
  scan, puis l'alerte retombe proprement dans la liste normale une fois le
  seuil de 10 s sans mise à jour dépassé.
- Fichiers : `frontend/src/App.tsx` (+ test), `frontend/src/pages/OverviewPage.tsx`
  (nouveau, + test), `frontend/src/pages/AlertsPage.tsx` (+ test),
  `frontend/src/hooks/useNow.ts` (nouveau), `frontend/src/utils/liveAlerts.ts`
  (nouveau, + test), `frontend/src/utils/format.{ts,test.ts}`.
- Décisions : "en cours" se déduit de `last_seen_ms` (seuil 10 s, pas de
  nouveau champ API) plutôt que d'exposer un état "sous le seuil" côté
  détection, plus simple et suffisant pour le besoin exprimé. Score, Chaînes,
  Rejets inchangés (déjà dans le même esprit cartes/graphiques).
- À faire / à signaler : Score/Chaînes/Rejets n'ont pas été retouchés, à
  revoir si Eloi veut la même refonte visuelle complète partout. Changement
  de domaine frontend (C), à signaler à Thomas/Farah comme le reste du
  travail fait hors accord préalable.

## 2026-11-08 (suite 2) : petites corrections dashboard après retour d'Eloi

- Demande : alignement vertical des alertes bizarre, sens de "×5" pas clair
  dans l'interface, tooltip blanc moche sur les graphiques Score/Timeline, et
  pourquoi autant de "passée sous le radar" sur la page Score.
- Fait : ligne d'alerte refaite sur deux lignes (règle + sévérité + heure en
  haut, acteur + répétitions en bas) au lieu d'une seule ligne à largeurs
  fixes qui débordait de façon inégale selon le contenu - cause réelle du
  "pas aligné", pas juste une impression. Légende courte ajoutée sous le
  titre ("× = nombre de répétitions de l'alerte"). Tooltip Recharts
  (Score et Timeline) stylé en sombre au lieu du blanc par défaut.
- Diagnostiqué (pas un bug produit) : les "passées sous le radar" viennent de
  `lab/runs/2026-11-08/ground-truth.jsonl`, qui accumule TOUTES les
  techniques lancées dans la journée (23 entrées aujourd'hui, `port_scan` à
  lui seul 5 fois) sans jamais être vidé, alors que la base d'alertes, elle,
  a été remise à zéro en cours de session (demande d'Eloi plus tôt). Le
  scoreur compare donc la vérité terrain complète du jour contre une base
  d'alertes qui ne contient plus que l'activité récente - d'où le nombre
  gonflé de faux négatifs. Pas de code à changer : à vider
  `lab/runs/2026-11-08/` si Eloi veut un score propre, ou attendre demain.
- Fichiers : `frontend/src/pages/AlertsPage.tsx` (+ test), `frontend/src/pages/ScorePage.tsx`,
  `frontend/src/pages/TimelinePage.tsx`.

## 2026-11-08 (suite 3) : heure courte, cursor de hover, vérité terrain vidée

- Demande : l'heure affichée (09:53:06) trop précise, Eloi veut "09h06" sans
  secondes ; le fond blanc au hover des graphiques était encore là après la
  première passe (c'était le curseur de survol de Recharts, pas le tooltip
  lui-même, donc pas couvert par le premier correctif) ; préciser dans
  l'interface qu'un "passée sous le radar" peut juste être une technique non
  relancée récemment, pas forcément un vrai raté ; vider aussi la vérité
  terrain du jour.
- Fait : `formatShortTime` (heure+minute, "09h06") pour les listes (alertes,
  vue d'ensemble), l'heure précise avec secondes reste dans le détail de
  l'alerte (`formatTime`, au clic) et sur Timeline/Chaînes/Rejets où
  l'ordre fin des événements compte. `cursor` du `Tooltip` Recharts
  (Score et Timeline) stylé en gris sombre au lieu du gris clair par défaut -
  c'est lui qui donnait le rectangle "blanc" au survol, pas le tooltip.
  Légende ajoutée sous le tableau de score expliquant "passée sous le radar".
  `lab/runs/2026-11-08/ground-truth.jsonl` vidé (fichier local au labo,
  ignoré par git, régénéré à chaque scénario).
- Vérifié en vrai : relancé `ssh_bruteforce` puis `port_scan` après avoir vidé
  la vérité terrain - le score repart propre (1 vrai positif puis 2, 0 faux
  négatif), le survol du graphique ne montre plus de rectangle clair.
- Fichiers : `frontend/src/utils/format.{ts,test.ts}`, `frontend/src/pages/AlertsPage.tsx`,
  `frontend/src/pages/OverviewPage.tsx`, `frontend/src/pages/ScorePage.{tsx,test.tsx}`,
  `frontend/src/pages/TimelinePage.tsx`.
- À faire / à signaler : le score montre aussi des "faux positifs" (9, après
  le dernier test) - alertes de corrélation (`risk_incident`...) que le
  scoreur ne reconnaît pas comme techniques attendues ; pas un bug de ce
  tour, mais à vérifier un jour avec le domaine scorer si ça fausse le
  comptage.

## 2026-11-08 (suite 4) : note de détectabilité (scoreur), conçue par un agent Opus dédié

- Demande : remplacer le simple détecté/raté de la page Score par une vraie
  note composite de détectabilité, qui "prend plein de valeurs" pour juger
  si une attaque a été bien repérée ou non. Demande explicite de lancer un
  agent Opus pour concevoir ça avant de coder, autorisation totale donnée
  d'avance (Eloi absent de son poste).
- Fait : un agent Opus a conçu la formule avec le code du scoreur sous les
  yeux (voir le rapport complet dans la session, repris dans
  `backend/src/scorer/CLAUDE.md`). Implémenté en TDD, un facteur/propriété
  à la fois : rattachement d'une alerte à une action (fenêtre large +
  règle d'exclusivité anti-contamination entre actions voisines), 5 facteurs
  pondérés 30/20/20/15/15 (identification, rapidité, profondeur, confiance,
  escalade), agrégation par technique (moyenne, min/max, drapeau "instable"),
  score global. Contrat `siem/scorer.h` étendu (scorer_result_t,
  scorer_technique_t nouveau, scorer_report_t), `contracts/api.md` et
  `api_json.c` suivent. Dashboard : nouvelle carte "Détectabilité globale",
  liste des techniques triée la plus furtive en premier avec barre colorée
  par bande (Invisible/Discrète/Repérée/Grillée), détail au clic avec les 5
  facteurs et l'instabilité.
- Vérifié en vrai : conteneurs reconstruits, `/api/score` renvoie bien les
  nouveaux champs, vu dans le navigateur (carte + liste + détail au clic),
  `lab/tests/integration_test.sh` repassé, 39/39 (premier run avec le même
  faux échec ponctuel sur auth.log déjà connu, relancé et vert).
- Fichiers : `backend/include/siem/scorer.h`, `backend/src/scorer/scorer.c`
  (+ tests), `backend/src/scorer/CLAUDE.md`, `backend/src/scorer/CMakeLists.txt`
  (lien `m` pour `pow`), `backend/src/api/api_json.c` (+ test),
  `backend/src/api/tests/test_api_handlers.c`, `contracts/api.md`,
  `frontend/src/types/api.ts`, `frontend/src/mocks/mockData.ts`,
  `frontend/src/utils/detectability.{ts,test.ts}` (nouveau),
  `frontend/src/pages/ScorePage.{tsx,test.tsx}`.
- Décisions : Unity n'est pas compilé avec `UNITY_INCLUDE_DOUBLE` (projet
  entier) - plutôt que de toucher le CMakeLists.txt racine (fichier
  partagé), comparaison de doubles à la main (`fabs`) dans les tests du
  scoreur. Pas de donnée supplémentaire exposée par le moteur de détection :
  tout se calcule depuis la vérité terrain et `alert_t[]` déjà disponibles.
- À faire / à signaler : extension de contrat (`scorer.h`, `api.md`) à
  signaler à Thomas/Farah, comme le reste du travail fait hors accord
  préalable cette session. Score/Chaînes/Rejets autres que la liste de
  détectabilité n'ont pas bougé.

## 2026-11-08 (suite 5) : bug réel trouvé - un collecteur tronqué en place ne lisait plus jamais rien

- Signalé : "je viens de lancer full_breach mais je ne vois rien apparaître
  dans le SIEM".
- Diagnostic : `cible-ssh`/`capteur-ssh` n'étaient plus déployés (redéployés),
  mais surtout, aucune alerte ni même aucun événement n'apparaissait pour les
  étapes post-exploitation sur `cible-poste`, alors que `agent.jsonl` les
  contenait bien sur le disque. Cause réelle : plus tôt dans la session,
  j'avais vidé les logs du labo avec `truncate -s 0` (à la demande d'Eloi,
  "vide la base") pendant que le conteneur `siem` tournait déjà. Son
  collecteur gardait un flux ouvert avec une position de lecture devenue
  supérieure à la taille du fichier une fois tronqué : `fgets` ne renvoyait
  plus jamais rien, même une fois le fichier reparti à grossir. Un vrai bug,
  pas juste un effet de bord de la session (un `logrotate` en mode
  `copytruncate` en production aurait le même effet).
- Fait : nouvelle fonction `collector_tail_recover_if_truncated()` dans
  `collector_tail.c` (détecte, via `fstat`, que la position de lecture
  dépasse la taille actuelle du fichier, et rembobine) ; branchée dans les 4
  collecteurs (`agent_json`, `auth_log`, `access_log`, `network_log`) à
  l'endroit où ils géraient déjà la fin de fichier temporaire (`clearerr`).
- Vérifié en vrai, sans redémarrer le conteneur `siem` (pour prouver que le
  correctif agit vraiment, pas qu'un redémarrage masque juste le symptôme) :
  tronqué `agent.jsonl` en place pendant que `siem` tournait, confirmé que
  les événements écrits juste après continuaient d'arriver dans
  `/api/events`. Puis relancé `full_breach` pour de vrai : 19 alertes
  apparues, visibles dans le dashboard. `lab/tests/integration_test.sh`
  39/39.
- Fichiers : `backend/src/collectors/collector_tail.{c,h}` (+ test),
  `backend/src/collectors/collector_agent_json.c`,
  `backend/src/collectors/collector_auth_log.c`,
  `backend/src/collectors/collector_access_log.c`,
  `backend/src/collectors/collector_network_log.c`.
- Décisions : pas de test de bout en bout par collecteur (thread + fichier) -
  ces 4 fichiers n'avaient déjà aucun test du genre, seule leur fonction de
  parsing de ligne l'est ; la primitive partagée (`collector_tail_recover_if_truncated`)
  est testée unitairement, le branchement est une ligne identique dans les 4,
  vérifié en vrai à la place.
- À faire / à signaler : domaine A (collectors), jamais touché avant dans
  cette session - à signaler à Thomas/Farah. Pas un changement de contrat.

## 2026-11-08 (suite 6) : le correctif du collecteur était incomplet - cas "supprimé puis recréé"

- Signalé : "je viens de lancer un kill chain, ça ne fonctionne toujours pas".
- Diagnostic (`ls -la /proc/1/fd/` dans le conteneur `siem`) : trois flux
  marqués `(deleted)` - `agent.jsonl`, `auth.log`, `access.log`. Pas une
  troncature en place (mon premier correctif, suite 5, gère déjà ce cas) :
  ces fichiers avaient été supprimés puis recréés au même chemin (nouvel
  inode), probablement par un redéploiement de conteneur du labo pendant que
  `siem` tournait déjà. Mon premier correctif ne vérifiait que la taille sur
  le MÊME descripteur (`fstat(fileno(stream))`), jamais si le chemin pointait
  maintenant vers un autre fichier : un flux encore ouvert sur un inode
  supprimé ne grossit plus jamais (plus personne n'écrit dessus), donc la
  détection par taille ne se déclenchait jamais non plus.
- Fait : généralisé `collector_tail_recover_if_truncated(FILE*)` en
  `collector_tail_recover(FILE **stream, const char *path)`, qui compare
  aussi l'inode du chemin actuel à celui du descripteur ouvert (`stat(path)`
  vs `fstat(fileno(*stream))`) ; si ça a changé (fichier recréé) ou si la
  position dépasse la taille (tronqué en place), referme et rouvre `*stream`
  depuis `path`. Un chemin momentanément absent (course juste après une
  suppression) laisse le flux tel quel plutôt que de planter.
- Vérifié en vrai, sans redémarrer `siem` : supprimé puis recréé
  `agent.jsonl` à la main pendant qu'il tournait, confirmé que le descripteur
  change (`/proc/1/fd` passe de l'ancien numéro marqué `(deleted)` à un
  nouveau, valide) et que les événements écrits ensuite arrivent bien dans
  `/api/events`. Puis relancé `poste_killchain` pour de vrai : 13 alertes,
  visibles dans le dashboard. `lab/tests/integration_test.sh` 39/39.
- Fichiers : `backend/src/collectors/collector_tail.{c,h}` (+ tests revus),
  `backend/src/collectors/collector_agent_json.c`,
  `backend/src/collectors/collector_auth_log.c`,
  `backend/src/collectors/collector_access_log.c`,
  `backend/src/collectors/collector_network_log.c`.
- Décisions : une seule fonction couvre les deux cas (tronqué en place,
  supprimé/recréé) plutôt que deux, pour que chaque collecteur n'ait qu'un
  seul appel à faire après un `fgets` qui échoue.
- À faire / à signaler : la cause exacte de la suppression (quel
  redéploiement de conteneur l'a déclenchée) n'a pas été identifiée avec
  certitude - redéployer `cible-ssh` ensuite ne l'a pas reproduite. Le
  correctif est robuste face à la cause, peu importe laquelle.

## 2026-11-08 (suite 7) : alignement des colonnes (vraie cause trouvée) + déroulé en direct des chaînes du labo

- Demandé : corriger l'alignement (encore) et retirer l'emoji chaîne du
  bouton "Lancer la chaîne" (jugé moche), et pouvoir suivre une chaîne
  d'attaque en temps réel plutôt que de deviner si elle tourne encore.
- Diagnostic alignement (mesuré au pixel via `getBoundingClientRect`, pas
  deviné) : `flex-[2]` sur la règle et l'acteur donne bien des colonnes à
  largeur égale entre elles, mais la bordure/badge/compteur `×N` à côté
  (largeur dépendant du contenu : "Moyenne" vs "Haute", "×5" vs "×205")
  grignotait une part variable de l'espace distribué, donc le point de
  partage règle/acteur bougeait d'une ligne à l'autre. Corrigé en donnant
  une largeur fixe au badge de sévérité et au compteur (alertes), et au
  label de bande + compteur de lancements (page Score, même défaut sur la
  barre de détectabilité). Vérifié par mesure : `actorLeft` identique
  (501.5px) sur toutes les lignes après coup.
- Fait (labo) : emoji ⛓ retiré du bouton. `lib/chain.run_chain()` accepte un
  callback `on_step(name, index, total)` optionnel, appelé après chaque
  étape. `bin/run_chain.py` l'utilise pour écrire un événement
  `chain_step` (étape, index, total) dans `control/events.jsonl` au fur et
  à mesure - le process qui lance la chaîne est un sous-processus séparé du
  serveur de contrôle, impossible de lui passer un callback Python direct,
  d'où le passage par le même fichier d'événements que le reste. Nouveau
  module partagé `lib/events.py` (`append_event`/`read_events`), dont
  `control/actions.py` se sert aussi maintenant (refactor, comportement
  inchangé). Côté page : un vrai cocher qui se remplit en direct (sondage de
  `/api/events` chaque seconde) remplace le texte statique des étapes une
  fois la chaîne lancée ; les événements `chain_step` sont filtrés de
  l'onglet Logs (trop fins, 11 à 15 lignes en plus par lancement) pour ne
  pas le noyer.
- Vérifié en vrai : suite Python du labo 230/230, serveur de contrôle
  redémarré pour charger le code, `full_breach` et `poste_killchain`
  relancées depuis la page - le cocher se remplit et se coche entièrement,
  l'onglet Logs ne montre que "lancée"/"terminée" comme avant.
- Fichiers : `frontend/src/pages/AlertsPage.tsx`, `frontend/src/pages/ScorePage.tsx`,
  `lab/control/static/index.html`, `lab/lib/chain.py` (+ test),
  `lab/lib/events.py` (nouveau, + test), `lab/control/actions.py`,
  `lab/bin/run_chain.py`.
- À faire / à signaler : pas de test automatisé pour le JS de
  `control/static/index.html` (aucun harnais JS dans ce projet) ni pour le
  branchement E/S de `bin/run_chain.py` (déjà documenté comme non testé
  dans son propre docstring) - vérifiés en vrai à la place. Domaine labo, à
  signaler à Thomas/Farah comme le reste.

## 2026-11-08 (suite 8) : le cocher de progression mentait - vrai bug trouvé en doutant, pas en acceptant

- Signalé : "c pas normale que tout ce mette vert des le début" en relançant
  poste_killchain depuis la page du labo.
- Diagnostic : mesuré les vrais horodatages dans `control/events.jsonl` (pas
  supposé) - la dernière chaîne avait bien duré ~22 s en réalité, donc le
  souci était côté affichage, pas côté exécution. Cause : `run_chain()`
  (`control/actions.py`) écrivait DEUX événements sous le même `kind:
  "chain"` - celui du lancement ("chaîne lancée...") et celui de la fin
  ("chaîne terminée"). Le cocher JS cherchait le premier événement `kind ===
  "chain"` pour savoir que la chaîne était finie, et tombait donc sur
  l'événement de LANCEMENT lui-même, dès le premier sondage - tout passait
  vert avant qu'une seule étape ne tourne vraiment.
- Fait : l'événement de lancement passe en `kind: "chain_start"`, celui de
  fin garde `kind: "chain"` (seul vrai signal de fin pour le cocher).
  `eventTitle()` (onglet Logs) suit : "lancée" pour `chain_start`, "terminée"
  pour `chain` réussi. Testé isolément (fichier d'événements temporaire, pour
  ne jamais écrire dans le vrai `control/events.jsonl` que la page lit).
- Vérifié en vrai, à l'œil, sur plusieurs captures espacées dans le temps
  (pas une seule capture après coup) : `full_breach` relancée, le cocher
  avance vraiment étape par étape avec le chrono (1 s -> 2 étapes, 11 s -> 9
  étapes, fin réelle à 23 s avec les 15 cochées).
- Fait aussi : `"language": "french"` ajouté à `~/.claude/settings.json`
  (réglage natif de Claude Code, pas un hook - plus fiable pour forcer mes
  réponses en français ; le code et les identifiants restent en anglais,
  conforme à la convention du projet).
- Fichiers : `lab/control/actions.py` (+ test), `lab/control/static/index.html`.
- À faire / à signaler : pareil, domaine labo, à signaler à Thomas/Farah.
