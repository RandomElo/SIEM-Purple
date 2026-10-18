# Module collectors (domaine A. Ingestion)

Lit les sources brutes (auth.log, journald, libpcap, /proc) et transmet chaque
ligne ou paquet au parser correspondant. Ne fait aucune interprétation.

- Périmètre : `backend/src/collectors/` et `backend/src/parsers/` uniquement.
- Implémente : `siem/collector.h`. Dépend de : `siem/event.h`, `siem/rejected.h`.
  Contrats en lecture seule.
- Une ligne qu'aucun parser ne comprend part dans `on_reject` (`rejected_line_t`,
  heure de réception, raison courte en anglais) : elle est affichée par
  `GET /api/rejected`.
- Ingestion temps réel : une seule boucle `epoll` attend sur toutes les
  sources, plutôt qu'un thread par source.
- Tests : rejouer des fichiers d'exemple au lieu de lire le vrai système.
- En production, les logs des cibles sont sous `/var/log/lab/` (voir `contracts/lab.md`) :
  `ssh/auth.log` (syslog sshd), `web/access.log` (nginx `combined`) et
  `poste/agent.jsonl` (télémétrie du poste, une ligne JSON par événement :
  `new_process`, `outbound_conn`).
