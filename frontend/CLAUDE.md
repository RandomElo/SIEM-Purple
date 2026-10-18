# Frontend (domaine C. Exposition)

Dashboard Vite + React + TypeScript + Tailwind + Recharts.

- Périmètre : `frontend/`, `backend/src/api/` et `backend/src/app/` uniquement.
- Les types TypeScript reflètent `contracts/api.md`, ne pas les inventer.
- Lancement : `make up` (service `frontend` du compose). `frontend/Dockerfile`
  appartient à ce domaine. L'URL de l'API est dans `VITE_API_URL`.
- En développement, `VITE_USE_MOCKS=true` fait tourner le dashboard sur les
  données factices de `src/mocks/mockData.ts`, conformes au contrat.
- Les composants passent par `useApi()` (interface `SiemApi`), jamais par
  `fetch` directement : les tests injectent `src/test/fakeApi.ts`.
- Tests avec Vitest : `make front-test` ; ESLint et typage : `make front-lint`.
