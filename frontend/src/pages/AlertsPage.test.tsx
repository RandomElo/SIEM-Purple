import { act, screen } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { describe, expect, it, vi } from "vitest";
import { MOCK_ALERTS } from "../mocks/mockData";
import { createFakeApi } from "../test/fakeApi";
import { renderWithApi } from "../test/renderWithApi";
import { AlertsPage } from "./AlertsPage";

describe("AlertsPage", () => {
  it("explains what the × count means, visibly, not only on hover", async () => {
    const fake = createFakeApi({ fetchAlerts: async () => MOCK_ALERTS });

    renderWithApi(<AlertsPage />, fake.api);

    expect(await screen.findByText(/× = nombre de répétitions/)).toBeInTheDocument();
  });

  it("lists alerts newest first, with the detail collapsed by default", async () => {
    const fake = createFakeApi({ fetchAlerts: async () => MOCK_ALERTS });

    renderWithApi(<AlertsPage />, fake.api);

    const rows = await screen.findAllByRole("button", { name: /suspicious_process|ssh_bruteforce|port_scan/ });
    expect(rows).toHaveLength(3);
    // newest (suspicious_process) first
    expect(rows[0]).toHaveTextContent("suspicious_process");
    expect(rows[2]).toHaveTextContent("port_scan");
    expect(screen.queryByText("T1046")).not.toBeInTheDocument();
  });

  it("opens the detail (MITRE, confidence, chain) when a row is clicked", async () => {
    const user = userEvent.setup();
    const fake = createFakeApi({ fetchAlerts: async () => MOCK_ALERTS });
    renderWithApi(<AlertsPage />, fake.api);

    const portScanRow = await screen.findByRole("button", { name: /port_scan/ });
    await user.click(portScanRow);

    expect(screen.getByText("T1046")).toBeInTheDocument();
    expect(screen.getByText("Chaîne 1")).toBeInTheDocument();
    expect(screen.getByText(/ports différents sondés rapidement/)).toBeInTheDocument();
  });

  it("shows an alert pushed live", async () => {
    const fake = createFakeApi();
    renderWithApi(<AlertsPage />, fake.api);
    await screen.findByText("Aucune alerte pour l'instant.");

    act(() => fake.pushLive(MOCK_ALERTS[1]));

    expect(screen.getByText("ssh_bruteforce")).toBeInTheDocument();
    expect(screen.queryByText("Aucune alerte pour l'instant.")).not.toBeInTheDocument();
  });

  it("shows the loading error", async () => {
    const fake = createFakeApi({
      fetchAlerts: async () => {
        throw new Error("network down");
      },
    });

    renderWithApi(<AlertsPage />, fake.api);

    expect(await screen.findByRole("alert")).toHaveTextContent("network down");
  });

  it("puts a still-updating alert in the En cours section", async () => {
    vi.useFakeTimers();
    vi.setSystemTime(1_000_000);
    const live = { ...MOCK_ALERTS[0], last_seen_ms: 999_500 };
    const fake = createFakeApi({ fetchAlerts: async () => [live] });

    renderWithApi(<AlertsPage />, fake.api);
    await act(async () => {});

    expect(screen.getByText("En cours")).toBeInTheDocument();
    vi.useRealTimers();
  });

  it("has no En cours section once nothing is still updating", async () => {
    vi.useFakeTimers();
    vi.setSystemTime(1_000_000);
    const stale = { ...MOCK_ALERTS[0], last_seen_ms: 1_000 };
    const fake = createFakeApi({ fetchAlerts: async () => [stale] });

    renderWithApi(<AlertsPage />, fake.api);
    await act(async () => {});

    expect(screen.queryByText("En cours")).not.toBeInTheDocument();
    vi.useRealTimers();
  });
});
