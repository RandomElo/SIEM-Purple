# Module collectors (domaine A. Ingestion)

Lit les sources brutes (auth.log, journald, libpcap, /proc) et transmet chaque
ligne ou paquet au parser correspondant. Ne fait aucune interprétation.

- Périmètre : `backend/src/collectors/` et `backend/src/parsers/` uniquement.
- Implémente : `siem/collector.h`. Dépend de : `siem/event.h`. Contrats en lecture seule.
- Tests : rejouer des fichiers d'exemple au lieu de lire le vrai système.
- En production, les logs des cibles sont sous `/var/log/lab/` (voir `contracts/lab.md`).
