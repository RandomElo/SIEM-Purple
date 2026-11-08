import { describe, expect, it } from "vitest";
import type { Alert } from "../types/api";
import { LIVE_THRESHOLD_MS, isLiveAlert } from "./liveAlerts";

function alert(lastSeenMs: number): Alert {
  return {
    id: 1,
    rule: "port_scan",
    mitre: "T1046",
    actor: "203.0.113.9",
    timestamp_ms: lastSeenMs,
    last_seen_ms: lastSeenMs,
    repeat_count: 3,
    severity: "medium",
    confidence: 0.8,
    event_ids: [1, 2, 3],
    chain_id: null,
  };
}

describe("isLiveAlert", () => {
  it("is live just after its last update", () => {
    const now = 1_000_000;
    expect(isLiveAlert(alert(now - 1000), now)).toBe(true);
  });

  it("stops being live once the threshold has passed", () => {
    const now = 1_000_000;
    expect(isLiveAlert(alert(now - LIVE_THRESHOLD_MS - 1), now)).toBe(false);
  });
});
