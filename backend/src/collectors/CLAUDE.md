# Module collectors (domaine A. Ingestion)

Lit les sources brutes (auth.log, journald, libpcap, /proc) et transmet chaque
ligne ou paquet au parser correspondant. Ne fait aucune interprétation.

- Périmètre : `backend/src/collectors/` et `backend/src/parsers/` uniquement.
- Implémente : `siem/collector.h`. Dépend de : `siem/event.h`. Contrats en lecture seule.
- Ingestion temps réel : une seule boucle `epoll` attend sur toutes les
  sources, plutôt qu'un thread par source.
- Tests : rejouer des fichiers d'exemple au lieu de lire le vrai système.
- En production, les logs des cibles sont sous `/var/log/lab/` (voir `contracts/lab.md`) :
  `ssh/auth.log` (syslog sshd), `web/access.log` (nginx `combined`) et
  `poste/agent.jsonl` (télémétrie du poste, une ligne JSON par événement :
  `new_process`, `outbound_conn`).
