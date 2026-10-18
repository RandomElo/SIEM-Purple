# Dashboard (frontend)

Interface du SIEM : Vite, React, TypeScript, Tailwind, Recharts et Lucide. Elle
lit l'API REST et le WebSocket décrits dans `contracts/api.md`.

## Pages

| Route | Contenu |
|---|---|
| `/timeline` | Événements normalisés, du plus récent au plus ancien, avec leur ligne brute, un graphique par source et un filtre par source. Mise à jour toutes les 5 secondes (et par « Actualiser »), en ne demandant que les événements plus récents que le dernier connu (`since`). |
| `/alerts` | Alertes, chargées par `GET /api/alerts` puis complétées en direct par `WS /ws/live`. |
| `/score` | Matrice de confusion, temps moyen de détection et résultat par technique. Rechargé à chaque nouvelle alerte, puisque le scoreur tourne à chaque alerte. |
| `/chains` | Alertes corrélées regroupées par `chain_id`, dans l'ordre chronologique. |
| `/rejected` | Lignes qu'aucun parser n'a comprises (`GET /api/rejected`), avec la raison donnée par le parser. |

L'en-tête indique l'état du WebSocket (en direct, connexion, déconnecté). Une
seule connexion est partagée par toutes les pages ; après une coupure, elle se
rétablit seule avec un délai qui double de 1 à 10 secondes. La timeline
demande les nouveaux événements toutes les 5 secondes (le WebSocket ne pousse
que les alertes).

## Lancer

`make up` à la racine démarre le serveur de dev sur `http://localhost:5173`.

| Variable | Rôle |
|---|---|
| `VITE_API_URL` | Adresse de l'API (`http://localhost:8080` par défaut). Le WebSocket en est déduit (`ws://…/ws/live`). |
| `VITE_USE_MOCKS` | `true` : données factices de `src/mocks/mockData.ts`, sans backend. Un bandeau le signale. |

## Tests et qualité

Tout passe par Docker, rien à installer sur la machine. Depuis la racine :

```
make front-test   # Vitest
make front-lint   # ESLint, puis tsc et vite build
```

Les deux cibles lancent `npm ci` dans un conteneur `node:22-alpine` avant de
travailler, donc toujours sur les versions de `package-lock.json`.

## Organisation

- `src/types/api.ts` : types du contrat (champs JSON en `snake_case`).
- `src/api/` : client REST (`apiClient.ts`), interface `SiemApi` avec ses
  versions HTTP et factice (`siemApi.ts`), choix selon l'environnement
  (`selectApi.ts`) et contexte React (`ApiContext.tsx`).
- `src/hooks/useLiveAlerts.ts` : alertes stockées puis poussées en direct, sans doublon.
- `src/pages/`, `src/components/` : pages et composants, testés à côté
  (`*.test.tsx`) avec Testing Library et le faux `src/test/fakeApi.ts`.
