import { ArrowDown } from "lucide-react";
import { SeverityBadge } from "../components/SeverityBadge";
import { useLiveAlerts } from "../hooks/useLiveAlerts";
import type { Alert } from "../types/api";
import { formatDuration, formatTime } from "../utils/format";

// Alerts sharing a chain_id, each chain sorted oldest first.
function groupChains(alerts: Alert[]): [number, Alert[]][] {
  const chains = new Map<number, Alert[]>();
  for (const alert of alerts) {
    if (alert.chain_id === null) continue;
    chains.set(alert.chain_id, [...(chains.get(alert.chain_id) ?? []), alert]);
  }
  return [...chains.entries()]
    .map(([id, steps]): [number, Alert[]] => [id, steps.sort((a, b) => a.timestamp_ms - b.timestamp_ms)])
    .sort(([a], [b]) => a - b);
}

export function ChainsPage() {
  const { alerts, loading, error } = useLiveAlerts();
  const chains = groupChains(alerts);

  return (
    <section>
      <h1 className="mb-4 text-xl font-semibold">Chaînes d'attaque</h1>
      {error && (
        <p role="alert" className="mb-4 rounded bg-red-950 p-3 text-red-200">
          {error}
        </p>
      )}
      {loading && <p className="text-slate-400">Chargement…</p>}
      {!loading && chains.length === 0 && <p className="text-slate-400">Aucune chaîne d'attaque corrélée.</p>}
      <div className="grid gap-4 md:grid-cols-2">
        {chains.map(([id, steps]) => {
          const titleId = `chain-${id}`;
          const span = steps.at(-1)!.timestamp_ms - steps[0].timestamp_ms;
          return (
            <article key={id} aria-labelledby={titleId} className="rounded border border-slate-800 p-4">
              <header className="mb-3 flex items-baseline justify-between">
                <h2 id={titleId} className="font-semibold">
                  Chaîne {id}
                </h2>
                <span className="text-xs text-slate-400">
                  {steps.length} étapes sur {formatDuration(span)}
                </span>
              </header>
              <ol>
                {steps.map((step, index) => (
                  <li key={step.id}>
                    {index > 0 && <ArrowDown size={14} aria-hidden="true" className="my-1 ml-2 text-slate-600" />}
                    <div className="flex items-center gap-3 rounded bg-slate-900 px-3 py-2 text-sm">
                      <span className="font-mono text-slate-400">{formatTime(step.timestamp_ms)}</span>
                      <span className="font-mono">{step.rule}</span>
                      <SeverityBadge severity={step.severity} />
                    </div>
                  </li>
                ))}
              </ol>
            </article>
          );
        })}
      </div>
    </section>
  );
}
