import { MOCK_ALERTS, MOCK_EVENTS, MOCK_REJECTED, MOCK_SCORE } from "../mocks/mockData";
import type { Alert, ListParams, LiveMessage, RejectedLine, ScoreReport, SiemEvent } from "../types/api";
import { API_BASE_URL, fetchAlerts, fetchEvents, fetchRejected, fetchScore, liveUrl } from "./apiClient";

export type LiveStatus = "connecting" | "open" | "closed";

export interface SiemApi {
  fetchEvents(params?: ListParams): Promise<SiemEvent[]>;
  fetchAlerts(params?: ListParams): Promise<Alert[]>;
  fetchRejected(params?: ListParams): Promise<RejectedLine[]>;
  fetchScore(): Promise<ScoreReport | null>;
  // Calls onAlert for each alert pushed live; returns the unsubscribe function.
  subscribeLive(onAlert: (alert: Alert) => void): () => void;
  // Calls onStatus now and on every change of the live connection.
  subscribeStatus(onStatus: (status: LiveStatus) => void): () => void;
}

const RECONNECT_FIRST_MS = 1000;
const RECONNECT_MAX_MS = 10000;

function parseLiveMessage(data: string): LiveMessage | null {
  try {
    const message = JSON.parse(data) as LiveMessage;
    return message.kind === "alert" ? message : null;
  } catch {
    return null;
  }
}

// One WebSocket shared by every subscriber, opened with the first one, closed
// with the last one, and reopened after a drop with a doubling delay.
function createLiveConnection(url: string, socket: typeof WebSocket) {
  const alertListeners = new Set<(alert: Alert) => void>();
  const statusListeners = new Set<(status: LiveStatus) => void>();
  let ws: WebSocket | null = null;
  let status: LiveStatus = "closed";
  let retryMs = RECONNECT_FIRST_MS;
  let retryTimer: ReturnType<typeof setTimeout> | null = null;

  const setStatus = (next: LiveStatus) => {
    status = next;
    statusListeners.forEach((listener) => listener(next));
  };
  const wanted = () => alertListeners.size + statusListeners.size > 0;

  const connect = () => {
    retryTimer = null;
    const current = new socket(url);
    ws = current;
    setStatus("connecting");
    current.onopen = () => {
      retryMs = RECONNECT_FIRST_MS;
      setStatus("open");
    };
    current.onmessage = (event: MessageEvent<string>) => {
      const message = parseLiveMessage(event.data);
      if (message) alertListeners.forEach((listener) => listener(message.data));
    };
    current.onclose = () => {
      if (ws !== current) return;
      ws = null;
      setStatus("closed");
      if (!wanted()) return;
      retryTimer = setTimeout(connect, retryMs);
      retryMs = Math.min(retryMs * 2, RECONNECT_MAX_MS);
    };
  };

  const release = () => {
    if (wanted()) return;
    if (retryTimer) clearTimeout(retryTimer);
    retryTimer = null;
    const current = ws;
    ws = null;
    current?.close();
  };

  const ensureConnected = () => {
    if (!ws && !retryTimer) connect();
  };

  return {
    subscribeLive(onAlert: (alert: Alert) => void) {
      alertListeners.add(onAlert);
      ensureConnected();
      return () => {
        alertListeners.delete(onAlert);
        release();
      };
    },
    subscribeStatus(onStatus: (status: LiveStatus) => void) {
      statusListeners.add(onStatus);
      if (ws || retryTimer) onStatus(status);
      ensureConnected();
      return () => {
        statusListeners.delete(onStatus);
        release();
      };
    },
  };
}

export function createHttpApi(baseUrl = API_BASE_URL, socket: typeof WebSocket = WebSocket): SiemApi {
  const live = createLiveConnection(liveUrl(baseUrl), socket);
  return {
    fetchEvents: (params) => fetchEvents(params, baseUrl),
    fetchAlerts: (params) => fetchAlerts(params, baseUrl),
    fetchRejected: (params) => fetchRejected(params, baseUrl),
    fetchScore: () => fetchScore(baseUrl),
    subscribeLive: live.subscribeLive,
    subscribeStatus: live.subscribeStatus,
  };
}

// Same filtering as the API: strictly newer than since, oldest first.
function page<T extends { timestamp_ms: number }>(items: T[], params: ListParams = {}): T[] {
  const newer = items.filter((item) => item.timestamp_ms > (params.since ?? 0));
  return newer.slice(0, params.limit ?? newer.length);
}

export function createMockApi(): SiemApi {
  return {
    fetchEvents: async (params) => page(MOCK_EVENTS, params),
    fetchAlerts: async (params) => page(MOCK_ALERTS, params),
    fetchRejected: async (params) => page(MOCK_REJECTED, params),
    fetchScore: async () => MOCK_SCORE,
    subscribeLive: () => () => {},
    subscribeStatus: (onStatus) => {
      onStatus("open");
      return () => {};
    },
  };
}
