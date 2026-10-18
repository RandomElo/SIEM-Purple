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
  - 4.8 PostgreSQL au lieu de SQLite → `README.md`, `backend/Dockerfile`,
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
    `storage.h` : commentaire de `storage_open` passé à une DSN PostgreSQL.
  - README : pile technique (`epoll`, PostgreSQL), stockage, licence GPL v3,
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
- À faire / à signaler : la migration PostgreSQL reste à implémenter en TDD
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
    PostgreSQL + archivage ; `app/CLAUDE.md` supposait un thread par source →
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
