import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";
import { MOCK_ALERTS, MOCK_EVENTS, MOCK_REJECTED, MOCK_SCORE } from "../mocks/mockData";
import type { Alert } from "../types/api";
import { createHttpApi, createMockApi, type LiveStatus } from "./siemApi";

class FakeWebSocket {
  static instances: FakeWebSocket[] = [];
  onopen: (() => void) | null = null;
  onclose: (() => void) | null = null;
  onmessage: ((message: { data: string }) => void) | null = null;
  closed = false;
  readonly url: string;
  constructor(url: string) {
    this.url = url;
    FakeWebSocket.instances.push(this);
  }
  close() {
    this.closed = true;
  }
  open() {
    this.onopen?.();
  }
  drop() {
    this.onclose?.();
  }
  receive(data: unknown) {
    this.onmessage?.({ data: JSON.stringify(data) });
  }
}

const alert: Alert = {
  id: 8,
  rule: "port_scan",
  mitre: "T1046",
  actor: "203.0.113.9",
  timestamp_ms: 1760440020000,
  last_seen_ms: 1760440020000,
  repeat_count: 1,
  severity: "medium",
  confidence: 0.6,
  event_ids: [4],
  chain_id: null,
};

function httpApi() {
  return createHttpApi("http://siem.test:8080", FakeWebSocket as unknown as typeof WebSocket);
}

const lastSocket = () => FakeWebSocket.instances.at(-1)!;

describe("createHttpApi live connection", () => {
  beforeEach(() => {
    FakeWebSocket.instances = [];
    vi.useFakeTimers();
  });
  afterEach(() => vi.useRealTimers());

  it("forwards each live alert and ignores other messages", () => {
    const api = httpApi();
    const onAlert = vi.fn();

    api.subscribeLive(onAlert);
    lastSocket().receive({ kind: "alert", data: alert });
    lastSocket().receive({ kind: "unknown", data: {} });
    lastSocket().onmessage?.({ data: "not json" });

    expect(lastSocket().url).toBe("ws://siem.test:8080/ws/live");
    expect(onAlert).toHaveBeenCalledTimes(1);
    expect(onAlert).toHaveBeenCalledWith(alert);
  });

  it("shares one socket and closes it when the last subscriber leaves", () => {
    const api = httpApi();
    const first = vi.fn();
    const second = vi.fn();

    const leaveFirst = api.subscribeLive(first);
    const leaveSecond = api.subscribeLive(second);
    lastSocket().receive({ kind: "alert", data: alert });

    expect(FakeWebSocket.instances).toHaveLength(1);
    expect(first).toHaveBeenCalledWith(alert);
    expect(second).toHaveBeenCalledWith(alert);
    leaveFirst();
    expect(lastSocket().closed).toBe(false);
    leaveSecond();
    expect(lastSocket().closed).toBe(true);
  });

  it("reports the connection status", () => {
    const api = httpApi();
    const statuses: LiveStatus[] = [];

    api.subscribeStatus((status) => statuses.push(status));
    lastSocket().open();
    lastSocket().drop();

    expect(statuses).toEqual(["connecting", "open", "closed"]);
  });

  it("reconnects with a growing delay, reset once connected", () => {
    const api = httpApi();
    api.subscribeLive(vi.fn());

    lastSocket().drop();
    vi.advanceTimersByTime(999);
    expect(FakeWebSocket.instances).toHaveLength(1);
    vi.advanceTimersByTime(1);
    expect(FakeWebSocket.instances).toHaveLength(2);

    lastSocket().drop();
    vi.advanceTimersByTime(1999);
    expect(FakeWebSocket.instances).toHaveLength(2);
    vi.advanceTimersByTime(1);
    expect(FakeWebSocket.instances).toHaveLength(3);

    lastSocket().open();
    lastSocket().drop();
    vi.advanceTimersByTime(1000);
    expect(FakeWebSocket.instances).toHaveLength(4);
  });

  it("caps the reconnection delay at ten seconds", () => {
    const api = httpApi();
    api.subscribeLive(vi.fn());

    for (let i = 0; i < 6; i++) {
      lastSocket().drop();
      vi.advanceTimersByTime(10000);
    }

    expect(FakeWebSocket.instances).toHaveLength(7);
  });

  it("stops reconnecting once nobody listens", () => {
    const api = httpApi();
    const leave = api.subscribeLive(vi.fn());

    lastSocket().drop();
    leave();
    vi.advanceTimersByTime(60000);

    expect(FakeWebSocket.instances).toHaveLength(1);
  });
});

describe("createHttpApi REST", () => {
  it("fetches through the REST client", async () => {
    const fetchSpy = vi.spyOn(globalThis, "fetch").mockImplementation(async () => new Response("[]"));
    const api = httpApi();

    await api.fetchAlerts({ since: 5 });
    await api.fetchRejected({ limit: 2 });

    expect(fetchSpy).toHaveBeenCalledWith("http://siem.test:8080/api/alerts?since=5");
    expect(fetchSpy).toHaveBeenCalledWith("http://siem.test:8080/api/rejected?limit=2");
  });
});

describe("createMockApi", () => {
  it("serves the contract-shaped mock data", async () => {
    const api = createMockApi();

    await expect(api.fetchEvents()).resolves.toEqual(MOCK_EVENTS);
    await expect(api.fetchAlerts()).resolves.toEqual(MOCK_ALERTS);
    await expect(api.fetchRejected()).resolves.toEqual(MOCK_REJECTED);
    await expect(api.fetchScore()).resolves.toEqual(MOCK_SCORE);
  });

  it("filters by since and limit like the API", async () => {
    const api = createMockApi();
    const since = MOCK_EVENTS[1].timestamp_ms;

    const events = await api.fetchEvents({ since, limit: 1 });

    expect(events).toHaveLength(1);
    expect(events[0].timestamp_ms).toBeGreaterThan(since);
  });

  it("reports an always open live connection", () => {
    const api = createMockApi();
    const onStatus = vi.fn();

    api.subscribeStatus(onStatus)();
    api.subscribeLive(vi.fn())();

    expect(onStatus).toHaveBeenCalledWith("open");
  });
});
