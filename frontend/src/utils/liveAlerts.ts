import type { Alert } from "../types/api";

// An alert counts as "live" (still going on) while it keeps being updated:
// a scan still finding new ports, a brute force still failing. Past this
// many ms without an update, it is history, not an ongoing attack.
export const LIVE_THRESHOLD_MS = 10_000;

export function isLiveAlert(alert: Alert, nowMs: number): boolean {
  return nowMs - alert.last_seen_ms < LIVE_THRESHOLD_MS;
}
