// Shown in the viewer's local time (not UTC, even though the contract's
// timestamps are UTC): a raw UTC clock with no label read as wrong to Eloi.
export function formatTime(timestampMs: number): string {
  return new Date(timestampMs).toLocaleTimeString("fr-FR", {
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
  });
}

// Compact form (no seconds) for summary lists (alerts, overview), French
// style ("09h06"); the precise time with seconds stays in formatTime for
// detail views where ordering close events actually matters.
export function formatShortTime(timestampMs: number): string {
  const d = new Date(timestampMs);
  const pad = (n: number) => n.toString().padStart(2, "0");
  return `${pad(d.getHours())}h${pad(d.getMinutes())}`;
}

export function formatDuration(ms: number | null): string {
  if (ms === null) return "-";
  if (ms < 1000) return `${ms} ms`;
  if (ms < 60000) return `${(ms / 1000).toLocaleString("fr-FR", { maximumFractionDigits: 1 })} s`;
  const minutes = Math.floor(ms / 60000);
  const seconds = Math.round((ms % 60000) / 1000);
  return `${minutes} min ${seconds} s`;
}
