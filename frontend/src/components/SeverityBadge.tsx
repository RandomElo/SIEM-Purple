import type { Severity } from "../types/api";

const STYLES: Record<Severity, { label: string; className: string }> = {
  info: { label: "Info", className: "bg-slate-700 text-slate-200" },
  low: { label: "Faible", className: "bg-sky-900 text-sky-200" },
  medium: { label: "Moyenne", className: "bg-amber-900 text-amber-200" },
  high: { label: "Haute", className: "bg-red-900 text-red-200" },
};

export function SeverityBadge({ severity }: { severity: Severity }) {
  const style = STYLES[severity];
  return (
    <span
      data-severity={severity}
      className={`inline-block rounded px-2 py-0.5 text-xs font-medium ${style.className}`}
    >
      {style.label}
    </span>
  );
}
