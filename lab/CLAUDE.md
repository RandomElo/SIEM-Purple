# Labo

Environnement Docker de cibles et scénarios d'attaque qui produisent la
vérité terrain. Voir `lab/README.md`.

- Périmètre : `lab/` uniquement.
- Les scénarios écrivent la vérité terrain au format `contracts/ground-truth.md`.
- Le réseau, le volume de logs et les chemins sont fixés par `contracts/lab.md` :
  `lab/docker-compose.yml` déclare `siem-purple-lab` et `siem-purple-lab-logs`
  en `external: true` (ils sont créés par `make lab-shared`).
- Réseau Docker isolé (`internal: true`), aucune attaque vers l'extérieur du labo.
- Aucun secret réel : mots de passe de test uniquement, documentés comme tels.
- Tester tout pour de vrai, pas seulement en bouchonné. Après toute
  modification d'une attaque, d'un payload, d'une cible ou du pipeline, lancer
  `./tests/run_tests.sh` (unitaires, hors ligne) ET `./tests/integration_test.sh` (chaîne
  complète sur Docker réel : déploie les cibles, lance toutes les attaques,
  vérifie vérité terrain et télémétrie). Les deux doivent passer avant de
  déclarer la tâche finie. Si tu as accès à Docker sur la machine, lance
  toi-même le test d'intégration réel : ne te contente jamais des tests
  bouchonnés, qui ne construisent pas les images ni ne font tourner les
  conteneurs.
