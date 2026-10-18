import { act, renderHook, waitFor } from "@testing-library/react";
import type { ReactNode } from "react";
import { describe, expect, it } from "vitest";
import { ApiProvider } from "../api/ApiContext";
import { MOCK_ALERTS } from "../mocks/mockData";
import { createFakeApi } from "../test/fakeApi";
import { useLiveAlerts } from "./useLiveAlerts";

function wrapperFor(fake: ReturnType<typeof createFakeApi>) {
  return ({ children }: { children: ReactNode }) => <ApiProvider api={fake.api}>{children}</ApiProvider>;
}

describe("useLiveAlerts", () => {
  it("loads the stored alerts first", async () => {
    const fake = createFakeApi({ fetchAlerts: async () => MOCK_ALERTS });

    const { result } = renderHook(() => useLiveAlerts(), { wrapper: wrapperFor(fake) });

    expect(result.current.loading).toBe(true);
    await waitFor(() => expect(result.current.loading).toBe(false));
    expect(result.current.alerts).toEqual(MOCK_ALERTS);
    expect(result.current.error).toBeNull();
  });

  it("appends live alerts and ignores duplicates", async () => {
    const fake = createFakeApi({ fetchAlerts: async () => [MOCK_ALERTS[0]] });
    const { result } = renderHook(() => useLiveAlerts(), { wrapper: wrapperFor(fake) });
    await waitFor(() => expect(result.current.loading).toBe(false));

    act(() => {
      fake.pushLive(MOCK_ALERTS[1]);
      fake.pushLive(MOCK_ALERTS[1]);
      fake.pushLive(MOCK_ALERTS[0]);
    });

    expect(result.current.alerts.map((alert) => alert.id)).toEqual([1, 2]);
  });

  it("reports a loading error", async () => {
    const fake = createFakeApi({
      fetchAlerts: async () => {
        throw new Error("network down");
      },
    });

    const { result } = renderHook(() => useLiveAlerts(), { wrapper: wrapperFor(fake) });

    await waitFor(() => expect(result.current.error).toBe("network down"));
    expect(result.current.loading).toBe(false);
  });

  it("unsubscribes on unmount", async () => {
    const fake = createFakeApi();
    const { unmount, result } = renderHook(() => useLiveAlerts(), { wrapper: wrapperFor(fake) });
    await waitFor(() => expect(result.current.loading).toBe(false));

    unmount();

    expect(fake.unsubscribe).toHaveBeenCalled();
  });
});
