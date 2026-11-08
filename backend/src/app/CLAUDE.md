# Module app (domaine C. Exposition)

Programme principal (`main.c`) : ouvre le stockage, démarre les collecteurs,
envoie chaque événement au stockage et au moteur de détection, enregistre les
alertes et lance le serveur API.

- Périmètre : `backend/src/app/`, `backend/src/api/` et `frontend/` uniquement.
- Utilise : `siem/collector.h`, `siem/detection.h`, `siem/storage.h`. Il ne
  contient que du câblage : aucune logique métier, qui reste dans les modules.
- Ingestion par une seule boucle `epoll`. C'est `app_pipeline.c` qui protège par un
  mutex l'accès au stockage et au moteur de détection, au cas où un traitement
  concurrent s'ajoute.
- Organisation : `app_pipeline.c` (événement → stockage → détection ; alerte →
  stockage → score de la dernière vérité terrain → message live, sous le
  mutex) et `app_config.c` (variables `SIEM_DB_DSN`, `SIEM_RUNS_DIR`,
  `SIEM_API_PORT`, `SIEM_RULES_DIR` — règles de signature en données, voir
  `backend/src/detection/CLAUDE.md` —, recherche du run le plus récent), et
  `app_run.c`, la boucle principale (stockage, pipeline, serveur API,
  collecteurs, arrêt propre sur
  demande). `main.c` n'aura qu'à lire la config, poser les gestionnaires de
  signaux et appeler `app_run()` quand les modules A et B existeront. Tests
  avec des faux des contrats (`tests/fakes.c`).
