import { createHttpApi, createMockApi, type SiemApi } from "./siemApi";

// VITE_USE_MOCKS=true runs the dashboard on contract-shaped mock data, without
// the backend.
export function selectApi(env: { VITE_USE_MOCKS?: string; VITE_API_URL?: string }): {
  api: SiemApi;
  mock: boolean;
} {
  if (env.VITE_USE_MOCKS === "true") return { api: createMockApi(), mock: true };
  return { api: createHttpApi(env.VITE_API_URL), mock: false };
}
