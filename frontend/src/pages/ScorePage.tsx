import { useCallback, useEffect, useState } from "react";
import { Bar, BarChart, ResponsiveContainer, Tooltip, XAxis, YAxis } from "recharts";
import { useApi } from "../api/ApiContext";
import type { ScoreReport } from "../types/api";
import { formatDuration } from "../utils/format";

type ScoreState =
  | { status: "loading" }
  | { status: "ready"; report: ScoreReport | null }
  | { status: "error"; message: string };

function Cell({ label, value, tone }: { label: string; value: number; tone: string }) {
  return (
    <div className={`rounded p-4 ${tone}`}>
      <dt className="text-sm text-slate-300">{label}</dt>
      <dd className="text-3xl font-semibold">{value}</dd>
    </div>
  );
}

function ScoreReportView({ report }: { report: ScoreReport }) {
  const detected = report.by_technique.filter((result) => result.detected);
  return (
    <>
      <section aria-label="Matrice de confusion" className="mb-6">
        <dl className="grid grid-cols-2 gap-3 sm:grid-cols-4">
          <Cell label="Vrais positifs" value={report.true_positives} tone="bg-emerald-950" />
          <Cell label="Faux négatifs" value={report.false_negatives} tone="bg-red-950" />
          <Cell label="Faux positifs" value={report.false_positives} tone="bg-amber-950" />
          <div className="rounded bg-slate-900 p-4">
            <dt className="text-sm text-slate-300">Temps moyen de détection</dt>
            <dd className="text-3xl font-semibold">{formatDuration(report.mean_detection_ms)}</dd>
          </div>
        </dl>
      </section>

      {detected.length > 0 && (
        <div className="mb-6 h-56" aria-label="Temps de détection par technique">
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={detected}>
              <XAxis dataKey="technique" stroke="#94a3b8" fontSize={12} />
              <YAxis stroke="#94a3b8" fontSize={12} unit=" ms" width={70} />
              <Tooltip formatter={(value) => formatDuration(Number(value))} />
              {/* No animation: the report refreshes on every alert. */}
              <Bar dataKey="detection_ms" name="Temps de détection" fill="#a855f7" isAnimationActive={false} />
            </BarChart>
          </ResponsiveContainer>
        </div>
      )}

      <table className="w-full text-left text-sm">
        <thead className="text-slate-400">
          <tr>
            <th className="py-2">Technique</th>
            <th>Résultat</th>
            <th>Temps de détection</th>
          </tr>
        </thead>
        <tbody>
          {report.by_technique.map((result) => (
            <tr key={result.technique} className="border-t border-slate-800">
              <td className="py-2 font-mono">{result.technique}</td>
              <td className={result.detected ? "text-emerald-300" : "text-red-300"}>
                {result.detected ? "Détectée" : "Passée sous le radar"}
              </td>
              <td>{formatDuration(result.detection_ms)}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </>
  );
}

export function ScorePage() {
  const api = useApi();
  const [state, setState] = useState<ScoreState>({ status: "loading" });

  const load = useCallback(() => {
    api
      .fetchScore()
      .then((report) => setState({ status: "ready", report }))
      .catch((error: unknown) =>
        setState({ status: "error", message: error instanceof Error ? error.message : String(error) }),
      );
  }, [api]);

  // The scorer reruns on every alert: refresh the report each time one arrives.
  useEffect(() => {
    load();
    return api.subscribeLive(load);
  }, [api, load]);

  return (
    <section>
      <h1 className="mb-4 text-xl font-semibold">Score</h1>
      {state.status === "loading" && <p className="text-slate-400">Chargement…</p>}
      {state.status === "error" && (
        <p role="alert" className="rounded bg-red-950 p-3 text-red-200">
          {state.message}
        </p>
      )}
      {state.status === "ready" && state.report === null && (
        <p className="text-slate-400">Le score n'est pas encore calculé : il le sera à la première alerte.</p>
      )}
      {state.status === "ready" && state.report !== null && <ScoreReportView report={state.report} />}
    </section>
  );
}
