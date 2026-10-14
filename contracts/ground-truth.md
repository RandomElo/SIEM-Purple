# Vérité terrain (brouillon)

Le labo écrit une ligne JSON par action offensive (format JSON Lines), dans
`lab/runs/<date>/ground-truth.jsonl`. Le SIEM n'y a jamais accès pendant la
détection : seul le scoreur la lit, après coup.

```json
{ "id": "run1-003", "technique": "ssh_bruteforce", "mitre": "T1110.001", "attacker": "10.10.0.66", "target": "cible-ssh:22", "start_ms": 1760440000000, "end_ms": 1760440045000, "expected_type": "auth_fail" }
```

| Champ                | Description                                    |
| -------------------- | ---------------------------------------------- |
| `id`                 | Identifiant unique de l'action dans la session |
| `technique`          | Nom court de la technique                      |
| `mitre`              | Identifiant MITRE ATT&CK (optionnel)           |
| `attacker`           | IP source                                      |
| `target`             | Hôte et port visés                             |
| `start_ms`, `end_ms` | Bornes de l'action, epoch en millisecondes     |
| `expected_type`      | Type d'`Event` qu'un défenseur devrait voir    |

À trancher en phase 0 : règle d'appariement alerte ↔ action (fenêtre de temps,
correspondance acteur/cible) et calcul du temps de détection.
