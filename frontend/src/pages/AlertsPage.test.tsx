import { act, screen, within } from "@testing-library/react";
import { describe, expect, it } from "vitest";
import { MOCK_ALERTS } from "../mocks/mockData";
import { createFakeApi } from "../test/fakeApi";
import { renderWithApi } from "../test/renderWithApi";
import { AlertsPage } from "./AlertsPage";

describe("AlertsPage", () => {
  it("lists alerts newest first with rule, severity, confidence and events", async () => {
    const fake = createFakeApi({ fetchAlerts: async () => MOCK_ALERTS });

    renderWithApi(<AlertsPage />, fake.api);

    const rows = await screen.findAllByRole("row");
    // header + 3 alerts
    expect(rows).toHaveLength(4);
    const first = within(rows[1]);
    expect(first.getByText("suspicious_process")).toBeInTheDocument();
    expect(first.getByText("Faible")).toBeInTheDocument();
    expect(first.getByText("30 %")).toBeInTheDocument();
    const last = within(rows[3]);
    expect(last.getByText("port_scan")).toBeInTheDocument();
    expect(last.getByText("Chaîne 1")).toBeInTheDocument();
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
});
