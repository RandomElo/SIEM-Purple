# API (brouillon)

Toutes les réponses sont en JSON. Les timestamps sont en millisecondes epoch UTC.

## Généralités

- Port : `8080`. Le front de dev (Vite) tourne sur `5173`.
- Authentification : aucune, l'API n'écoute que sur la machine locale.
- CORS : `http://localhost:5173` autorisé en développement.
- Pagination : `since` (ms) et `limit`.
- Erreurs : `{"error": "message"}` avec le code HTTP adapté.

## `GET /api/events?since=<ms>&limit=<n>`

```json
[{ "id": 1, "timestamp_ms": 1760440001000, "source": "auth", "type": "auth_fail", "actor": "10.10.0.66", "target": "cible-ssh", "severity": "low", "raw": "...", "details": {} }]
```

## `GET /api/alerts?since=<ms>`

```json
[{ "id": 7, "rule": "ssh_bruteforce", "mitre": "T1110.001", "actor": "203.0.113.5", "timestamp_ms": 1760440012000, "last_seen_ms": 1760440012000, "repeat_count": 1, "severity": "high", "confidence": 0.9, "event_ids": [1, 2, 3], "chain_id": null }]
```

- `mitre` : id MITRE ATT&CK de la technique (`""` si aucun ne lui correspond,
  par exemple `attack_chain` qui corrèle deux phases).
- `actor` : l'entité concernée (IP, le plus souvent).
- `timestamp_ms` : première détection (ce que mesure le scoreur) ;
  `last_seen_ms` : dernière fois que cette même alerte a été revue.
- `repeat_count` : nombre de fois où cette alerte a été vue dans sa fenêtre
  de fusion (30 s) ; une alerte qui se répète met à jour sa ligne au lieu
  d'en créer une nouvelle.

## `GET /api/rejected?since=<ms>&limit=<n>`

Lignes brutes qu'aucun parser n'a su normaliser. Elles ne sont pas des
événements (aucune détection ne les voit), mais restent consultables pour que
rien de la télémétrie ne disparaisse sans trace. Même pagination que
`/api/events`.

```json
[{ "id": 4, "timestamp_ms": 1760440003000, "source": "auth", "raw": "sshd[812]: something unexpected", "reason": "unknown auth.log line" }]
```

- `timestamp_ms` : heure de réception par le collecteur (une ligne non comprise
  n'a pas d'horodatage fiable).
- `source` : la source qui a lu la ligne, mêmes valeurs que pour les événements.
- `reason` : explication courte donnée par le parser, en anglais.

## `GET /api/score`

Le score est recalculé automatiquement à chaque nouvelle alerte ; cet endpoint
renvoie le dernier résultat.

```json
{ "true_positives": 4, "false_negatives": 2, "false_positives": 1, "mean_detection_ms": 8200, "by_technique": [{ "technique": "ssh_bruteforce", "detected": true, "detection_ms": 12000 }, { "technique": "dir_enum", "detected": false, "detection_ms": null }] }
```

- `detection_ms` : délai en millisecondes entre le début de l'action (horodatage
  de la vérité terrain) et la première alerte qui l'a détectée. Vaut `null`
  quand la technique n'a pas été détectée (`detected: false`) ; le scoreur
  l'écrit `-1` dans `scorer_result_t`, l'API le traduit en `null`.
- `mean_detection_ms` : moyenne des `detection_ms` des seules techniques
  détectées, `0` si aucune ne l'est.
- Tant que le scoreur n'a jamais tourné (aucune alerte depuis le démarrage, ou
  aucune vérité terrain dans `runs/`), l'endpoint répond `503` avec
  `{"error": "score not computed yet"}`.

## `WS /ws/live`

Pousse chaque nouvelle alerte, même format qu'un élément de `/api/alerts` :

```json
{ "kind": "alert", "data": { "id": 8, "rule": "port_scan", "...": "..." } }
```
