# Module app (domaine C. Exposition)

Programme principal (`main.c`) : ouvre le stockage, démarre les collecteurs,
envoie chaque événement au stockage et au moteur de détection, enregistre les
alertes et lance le serveur API.

- Périmètre : `backend/src/app/`, `backend/src/api/` et `frontend/` uniquement.
- Utilise : `siem/collector.h`, `siem/detection.h`, `siem/storage.h`. Il ne
  contient que du câblage : aucune logique métier, qui reste dans les modules.
- Ingestion par une seule boucle `epoll`. C'est `main.c` qui protège par un
  mutex l'accès au stockage et au moteur de détection, au cas où un traitement
  concurrent s'ajoute.
