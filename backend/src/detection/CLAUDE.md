# Module detection (domaine B. Cœur)

Règles par signature, seuils/fenêtres glissantes, corrélation multi-sources.

- Périmètre : `backend/src/detection/`, `storage/`, `scorer/` uniquement.
- Implémente : `siem/detection.h`, produit des `alert_t` (`siem/alert.h`).
  Dépend de : `siem/event.h`. Contrats en lecture seule. Ne dépend PAS des parsers :
  les tests construisent des `event_t` à la main ou lisent `contracts/fixtures/`.
- TDD : séquence d'événements en entrée, alerte attendue (ou absence d'alerte)
  avec sévérité et timing. Le temps est injecté, jamais lu sur l'horloge.
- Le moteur n'a jamais accès à la vérité terrain.

## Règles de signature en données (`detection_load_rules`)

Une règle « un seul événement, un motif connu, une alerte » (la grande
majorité des règles web et poste) n'est plus écrite en C : c'est une entrée
dans une table (`signature_rule_t`), avec une table intégrée par défaut et
la possibilité de la remplacer entièrement par un fichier JSON au démarrage
(`detection_load_rules(engine, rules_dir)`, appelé par `app_run.c` avec
`SIEM_RULES_DIR`, défaut `/etc/siem/rules`, voir `backend/rules/` pour les
fichiers livrés). Restent en C : les règles à fenêtre glissante (brute
force, scans, beaconing — elles portent un état entre plusieurs événements)
et les quelques règles à deux champs ou à branchement (`sqli_login`,
`default_login`, `sql_injection`/`sqli_union`).

Quatre fichiers, un par table : `web_path.json` (chemin de la requête web),
`web_body.json` (corps d'un POST), `agent_process.json` (ligne de commande
d'un processus), `agent_conn.json` (destination d'une connexion sortante).
Un fichier absent ou invalide laisse la table intégrée correspondante en
place (jamais un échec dur). Format de chaque élément du tableau JSON :

```json
{
  "rule": "cmd_injection",
  "severity": "high",
  "confidence": 0.7,
  "match_suffix": false,
  "require": null,
  "any_of": [";", "%7c", "%60", "%24%28"]
}
```

- `rule` (obligatoire) : nom de la technique, celui que le scoreur attend.
- `severity` : `"info"`, `"low"`, `"medium"` ou `"high"` (`"medium"` si absent
  ou invalide).
- `confidence` : 0.0 à 1.0 (0.7 si absent).
- `match_suffix` : `false` (sous-chaîne, défaut) ou `true` (le champ doit se
  *terminer* par un des motifs — utile pour un port, `":22"`).
- `require` : un motif supplémentaire que le champ doit aussi contenir
  (condition ET), ou absent/`null`.
- `any_of` (obligatoire, au moins un motif) : les motifs déclencheurs
  (condition OU) ; 7 au plus.
