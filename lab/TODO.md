# Labo : tâches à faire

Travail restant sur le domaine Labo. Une case cochée = fait. Garder les
explications courtes, le détail va dans le code ou les autres docs.

## À faire

Rien en attente : toutes les tâches du domaine Labo sont faites (voir ci-dessous).
Ajouter ici les prochaines idées au fil de l'eau.

## Fait

- [x] Scénarios web plus poussés : injection SQL ciblée (`sql_injection`) et
      énumération d'API (`api_enum`) sur DVWA / Juice Shop.
- [x] Réglage du nombre de tentatives / de la plage de ports depuis la page de
      contrôle (champ par attaque, validé puis passé en `ATTEMPTS` / `PORTS`).

- [x] Cœur du labo en TDD : banque + validation, vérité terrain, contexte de
      run, orchestration des attaques.
- [x] Banque de cibles (locales + images DVWA / Juice Shop) et déploiement.
- [x] Scénarios `ssh_bruteforce`, `port_scan`, `web_scan`.
- [x] Page de contrôle web (dashboard) pour déployer et attaquer.
- [x] Énumération de répertoires `dir_enum` (gobuster ajouté à l'image
      attaquant) et injection SQL ciblée `sql_injection` sur DVWA / Juice Shop,
      chacune avec son nom commun côté détection pour le scoreur.
- [x] Cible `make lab-test` ajoutée au `Makefile` : lance les tests unitaires du
      labo en conteneur Python (pour la CI), documentée dans les README.
- [x] Connexions courtes du poste capturées plus fiablement : l'agent retient
      aussi les sockets en fermeture/récemment fermés (`FIN_WAIT`, `TIME_WAIT`,
      `CLOSE_WAIT`), vus au sondage suivant.
- [x] Migration `auditd` évaluée et écartée (incompatible avec l'isolation des
      conteneurs : audit noyau global à l'hôte, mode privilégié requis). L'agent
      par sondage durci couvre le besoin. Décision notée dans
      `bank/poste_default/README.md` et `contracts/lab.md`.
- [x] Chaînes d'attaque multi-étapes (`lib/chain.py`, `bin/run_chain.py`,
      onglet Chaînes de la page de contrôle) : `ssh_breach`, `web_breach`,
      `poste_killchain`, `full_breach`. Chaque étape écrit sa vérité terrain sous
      un même run pour que le scoreur apparie la chaîne. Vérifié en réel
      (`full_breach`, 10 étapes).
- [x] Adaptateur de logs pour les cibles web externes (reverse-proxy nginx
      `adapter/`) : les 6 images web (`web_dvwa`, `web_juice_shop`,
      `web_mutillidae`, `web_bwapp`, `web_webgoat`, `web_dvna`) observées via
      `/var/log/lab/web/access.log`, `telemetry_ready: true`. Vérifié en réel
      (déploiement + scan, access.log au format combined). Image webgoat corrigée
      (`webgoat/webgoat`). `web_dvna` a sa base MySQL compagnon : `deploy.sh`
      démarre une base déclarée par le manifeste (`database`) et passe les
      variables d'env (`env`) à l'image.
- [x] Cible `cible-poste` (`poste_default`) observée par un agent hôte :
      télémétrie `new_process` / `outbound_conn` et scénarios de
      post-exploitation (`host_recon`, `suspicious_download`, `reverse_shell`,
      `c2_beacon`, `data_exfil`, `persistence_cron`). Chaîne validée en réel.
