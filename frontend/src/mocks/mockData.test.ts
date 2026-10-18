import { describe, expect, it } from "vitest";
import { MOCK_ALERTS, MOCK_EVENTS, MOCK_SCORE } from "./mockData";

describe("mock data", () => {
  it("keeps events sorted oldest first with unique ids", () => {
    const times = MOCK_EVENTS.map((event) => event.timestamp_ms);
    expect(times).toEqual([...times].sort((a, b) => a - b));
    expect(new Set(MOCK_EVENTS.map((event) => event.id)).size).toBe(MOCK_EVENTS.length);
  });

  it("only references existing events from alerts", () => {
    const ids = new Set(MOCK_EVENTS.map((event) => event.id));
    for (const alert of MOCK_ALERTS) {
      for (const id of alert.event_ids) expect(ids.has(id)).toBe(true);
    }
  });

  it("contains a correlated chain and a missed technique", () => {
    expect(MOCK_ALERTS.some((alert) => alert.chain_id !== null)).toBe(true);
    expect(MOCK_SCORE.by_technique.some((result) => !result.detected)).toBe(true);
  });
});
