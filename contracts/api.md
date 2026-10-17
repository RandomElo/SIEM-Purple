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
[{ "id": 7, "rule": "ssh_bruteforce", "timestamp_ms": 1760440012000, "severity": "high", "confidence": 0.9, "event_ids": [1, 2, 3], "chain_id": null }]
```

## `GET /api/score`

Le score est recalculé automatiquement à chaque nouvelle alerte ; cet endpoint
renvoie le dernier résultat.

```json
{ "true_positives": 4, "false_negatives": 2, "false_positives": 1, "mean_detection_ms": 8200, "by_technique": [{ "technique": "ssh_bruteforce", "detected": true, "detection_ms": 12000 }] }
```

## `WS /ws/live`

Pousse chaque nouvelle alerte, même format qu'un élément de `/api/alerts` :

```json
{ "kind": "alert", "data": { "id": 8, "rule": "port_scan", "...": "..." } }
```
