import { useState } from "react";
import { ChevronRight } from "lucide-react";
import { SeverityBadge } from "../components/SeverityBadge";
import { useLiveAlerts } from "../hooks/useLiveAlerts";
import { useNow } from "../hooks/useNow";
import type { Alert } from "../types/api";
import { formatShortTime, formatTime } from "../utils/format";
import { isLiveAlert } from "../utils/liveAlerts";
import { ruleDescription } from "../utils/ruleDescriptions";

const SEVERITY_BORDER: Record<Alert["severity"], string> = {
  high: "border-l-red-500",
  medium: "border-l-amber-400",
  low: "border-l-sky-400",
  info: "border-l-slate-500",
};

function AlertRow({ alert, live }: { alert: Alert; live?: boolean }) {
  const [open, setOpen] = useState(false);
  return (
    <div
      className={`mb-2 overflow-hidden rounded-lg border border-slate-800 ${live ? "border-red-500 bg-red-950/40" : "bg-slate-900"}`}
    >
      <button
        type="button"
        onClick={() => setOpen((o) => !o)}
        aria-expanded={open}
        className={`flex w-full items-center gap-3 border-l-4 px-3.5 py-2.5 text-left text-sm ${SEVERITY_BORDER[alert.severity]}`}
      >
        <span className="min-w-0 flex-[2] truncate font-mono font-semibold">{alert.rule}</span>
        <span className="min-w-0 flex-[2] truncate font-mono text-xs text-slate-400">{alert.actor}</span>
        <span className="w-[72px] flex-none">
          <SeverityBadge severity={alert.severity} />
        </span>
        <span className="hidden w-14 flex-none font-mono text-xs text-slate-400 sm:inline">
          {formatShortTime(alert.timestamp_ms)}
        </span>
        {live ? (
          <span className="flex w-10 flex-none items-center gap-1.5 text-xs font-bold text-red-400">
            <span aria-hidden="true" className="h-1.5 w-1.5 animate-pulse rounded-full bg-red-500" />
            {alert.repeat_count}
          </span>
        ) : (
          <span className="w-10 flex-none text-right text-xs text-slate-400">×{alert.repeat_count}</span>
        )}
        <ChevronRight
          size={14}
          aria-hidden="true"
          className={`flex-none text-slate-500 transition-transform ${open ? "rotate-90" : ""}`}
        />
      </button>
      {open && (
        <div className="border-t border-slate-800 px-4 py-3 text-sm">
          <p className="mb-3 text-slate-300">{ruleDescription(alert.rule)}</p>
          <dl className="grid grid-cols-[max-content_1fr] gap-x-4 gap-y-1">
          <dt className="text-slate-400">Heure précise</dt>
          <dd className="font-mono">{formatTime(alert.timestamp_ms)}</dd>
          <dt className="text-slate-400">MITRE ATT&amp;CK</dt>
          <dd className="font-mono">{alert.mitre || "—"}</dd>
          <dt className="text-slate-400">Confiance</dt>
          <dd>{Math.round(alert.confidence * 100)} %</dd>
          <dt className="text-slate-400">Événements</dt>
          <dd>{alert.event_ids.length}</dd>
          <dt className="text-slate-400">Répétitions</dt>
          <dd>{alert.repeat_count}</dd>
          <dt className="text-slate-400">Chaîne</dt>
          <dd>{alert.chain_id === null ? "—" : `Chaîne ${alert.chain_id}`}</dd>
          </dl>
        </div>
      )}
    </div>
  );
}

export function AlertsPage() {
  const { alerts, loading, error } = useLiveAlerts();
  const now = useNow();
  const newestFirst = [...alerts].sort((a, b) => b.timestamp_ms - a.timestamp_ms);
  const live = newestFirst.filter((a) => isLiveAlert(a, now));
  const liveIds = new Set(live.map((a) => a.id));
  const rest = newestFirst.filter((a) => !liveIds.has(a.id));

  return (
    <section>
      <h1 className="text-xl font-semibold">Alertes</h1>
      <p className="mb-4 text-xs text-slate-500">× = nombre de répétitions de l'alerte</p>
      {error && (
        <p role="alert" className="mb-4 rounded bg-red-950 p-3 text-red-200">
          {error}
        </p>
      )}
      {loading && <p className="text-slate-400">Chargement…</p>}
      {!loading && newestFirst.length === 0 && (
        <p className="text-slate-400">Aucune alerte pour l'instant.</p>
      )}

      {live.length > 0 && (
        <div className="mb-5">
          <h2 className="mb-2 flex items-center gap-2 text-xs font-bold uppercase tracking-wide text-red-400">
            <span aria-hidden="true" className="h-2 w-2 animate-pulse rounded-full bg-red-500" />
            En cours
          </h2>
          {live.map((alert) => (
            <AlertRow key={alert.id} alert={alert} live />
          ))}
        </div>
      )}

      {rest.map((alert) => (
        <AlertRow key={alert.id} alert={alert} />
      ))}
    </section>
  );
}
