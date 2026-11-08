import { SeverityBadge } from "../components/SeverityBadge";
import { useLiveAlerts } from "../hooks/useLiveAlerts";
import { useNow } from "../hooks/useNow";
import type { Alert, Severity } from "../types/api";
import { formatShortTime } from "../utils/format";
import { isLiveAlert } from "../utils/liveAlerts";

const SEVERITIES: Severity[] = ["high", "medium", "low", "info"];
const SEVERITY_LABEL: Record<Severity, string> = { high: "Haute", medium: "Moyenne", low: "Faible", info: "Info" };
const SEVERITY_BAR: Record<Severity, string> = {
  high: "bg-red-500",
  medium: "bg-amber-400",
  low: "bg-sky-400",
  info: "bg-slate-500",
};

function Stat({ label, value, tone }: { label: string; value: number; tone?: string }) {
  return (
    <div className="rounded-xl border border-slate-800 bg-slate-900 p-4">
      <div className="text-xs text-slate-400">{label}</div>
      <div className={`text-2xl font-bold ${tone ?? ""}`}>{value}</div>
    </div>
  );
}

export function OverviewPage() {
  const { alerts, loading, error } = useLiveAlerts();
  const now = useNow();

  const bySeverity = Object.fromEntries(
    SEVERITIES.map((severity) => [severity, alerts.filter((a) => a.severity === severity).length]),
  ) as Record<Severity, number>;
  const maxCount = Math.max(1, ...SEVERITIES.map((s) => bySeverity[s]));
  const distinctActors = new Set(alerts.map((a) => a.actor)).size;
  const live = alerts.filter((a) => isLiveAlert(a, now));
  const recentHigh = [...alerts]
    .filter((a) => a.severity === "high")
    .sort((a, b) => b.timestamp_ms - a.timestamp_ms)
    .slice(0, 5);

  return (
    <section>
      <h1 className="mb-4 text-xl font-semibold">Vue d'ensemble</h1>
      {error && (
        <p role="alert" className="mb-4 rounded bg-red-950 p-3 text-red-200">
          {error}
        </p>
      )}
      {loading && <p className="text-slate-400">Chargement…</p>}

      {!loading && live.length > 0 && (
        <div className="mb-5 flex flex-wrap items-center gap-x-2 gap-y-1 rounded-lg border border-red-500 bg-red-950/60 px-4 py-2.5 text-sm">
          <span aria-hidden="true" className="h-2 w-2 animate-pulse rounded-full bg-red-500" />
          <b className="text-red-300">
            {live.length === 1 ? "1 attaque en cours" : `${live.length} attaques en cours`}
          </b>
          <span className="text-slate-300">
            {live.map((a) => `${a.rule} depuis ${a.actor}`).join(", ")}
          </span>
        </div>
      )}

      {!loading && (
        <>
          <div className="mb-5 grid grid-cols-2 gap-3 sm:grid-cols-4">
            <Stat label="Alertes" value={alerts.length} />
            <Stat label="Sévérité haute" value={bySeverity.high} tone="text-red-400" />
            <Stat label="Acteurs distincts" value={distinctActors} />
            <Stat label="En cours" value={live.length} tone={live.length > 0 ? "text-red-400" : undefined} />
          </div>

          <div className="mb-5 grid gap-3 md:grid-cols-2">
            <div className="rounded-xl border border-slate-800 bg-slate-900 p-4">
              <h2 className="mb-3 text-xs font-semibold uppercase tracking-wide text-slate-400">Par sévérité</h2>
              <div className="flex flex-col gap-2">
                {SEVERITIES.map((severity) => (
                  <div key={severity} className="grid grid-cols-[64px_1fr_28px] items-center gap-2">
                    <span className="text-xs text-slate-400">{SEVERITY_LABEL[severity]}</span>
                    <div className="h-2 rounded-full bg-slate-800">
                      <div
                        className={`h-2 rounded-full ${SEVERITY_BAR[severity]}`}
                        style={{ width: `${(bySeverity[severity] / maxCount) * 100}%` }}
                      />
                    </div>
                    <span className="text-right text-xs text-slate-400">{bySeverity[severity]}</span>
                  </div>
                ))}
              </div>
            </div>

            <div className="rounded-xl border border-slate-800 bg-slate-900 p-4">
              <h2 className="mb-3 text-xs font-semibold uppercase tracking-wide text-slate-400">
                Alertes récentes de sévérité haute
              </h2>
              {recentHigh.length === 0 && <p className="text-sm text-slate-400">Aucune pour l'instant.</p>}
              <div className="flex flex-col">
                {recentHigh.map((alert) => (
                  <RecentRow key={alert.id} alert={alert} />
                ))}
              </div>
            </div>
          </div>
        </>
      )}
    </section>
  );
}

function RecentRow({ alert }: { alert: Alert }) {
  return (
    <div className="flex items-center gap-2 border-t border-slate-800 py-2 text-sm first:border-t-0">
      <span className="h-full w-0.5 self-stretch rounded bg-red-500" aria-hidden="true" />
      <span className="min-w-0 flex-1 truncate font-mono">{alert.rule}</span>
      <span className="truncate font-mono text-xs text-slate-400">{alert.actor}</span>
      <SeverityBadge severity={alert.severity} />
      <span className="flex-none text-xs text-slate-400">{formatShortTime(alert.timestamp_ms)}</span>
    </div>
  );
}
