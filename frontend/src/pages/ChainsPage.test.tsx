import { act, screen, within } from "@testing-library/react";
import { describe, expect, it } from "vitest";
import { MOCK_ALERTS } from "../mocks/mockData";
import type { Alert } from "../types/api";
import { createFakeApi } from "../test/fakeApi";
import { renderWithApi } from "../test/renderWithApi";
import { ChainsPage } from "./ChainsPage";

describe("ChainsPage", () => {
  it("groups correlated alerts by chain in chronological order", async () => {
    const fake = createFakeApi({ fetchAlerts: async () => [...MOCK_ALERTS].reverse() });

    renderWithApi(<ChainsPage />, fake.api);

    const chain = await screen.findByRole("article", { name: "Chaîne 1" });
    const steps = within(chain).getAllByRole("listitem");
    expect(steps.map((step) => step.textContent)).toEqual([
      expect.stringContaining("port_scan"),
      expect.stringContaining("ssh_bruteforce"),
    ]);
    expect(within(chain).getByText("Haute")).toBeInTheDocument();
    expect(screen.queryByText("suspicious_process")).not.toBeInTheDocument();
  });

  it("adds a live alert to its chain", async () => {
    const fake = createFakeApi({ fetchAlerts: async () => MOCK_ALERTS });
    renderWithApi(<ChainsPage />, fake.api);
    await screen.findByRole("article", { name: "Chaîne 1" });
    const followUp: Alert = { ...MOCK_ALERTS[0], id: 10, rule: "data_exfil", timestamp_ms: 1760440030000 };

    act(() => fake.pushLive(followUp));

    const chain = screen.getByRole("article", { name: "Chaîne 1" });
    expect(within(chain).getAllByRole("listitem").at(-1)).toHaveTextContent("data_exfil");
  });

  it("shows an empty state without correlated alerts", async () => {
    const fake = createFakeApi({ fetchAlerts: async () => [MOCK_ALERTS[2]] });

    renderWithApi(<ChainsPage />, fake.api);

    expect(await screen.findByText("Aucune chaîne d'attaque corrélée.")).toBeInTheDocument();
  });
});
