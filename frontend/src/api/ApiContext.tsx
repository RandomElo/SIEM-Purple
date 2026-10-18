import { createContext, useContext, type ReactNode } from "react";
import type { SiemApi } from "./siemApi";

const ApiContext = createContext<SiemApi | null>(null);

export function ApiProvider({ api, children }: { api: SiemApi; children: ReactNode }) {
  return <ApiContext.Provider value={api}>{children}</ApiContext.Provider>;
}

// eslint-disable-next-line react-refresh/only-export-components
export function useApi(): SiemApi {
  const api = useContext(ApiContext);
  if (!api) throw new Error("useApi must be used inside an ApiProvider");
  return api;
}
