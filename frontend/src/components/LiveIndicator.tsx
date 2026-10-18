import { useEffect, useState } from "react";
import { useApi } from "../api/ApiContext";
import type { LiveStatus } from "../api/siemApi";

const LABELS: Record<LiveStatus, { text: string; dot: string }> = {
  open: { text: "En direct", dot: "bg-emerald-400" },
  connecting: { text: "Connexion…", dot: "bg-amber-400" },
  closed: { text: "Déconnecté, reconnexion…", dot: "bg-red-500" },
};

// State of the WS /ws/live connection shared by the pages.
export function LiveIndicator() {
  const api = useApi();
  const [status, setStatus] = useState<LiveStatus>("connecting");

  useEffect(() => api.subscribeStatus(setStatus), [api]);

  const label = LABELS[status];
  return (
    <span
      role="status"
      aria-label="Connexion temps réel"
      data-status={status}
      className="ml-auto flex items-center gap-2 text-xs text-slate-400"
    >
      <span aria-hidden="true" className={`h-2 w-2 rounded-full ${label.dot}`} />
      {label.text}
    </span>
  );
}
