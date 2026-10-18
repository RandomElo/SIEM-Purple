import { SeverityBadge } from "../components/SeverityBadge";
import { useLiveAlerts } from "../hooks/useLiveAlerts";
import { formatTime } from "../utils/format";

export function AlertsPage() {
  const { alerts, loading, error } = useLiveAlerts();
  const newestFirst = [...alerts].sort((a, b) => b.timestamp_ms - a.timestamp_ms);

  return (
    <section>
      <h1 className="mb-4 text-xl font-semibold">Alertes</h1>
      {error && (
        <p role="alert" className="mb-4 rounded bg-red-950 p-3 text-red-200">
          {error}
        </p>
      )}
      {loading && <p className="text-slate-400">Chargement…</p>}
      {!loading && newestFirst.length === 0 && (
        <p className="text-slate-400">Aucune alerte pour l'instant.</p>
      )}
      {newestFirst.length > 0 && (
        <table className="w-full text-left text-sm">
          <thead className="text-slate-400">
            <tr>
              <th className="py-2">Heure (UTC)</th>
              <th>Règle</th>
              <th>Sévérité</th>
              <th>Confiance</th>
              <th>Événements</th>
              <th>Chaîne</th>
            </tr>
          </thead>
          <tbody>
            {newestFirst.map((alert) => (
              <tr key={alert.id} className="border-t border-slate-800">
                <td className="py-2 font-mono">{formatTime(alert.timestamp_ms)}</td>
                <td className="font-mono">{alert.rule}</td>
                <td>
                  <SeverityBadge severity={alert.severity} />
                </td>
                <td>{Math.round(alert.confidence * 100)} %</td>
                <td>{alert.event_ids.length}</td>
                <td>{alert.chain_id === null ? "" : `Chaîne ${alert.chain_id}`}</td>
              </tr>
            ))}
          </tbody>
        </table>
      )}
    </section>
  );
}
