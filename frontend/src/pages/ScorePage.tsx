import { useCallback, useEffect, useState } from "react";
import { ChevronRight } from "lucide-react";
import { Bar, BarChart, ResponsiveContainer, Tooltip, XAxis, YAxis } from "recharts";
import { useApi } from "../api/ApiContext";
import type { ScoreReport, TechniqueAggregate, TechniqueResult } from "../types/api";
import { detectabilityBand } from "../utils/detectability";
import { formatDuration } from "../utils/format";

type ScoreState =
  | { status: "loading" }
  | { status: "ready"; report: ScoreReport | null }
  | { status: "error"; message: string };

const BAND_BAR: Record<string, string> = {
  invisible: "bg-slate-500",
  discrete: "bg-sky-400",
  repere: "bg-amber-400",
  grille: "bg-red-500",
};
const BAND_TEXT: Record<string, string> = {
  invisible: "text-slate-400",
  discrete: "text-sky-300",
  repere: "text-amber-300",
  grille: "text-red-300",
};

function Cell({ label, value, tone }: { label: string; value: number; tone: string }) {
  return (
    <div className={`rounded p-4 ${tone}`}>
      <dt className="text-sm text-slate-300">{label}</dt>
      <dd className="text-3xl font-semibold">{value}</dd>
    </div>
  );
}

function GlobalDetectability({ value }: { value: number }) {
  const band = detectabilityBand(value);
  return (
    <div className="rounded bg-slate-900 p-4">
      <dt className="text-sm text-slate-300">Détectabilité globale</dt>
      <dd className="flex items-baseline gap-2">
        <span className="text-3xl font-semibold">{Math.round(value)}</span>
        <span className={`text-sm font-medium ${BAND_TEXT[band.tone]}`}>{band.label}</span>
      </dd>
    </div>
  );
}

function meanFactor(runs: TechniqueResult[], pick: (r: TechniqueResult) => number): number {
  if (runs.length === 0) return 0;
  return runs.reduce((sum, r) => sum + pick(r), 0) / runs.length;
}

function FactorBar({ label, value }: { label: string; value: number }) {
  return (
    <div className="grid grid-cols-[110px_1fr_38px] items-center gap-2">
      <span className="text-xs text-slate-400">{label}</span>
      <div className="h-1.5 rounded-full bg-slate-800">
        <div className="h-1.5 rounded-full bg-purple-500" style={{ width: `${value * 100}%` }} />
      </div>
      <span className="text-right text-xs text-slate-400">{Math.round(value * 100)}%</span>
    </div>
  );
}

function TechniqueRow({ tech, runs }: { tech: TechniqueAggregate; runs: TechniqueResult[] }) {
  const [open, setOpen] = useState(false);
  const band = detectabilityBand(tech.d_mean);

  return (
    <div className="mb-2 overflow-hidden rounded-lg border border-slate-800 bg-slate-900">
      <button
        type="button"
        onClick={() => setOpen((o) => !o)}
        aria-expanded={open}
        className="flex w-full items-center gap-3 px-3.5 py-2.5 text-left text-sm"
      >
        <span className="min-w-0 flex-[2] truncate font-mono font-semibold">{tech.technique}</span>
        <div className="h-2 flex-[3] rounded-full bg-slate-800">
          <div
            className={`h-2 rounded-full ${BAND_BAR[band.tone]}`}
            style={{ width: `${Math.max(2, tech.d_mean)}%` }}
          />
        </div>
        <span className={`w-16 flex-none text-xs font-medium ${BAND_TEXT[band.tone]}`}>{band.label}</span>
        <span className="w-10 flex-none text-right font-mono text-xs text-slate-400">
          {Math.round(tech.d_mean)}
        </span>
        <span className="w-8 flex-none text-right text-xs text-slate-400">
          {tech.runs > 1 ? `×${tech.runs}` : ""}
        </span>
        <ChevronRight
          size={14}
          aria-hidden="true"
          className={`flex-none text-slate-500 transition-transform ${open ? "rotate-90" : ""}`}
        />
      </button>
      {open && (
        <div className="border-t border-slate-800 px-4 py-3 text-sm">
          <dl className="mb-3 grid grid-cols-[max-content_1fr] gap-x-4 gap-y-1">
            <dt className="text-slate-400">MITRE ATT&amp;CK</dt>
            <dd className="font-mono">{tech.mitre || "—"}</dd>
            <dt className="text-slate-400">Lancements</dt>
            <dd>
              {tech.runs_identified} identifié{tech.runs_identified > 1 ? "s" : ""} sur {tech.runs}
            </dd>
            <dt className="text-slate-400">Délai médian</dt>
            <dd>{formatDuration(tech.median_signal_ms)}</dd>
            {tech.unstable && (
              <>
                <dt className="text-slate-400">Stabilité</dt>
                <dd className="text-amber-300">
                  Instable : de {Math.round(tech.d_min)} à {Math.round(tech.d_max)} selon le lancement.
                </dd>
              </>
            )}
            <dt className="text-slate-400">Furtivité</dt>
            <dd>{Math.round(100 - tech.d_mean)}</dd>
          </dl>
          <div className="flex flex-col gap-1.5">
            <FactorBar label="Identification" value={meanFactor(runs, (r) => r.f_identification)} />
            <FactorBar label="Rapidité" value={meanFactor(runs, (r) => r.f_speed)} />
            <FactorBar label="Profondeur" value={meanFactor(runs, (r) => r.f_depth)} />
            <FactorBar label="Confiance" value={meanFactor(runs, (r) => r.f_confidence)} />
            <FactorBar label="Escalade" value={meanFactor(runs, (r) => r.f_escalation)} />
          </div>
        </div>
      )}
    </div>
  );
}

function ScoreReportView({ report }: { report: ScoreReport }) {
  const detected = report.by_technique.filter((result) => result.detected);
  const stealthiestFirst = [...report.techniques].sort((a, b) => a.d_mean - b.d_mean);

  return (
    <>
      <section aria-label="Matrice de confusion" className="mb-6">
        <dl className="grid grid-cols-2 gap-3 sm:grid-cols-5">
          <Cell label="Vrais positifs" value={report.true_positives} tone="bg-emerald-950" />
          <Cell label="Faux négatifs" value={report.false_negatives} tone="bg-red-950" />
          <Cell label="Faux positifs" value={report.false_positives} tone="bg-amber-950" />
          <div className="rounded bg-slate-900 p-4">
            <dt className="text-sm text-slate-300">Temps moyen de détection</dt>
            <dd className="text-3xl font-semibold">{formatDuration(report.mean_detection_ms)}</dd>
          </div>
          <GlobalDetectability value={report.global_detectability} />
        </dl>
      </section>

      {detected.length > 0 && (
        <div className="mb-6 h-56" aria-label="Temps de détection par technique">
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={detected}>
              <XAxis dataKey="technique" stroke="#94a3b8" fontSize={12} />
              <YAxis stroke="#94a3b8" fontSize={12} unit=" ms" width={70} />
              <Tooltip
                formatter={(value) => formatDuration(Number(value))}
                contentStyle={{ background: "#0f172a", border: "1px solid #334155", borderRadius: 8 }}
                labelStyle={{ color: "#cbd5e1" }}
                itemStyle={{ color: "#e2e8f0" }}
                cursor={{ fill: "rgba(148, 163, 184, 0.08)" }}
              />
              {/* No animation: the report refreshes on every alert. */}
              <Bar dataKey="detection_ms" name="Temps de détection" fill="#a855f7" isAnimationActive={false} />
            </BarChart>
          </ResponsiveContainer>
        </div>
      )}

      <h2 className="mb-1 text-xs font-semibold uppercase tracking-wide text-slate-400">
        Détectabilité par technique, la plus furtive en premier
      </h2>
      <p className="mb-3 text-xs text-slate-500">
        Un score bas (Invisible/Discrète) peut aussi vouloir dire que la technique n'a pas été relancée depuis la
        dernière remise à zéro, pas forcément une vraie détection ratée.
      </p>

      {report.truncated && (
        <p className="mb-3 rounded bg-amber-950 p-2 text-xs text-amber-200">
          Vérité terrain du jour trop volumineuse : ce score ne porte que sur les 128 premières actions.
        </p>
      )}

      {stealthiestFirst.map((tech) => (
        <TechniqueRow
          key={tech.technique}
          tech={tech}
          runs={report.by_technique.filter((r) => r.technique === tech.technique)}
        />
      ))}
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
