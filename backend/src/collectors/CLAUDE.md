# Module collectors (domaine A. Ingestion)

Lit les sources brutes (auth.log, journald, logs des capteurs réseau, /proc)
et transmet chaque ligne au parser correspondant. Ne fait aucune
interprétation.

- Périmètre : `backend/src/collectors/` et `backend/src/parsers/` uniquement.
- Implémente : `siem/collector.h`. Dépend de : `siem/event.h`, `siem/rejected.h`.
  Contrats en lecture seule.
- Une ligne qu'aucun parser ne comprend part dans `on_reject` (`rejected_line_t`,
  heure de réception, raison courte en anglais) : elle est affichée par
  `GET /api/rejected`.
- Ingestion temps réel : cible une seule boucle `epoll` sur toutes les
  sources, plutôt qu'un thread par source. L'implémentation actuelle
  (`collector_agent_json.c`, `collector_auth_log.c`, `collector_access_log.c`,
  `collector_network_log.c`) utilise un thread par source (`fopen`/`fgets` en
  boucle de poll, via `collector_tail.c`) ; passer à `epoll` (par exemple via
  `inotify` pour détecter les nouvelles lignes) reste à faire.
- Tests : rejouer des fichiers d'exemple au lieu de lire le vrai système.
- En production, les logs des cibles sont sous `/var/log/lab/` (voir `contracts/lab.md`) :
  `ssh/auth.log` (syslog sshd), `web/access.log` (nginx `combined`),
  `net/cible-ssh.log`/`net/cible-web.log` (sortie texte de tcpdump, écrite par
  un capteur réseau par cible, voir `lab/sensor/`) et `poste/agent.jsonl`
  (télémétrie du poste, une ligne JSON par événement : `new_process`,
  `outbound_conn`). Le SIEM n'a plus besoin de capture réseau directe
  (libpcap) ni des capacités qui allaient avec : il lit des fichiers, comme
  pour `auth.log`.
