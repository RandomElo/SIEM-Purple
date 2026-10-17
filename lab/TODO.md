# Labo : tâches à faire

Travail restant sur le domaine Labo. Une case cochée = fait. Garder les
explications courtes, le détail va dans le code ou les autres docs.

## À faire

- [ ] Brancher un adaptateur de logs pour les cibles tirées d'images externes
      (`web_dvwa`, `web_juice_shop`) : leurs logs d'accès doivent arriver sous
      `/var/log/lab/web/access.log` pour que le SIEM les voie. Une fois en place,
      passer `telemetry_ready` à `true` dans leur manifeste. C'est la raison
      pour laquelle ces cibles sont déployables et attaquables mais pas encore
      observées.
- [ ] Faire valider par le domaine A (Thomas) le format de
      `/var/log/lab/poste/agent.jsonl`, déjà décrit dans `contracts/lab.md` et
      `bank/poste_default/README.md`, et l'ajuster si besoin.
- [ ] Remplacer l'agent maison par sondage de `poste_default` par `auditd` : audit au niveau des appels système, qui ne rate plus
      les processus et connexions brefs. Règles d'audit à écrire dans la cible,
      format de sortie à confirmer avec le domaine A avant de
      figer `contracts/lab.md`. Résout le point ci-dessous sur les connexions
      courtes. `auditd` est un nouveau paquet apt dans l'image de la cible : à
      signaler, mais c'est une image du labo, pas `backend/Dockerfile`.
- [ ] (Devient sans objet si auditd est adopté) Capturer plus fiablement les
      connexions HTTP courtes du poste (beacon, téléchargement) : l'agent sonde
      à 0,2 s et les rate parfois. Piste : hook au niveau connexion plutôt que
      par sondage.
- [ ] Proposer à trois d'ajouter une cible `make lab-test` au `Makefile`
      (fichier partagé) pour brancher les tests du labo sur la CI.
- [ ] Élargir l'outillage de l'attaquant au-delà de nmap / hydra / curl :
      ajouter gobuster (énumération de répertoires et de
      fichiers), et prévoir de quoi enchaîner les étapes (scan, exploitation,
      exfiltration) pour les chaînes d'attaque que le scoreur doit apparier.
- [ ] Ajouter de nouvelles techniques scénarisées au-delà de
      celles déjà en place (`port_scan`, `ssh_bruteforce`, `web_scan` et la
      post-exploitation du poste) : notamment une énumération de répertoires
      (`dir_enum` via gobuster) et une injection SQL ciblée (`sql_injection`)
      sur les cibles DVWA / Juice Shop, chacune avec son nom commun côté
      détection pour le scoreur.

## Idées (pas encore prioritaires)

- [ ] Scénarios web plus poussés (injection SQL ciblée, énumération d'API) en
      réutilisant les cibles DVWA / Juice Shop.
- [ ] Permettre de choisir le nombre de tentatives / la plage de ports depuis
      la page de contrôle (aujourd'hui via les variables d'environnement
      `ATTEMPTS` / `PORTS`).

## Fait

- [x] Cœur du labo en TDD : banque + validation, vérité terrain, contexte de
      run, orchestration des attaques.
- [x] Banque de cibles (locales + images DVWA / Juice Shop) et déploiement.
- [x] Scénarios `ssh_bruteforce`, `port_scan`, `web_scan`.
- [x] Page de contrôle web (dashboard) pour déployer et attaquer.
- [x] Cible `cible-poste` (`poste_default`) observée par un agent hôte :
      télémétrie `new_process` / `outbound_conn` et scénarios de
      post-exploitation (`host_recon`, `suspicious_download`, `reverse_shell`,
      `c2_beacon`, `data_exfil`, `persistence_cron`). Chaîne validée en réel.
