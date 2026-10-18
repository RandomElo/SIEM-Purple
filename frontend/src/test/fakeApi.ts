import { vi } from "vitest";
import type { LiveStatus, SiemApi } from "../api/siemApi";
import type { Alert } from "../types/api";

// Test double of SiemApi: resolves the given data and lets the test push live
// alerts (`pushLive`) and connection changes (`setStatus`).
export function createFakeApi(overrides: Partial<SiemApi> = {}) {
  let listener: ((alert: Alert) => void) | null = null;
  const statusListeners = new Set<(status: LiveStatus) => void>();
  let status: LiveStatus = "open";
  const unsubscribe = vi.fn(() => {
    listener = null;
  });
  const api: SiemApi = {
    fetchEvents: vi.fn(async () => []),
    fetchAlerts: vi.fn(async () => []),
    fetchRejected: vi.fn(async () => []),
    fetchScore: vi.fn(async () => null),
    subscribeLive: vi.fn((onAlert: (alert: Alert) => void) => {
      listener = onAlert;
      return unsubscribe;
    }),
    subscribeStatus: vi.fn((onStatus: (status: LiveStatus) => void) => {
      statusListeners.add(onStatus);
      onStatus(status);
      return () => statusListeners.delete(onStatus);
    }),
    ...overrides,
  };
  return {
    api,
    unsubscribe,
    pushLive(alert: Alert) {
      listener?.(alert);
    },
    setStatus(next: LiveStatus) {
      status = next;
      statusListeners.forEach((onStatus) => onStatus(next));
    },
  };
}
