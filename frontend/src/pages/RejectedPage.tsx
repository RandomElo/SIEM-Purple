import { RefreshCw } from "lucide-react";
import { useCallback, useEffect, useState } from "react";
import { useApi } from "../api/ApiContext";
import type { RejectedLine } from "../types/api";
import { formatTime } from "../utils/format";
import { sourceLabel } from "../utils/sources";

const PAGE_LIMIT = 1000;

export function RejectedPage() {
  const api = useApi();
  const [lines, setLines] = useState<RejectedLine[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);

  // Fetches only what is newer than the latest known line.
  const load = useCallback(
    (since?: number) => {
      api
        .fetchRejected(since === undefined ? { limit: PAGE_LIMIT } : { since, limit: PAGE_LIMIT })
        .then((fetched) => {
          setLines((current) => {
            const known = new Set(current.map((line) => line.id));
            return [...current, ...fetched.filter((line) => !known.has(line.id))];
          });
          setError(null);
        })
        .catch((failure: unknown) => setError(failure instanceof Error ? failure.message : String(failure)))
        .finally(() => setLoading(false));
    },
    [api],
  );

  useEffect(() => load(), [load]);

  const latest = lines.length > 0 ? Math.max(...lines.map((line) => line.timestamp_ms)) : undefined;
  const newestFirst = [...lines].sort((a, b) => b.timestamp_ms - a.timestamp_ms);

  return (
    <section>
      <div className="mb-2 flex items-center justify-between">
        <h1 className="text-xl font-semibold">Lignes rejetées</h1>
        <button
          type="button"
          onClick={() => load(latest)}
          className="flex items-center gap-2 rounded bg-slate-800 px-3 py-1.5 text-sm hover:bg-slate-700"
        >
          <RefreshCw size={16} aria-hidden="true" />
          Actualiser
        </button>
      </div>
      <p className="mb-4 text-sm text-slate-400">
        Lignes de log qu'aucun parser n'a comprises : aucune détection ne les voit, elles restent ici pour que rien
        ne disparaisse sans trace.
      </p>
      {error && (
        <p role="alert" className="mb-4 rounded bg-red-950 p-3 text-red-200">
          {error}
        </p>
      )}
      {loading && <p className="text-slate-400">Chargement…</p>}
      {!loading && lines.length === 0 && (
        <p className="text-slate-400">Aucune ligne rejetée : tous les logs ont été compris.</p>
      )}
      <ol className="space-y-2">
        {newestFirst.map((line) => (
          <li key={line.id} className="rounded border border-slate-800 p-3 text-sm">
            <div className="flex flex-wrap items-center gap-3">
              <span className="font-mono text-slate-400">{formatTime(line.timestamp_ms)}</span>
              <span className="rounded bg-slate-800 px-2 py-0.5 text-xs">{sourceLabel(line.source)}</span>
              <span className="text-amber-300">{line.reason}</span>
            </div>
            <pre className="mt-2 overflow-x-auto whitespace-pre-wrap break-all text-xs text-slate-500">{line.raw}</pre>
          </li>
        ))}
      </ol>
    </section>
  );
}
