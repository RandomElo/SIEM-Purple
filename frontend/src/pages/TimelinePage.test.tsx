import { screen, waitFor } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { describe, expect, it, vi } from "vitest";
import { MOCK_EVENTS } from "../mocks/mockData";
import type { SiemEvent } from "../types/api";
import { createFakeApi } from "../test/fakeApi";
import { renderWithApi } from "../test/renderWithApi";
import { TimelinePage } from "./TimelinePage";

describe("TimelinePage", () => {
  it("lists events newest first with their raw line", async () => {
    const fake = createFakeApi({ fetchEvents: async () => MOCK_EVENTS });

    renderWithApi(<TimelinePage />, fake.api);

    const items = await screen.findAllByRole("listitem");
    expect(items).toHaveLength(MOCK_EVENTS.length);
    expect(items[0]).toHaveTextContent("new_process");
    expect(items[0]).toHaveTextContent("exec /usr/bin/curl");
    expect(items.at(-1)).toHaveTextContent("port_scan");
  });

  it("filters events by source", async () => {
    const user = userEvent.setup();
    const fake = createFakeApi({ fetchEvents: async () => MOCK_EVENTS });
    renderWithApi(<TimelinePage />, fake.api);
    await screen.findAllByRole("listitem");

    await user.click(screen.getByRole("button", { name: "Web" }));

    const items = screen.getAllByRole("listitem");
    expect(items).toHaveLength(1);
    expect(items[0]).toHaveTextContent("http_request");
    expect(screen.getByRole("button", { name: "Web" })).toHaveAttribute("aria-pressed", "true");
  });

  it("refreshes with since set to the latest known event", async () => {
    const user = userEvent.setup();
    const newer: SiemEvent = { ...MOCK_EVENTS[0], id: 99, timestamp_ms: 1760440099000, type: "outbound_conn" };
    const fetchEvents = vi
      .fn()
      .mockResolvedValueOnce(MOCK_EVENTS)
      .mockResolvedValueOnce([newer]);
    const fake = createFakeApi({ fetchEvents });
    renderWithApi(<TimelinePage />, fake.api);
    await screen.findAllByRole("listitem");

    await user.click(screen.getByRole("button", { name: /Actualiser/ }));

    await waitFor(() => expect(screen.getAllByRole("listitem")).toHaveLength(MOCK_EVENTS.length + 1));
    expect(fetchEvents).toHaveBeenLastCalledWith({ since: MOCK_EVENTS.at(-1)!.timestamp_ms, limit: 1000 });
    expect(screen.getAllByRole("listitem")[0]).toHaveTextContent("outbound_conn");
  });

  it("polls for newer events every five seconds and stops on unmount", async () => {
    vi.useFakeTimers({ shouldAdvanceTime: true });
    try {
      const fetchEvents = vi.fn().mockResolvedValueOnce(MOCK_EVENTS).mockResolvedValue([]);
      const fake = createFakeApi({ fetchEvents });
      const { unmount } = renderWithApi(<TimelinePage />, fake.api);
      await screen.findAllByRole("listitem");

      await vi.advanceTimersByTimeAsync(5000);

      expect(fetchEvents).toHaveBeenCalledTimes(2);
      expect(fetchEvents).toHaveBeenLastCalledWith({ since: MOCK_EVENTS.at(-1)!.timestamp_ms, limit: 1000 });
      unmount();
      await vi.advanceTimersByTimeAsync(20000);
      expect(fetchEvents).toHaveBeenCalledTimes(2);
    } finally {
      vi.useRealTimers();
    }
  });

  it("shows an empty state", async () => {
    const fake = createFakeApi();

    renderWithApi(<TimelinePage />, fake.api);

    expect(await screen.findByText("Aucun événement reçu.")).toBeInTheDocument();
  });
});
