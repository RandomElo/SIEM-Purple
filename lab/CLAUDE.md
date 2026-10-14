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
