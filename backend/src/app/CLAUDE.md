# Module app (domaine C. Exposition)

Programme principal (`main.c`) : ouvre le stockage, démarre les collecteurs,
envoie chaque événement au stockage et au moteur de détection, enregistre les
alertes et lance le serveur API.

- Périmètre : `backend/src/app/`, `backend/src/api/` et `frontend/` uniquement.
- Utilise : `siem/collector.h`, `siem/detection.h`, `siem/storage.h`. Il ne
  contient que du câblage : aucune logique métier, qui reste dans les modules.
- Les collecteurs appellent le callback depuis leurs threads : protéger l'accès
  au stockage et au moteur de détection.
