import { describe, expect, it, vi } from "vitest";
import { ApiError, fetchAlerts, fetchEvents, fetchRejected, fetchScore, liveUrl } from "./apiClient";

const BASE = "http://siem.test:8080";

function mockFetch(status: number, body: unknown) {
  return vi.spyOn(globalThis, "fetch").mockResolvedValue(
    new Response(JSON.stringify(body), {
      status,
      headers: { "Content-Type": "application/json" },
    }),
  );
}

const event = {
  id: 1,
  timestamp_ms: 1760440001000,
  source: "auth",
  type: "auth_fail",
  actor: "10.10.0.66",
  target: "cible-ssh",
  severity: "low",
  raw: "...",
  details: {},
};

const alert = {
  id: 7,
  rule: "ssh_bruteforce",
  mitre: "T1110.001",
  actor: "203.0.113.5",
  timestamp_ms: 1760440012000,
  last_seen_ms: 1760440012000,
  repeat_count: 1,
  severity: "high",
  confidence: 0.9,
  event_ids: [1, 2, 3],
  chain_id: null,
};

describe("fetchEvents", () => {
  it("requests /api/events with since and limit and returns the events", async () => {
    const fetchSpy = mockFetch(200, [event]);

    const events = await fetchEvents({ since: 1760440000000, limit: 50 }, BASE);

    expect(fetchSpy).toHaveBeenCalledWith(`${BASE}/api/events?since=1760440000000&limit=50`);
    expect(events).toEqual([event]);
  });

  it("omits absent parameters", async () => {
    const fetchSpy = mockFetch(200, []);

    await fetchEvents({}, BASE);

    expect(fetchSpy).toHaveBeenCalledWith(`${BASE}/api/events`);
  });

  it("throws an ApiError carrying the server message", async () => {
    mockFetch(400, { error: "invalid since" });

    const failure = fetchEvents({ since: -1 }, BASE);

    await expect(failure).rejects.toBeInstanceOf(ApiError);
    await expect(failure).rejects.toMatchObject({ status: 400, message: "invalid since" });
  });
});

describe("fetchAlerts", () => {
  it("requests /api/alerts with since", async () => {
    const fetchSpy = mockFetch(200, [alert]);

    const alerts = await fetchAlerts({ since: 10 }, BASE);

    expect(fetchSpy).toHaveBeenCalledWith(`${BASE}/api/alerts?since=10`);
    expect(alerts).toEqual([alert]);
  });
});

describe("fetchRejected", () => {
  it("requests /api/rejected with since and limit", async () => {
    const line = { id: 4, timestamp_ms: 1760440003000, source: "auth", raw: "?", reason: "unknown auth.log line" };
    const fetchSpy = mockFetch(200, [line]);

    const lines = await fetchRejected({ since: 3, limit: 10 }, BASE);

    expect(fetchSpy).toHaveBeenCalledWith(`${BASE}/api/rejected?since=3&limit=10`);
    expect(lines).toEqual([line]);
  });
});

describe("fetchScore", () => {
  it("returns the score report", async () => {
    const report = {
      true_positives: 4,
      false_negatives: 2,
      false_positives: 1,
      mean_detection_ms: 8200,
      by_technique: [{ technique: "ssh_bruteforce", detected: true, detection_ms: 12000 }],
    };
    mockFetch(200, report);

    await expect(fetchScore(BASE)).resolves.toEqual(report);
  });

  it("returns null while the score is not computed yet", async () => {
    mockFetch(503, { error: "score not computed yet" });

    await expect(fetchScore(BASE)).resolves.toBeNull();
  });
});

describe("liveUrl", () => {
  it("turns the http base into the ws live endpoint", () => {
    expect(liveUrl("http://localhost:8080")).toBe("ws://localhost:8080/ws/live");
    expect(liveUrl("https://siem.example/")).toBe("wss://siem.example/ws/live");
  });
});
