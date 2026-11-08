import { act, screen, within } from "@testing-library/react";
import { describe, expect, it, vi } from "vitest";
import type { Alert } from "../types/api";
import { createFakeApi } from "../test/fakeApi";
import { renderWithApi } from "../test/renderWithApi";
import { OverviewPage } from "./OverviewPage";

function makeAlert(overrides: Partial<Alert>): Alert {
  return {
    id: 1,
    rule: "port_scan",
    mitre: "T1046",
    actor: "203.0.113.9",
    timestamp_ms: 1_000_000,
    last_seen_ms: 1_000_000,
    repeat_count: 1,
    severity: "medium",
    confidence: 0.8,
    event_ids: [1],
    chain_id: null,
    ...overrides,
  };
}

describe("OverviewPage", () => {
  it("shows the total alert count and the high-severity count", async () => {
    const alerts = [
      makeAlert({ id: 1, severity: "high" }),
      makeAlert({ id: 2, severity: "medium" }),
      makeAlert({ id: 3, severity: "high" }),
    ];
    const fake = createFakeApi({ fetchAlerts: async () => alerts });

    renderWithApi(<OverviewPage />, fake.api);

    const total = await screen.findByText("Alertes");
    expect(within(total.parentElement!).getByText("3")).toBeInTheDocument();
    const high = screen.getByText("Sévérité haute");
    expect(within(high.parentElement!).getByText("2")).toBeInTheDocument();
  });

  it("shows a live banner for an alert still being updated right now", async () => {
    vi.useFakeTimers();
    vi.setSystemTime(1_000_000);
    const live = makeAlert({ id: 1, rule: "port_scan", actor: "203.0.113.9", last_seen_ms: 999_500 });
    const fake = createFakeApi({ fetchAlerts: async () => [live] });

    renderWithApi(<OverviewPage />, fake.api);
    await act(async () => {});

    expect(screen.getByText(/attaque en cours/)).toBeInTheDocument();
    expect(screen.getByText(/port_scan/)).toBeInTheDocument();
    vi.useRealTimers();
  });

  it("shows no live banner once every alert has gone quiet", async () => {
    vi.useFakeTimers();
    vi.setSystemTime(1_000_000);
    const stale = makeAlert({ id: 1, last_seen_ms: 1_000 });
    const fake = createFakeApi({ fetchAlerts: async () => [stale] });

    renderWithApi(<OverviewPage />, fake.api);
    await act(async () => {});

    expect(screen.queryByText(/attaque en cours/)).not.toBeInTheDocument();
    vi.useRealTimers();
  });
});
