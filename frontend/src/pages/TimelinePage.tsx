import { RefreshCw } from "lucide-react";
import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import { Bar, BarChart, ResponsiveContainer, Tooltip, XAxis, YAxis } from "recharts";
import { useApi } from "../api/ApiContext";
import { SeverityBadge } from "../components/SeverityBadge";
import type { EventSource, SiemEvent } from "../types/api";
import { formatTime } from "../utils/format";
import { SOURCES } from "../utils/sources";

const PAGE_LIMIT = 1000;
// Events are not pushed on the WebSocket (contracts/api.md): poll for new ones.
const POLL_MS = 5000;

export function TimelinePage() {
  const api = useApi();
  const [events, setEvents] = useState<SiemEvent[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [source, setSource] = useState<EventSource | null>(null);

  // Fetches only what is newer than the latest known event.
  const load = useCallback(
    (since?: number) => {
      api
        .fetchEvents(since === undefined ? { limit: PAGE_LIMIT } : { since, limit: PAGE_LIMIT })
        .then((fetched) => {
          setEvents((current) => {
            const known = new Set(current.map((event) => event.id));
            return [...current, ...fetched.filter((event) => !known.has(event.id))];
          });
          setError(null);
        })
        .catch((failure: unknown) => setError(failure instanceof Error ? failure.message : String(failure)))
        .finally(() => setLoading(false));
    },
    [api],
  );

  const latest = events.length > 0 ? Math.max(...events.map((event) => event.timestamp_ms)) : undefined;
  const latestRef = useRef(latest);
  latestRef.current = latest;

  useEffect(() => {
    load();
    const timer = setInterval(() => load(latestRef.current), POLL_MS);
    return () => clearInterval(timer);
  }, [load]);

  const shown = events
    .filter((event) => source === null || event.source === source)
    .sort((a, b) => b.timestamp_ms - a.timestamp_ms);
  const countsBySource = useMemo(
    () =>
      SOURCES.map(({ value, label }) => ({
        label,
        count: events.filter((event) => event.source === value).length,
      })),
    [events],
  );

  return (
    <section>
      <div className="mb-4 flex items-center justify-between">
        <h1 className="text-xl font-semibold">Timeline</h1>
        <button
          type="button"
          onClick={() => load(latest)}
          className="flex items-center gap-2 rounded bg-slate-800 px-3 py-1.5 text-sm hover:bg-slate-700"
        >
          <RefreshCw size={16} aria-hidden="true" />
          Actualiser
        </button>
      </div>

      {error && (
        <p role="alert" className="mb-4 rounded bg-red-950 p-3 text-red-200">
          {error}
        </p>
      )}

      {events.length > 0 && (
        <div className="mb-4 h-40" aria-label="Événements par source">
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={countsBySource}>
              <XAxis dataKey="label" stroke="#94a3b8" fontSize={12} />
              <YAxis allowDecimals={false} stroke="#94a3b8" fontSize={12} width={40} />
              <Tooltip
                contentStyle={{ background: "#0f172a", border: "1px solid #334155", borderRadius: 8 }}
                labelStyle={{ color: "#cbd5e1" }}
                itemStyle={{ color: "#e2e8f0" }}
                cursor={{ fill: "rgba(148, 163, 184, 0.08)" }}
              />
              {/* No animation: the counts refresh every few seconds. */}
              <Bar dataKey="count" name="Événements" fill="#a855f7" isAnimationActive={false} />
            </BarChart>
          </ResponsiveContainer>
        </div>
      )}

      <div className="mb-4 flex gap-2" role="group" aria-label="Filtrer par source">
        {SOURCES.map(({ value, label }) => (
          <button
            key={value}
            type="button"
            aria-pressed={source === value}
            onClick={() => setSource(source === value ? null : value)}
            className={`rounded px-3 py-1 text-sm ${
              source === value ? "bg-purple-700 text-white" : "bg-slate-800 text-slate-300"
            }`}
          >
            {label}
          </button>
        ))}
      </div>

      {loading && <p className="text-slate-400">Chargement…</p>}
      {!loading && events.length === 0 && <p className="text-slate-400">Aucun événement reçu.</p>}

      <ol className="space-y-2">
        {shown.map((event) => (
          <li key={event.id} className="rounded border border-slate-800 p-3 text-sm">
            <div className="flex flex-wrap items-center gap-3">
              <span className="font-mono text-slate-400">{formatTime(event.timestamp_ms)}</span>
              <span className="font-mono">{event.type}</span>
              <SeverityBadge severity={event.severity} />
              <span className="text-slate-300">
                {event.actor} → {event.target}
              </span>
            </div>
            <pre className="mt-2 overflow-x-auto whitespace-pre-wrap break-all text-xs text-slate-500">
              {event.raw}
            </pre>
          </li>
        ))}
      </ol>
    </section>
  );
}
