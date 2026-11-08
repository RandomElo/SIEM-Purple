import { act, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { describe, expect, it } from "vitest";
import { MOCK_ALERTS, MOCK_SCORE } from "../mocks/mockData";
import { createFakeApi } from "../test/fakeApi";
import { renderWithApi } from "../test/renderWithApi";
import { ScorePage } from "./ScorePage";

describe("ScorePage", () => {
  it("shows the confusion matrix and the mean detection time", async () => {
    const fake = createFakeApi({ fetchScore: async () => MOCK_SCORE });

    renderWithApi(<ScorePage />, fake.api);

    const matrix = await screen.findByRole("region", { name: "Matrice de confusion" });
    expect(within(matrix).getByText("Vrais positifs").nextSibling).toHaveTextContent("2");
    expect(within(matrix).getByText("Faux négatifs").nextSibling).toHaveTextContent("1");
    expect(within(matrix).getByText("Faux positifs").nextSibling).toHaveTextContent("1");
    expect(screen.getByText("2,8 s")).toBeInTheDocument();
  });

  it("shows the global detectability and its band", async () => {
    const fake = createFakeApi({ fetchScore: async () => MOCK_SCORE });

    renderWithApi(<ScorePage />, fake.api);

    const matrix = await screen.findByRole("region", { name: "Matrice de confusion" });
    expect(within(matrix).getByText("53")).toBeInTheDocument();
    expect(within(matrix).getByText("Repérée")).toBeInTheDocument();
  });

  it("lists techniques stealthiest first, each with its band", async () => {
    const fake = createFakeApi({ fetchScore: async () => MOCK_SCORE });

    renderWithApi(<ScorePage />, fake.api);

    const rows = await screen.findAllByRole("button", { name: /port_scan|ssh_bruteforce|dir_enum/ });
    expect(rows.map((r) => r.textContent)).toEqual([
      expect.stringContaining("dir_enum"),
      expect.stringContaining("port_scan"),
      expect.stringContaining("ssh_bruteforce"),
    ]);
    expect(within(rows[0]).getByText("Invisible")).toBeInTheDocument();
    expect(within(rows[2]).getByText("Grillée")).toBeInTheDocument();
  });

  it("opens the factor breakdown when a technique is clicked", async () => {
    const user = userEvent.setup();
    const fake = createFakeApi({ fetchScore: async () => MOCK_SCORE });
    renderWithApi(<ScorePage />, fake.api);

    const row = await screen.findByRole("button", { name: /ssh_bruteforce/ });
    await user.click(row);

    expect(screen.getByText("T1110.001")).toBeInTheDocument();
    expect(screen.getByText(/Identification/)).toBeInTheDocument();
    expect(screen.getByText(/Rapidité/)).toBeInTheDocument();
    expect(screen.getByText(/Profondeur/)).toBeInTheDocument();
    expect(screen.getByText(/Escalade/)).toBeInTheDocument();
  });

  it("explains that a missed technique may just not have been run again recently", async () => {
    const fake = createFakeApi({ fetchScore: async () => MOCK_SCORE });

    renderWithApi(<ScorePage />, fake.api);

    expect(await screen.findByText(/n'a pas été relancée depuis/)).toBeInTheDocument();
  });

  it("says when the score is not computed yet", async () => {
    const fake = createFakeApi({ fetchScore: async () => null });

    renderWithApi(<ScorePage />, fake.api);

    expect(await screen.findByText(/pas encore calculé/)).toBeInTheDocument();
  });

  it("refreshes the score when a live alert arrives", async () => {
    let calls = 0;
    const fake = createFakeApi({
      fetchScore: async () => {
        calls++;
        return MOCK_SCORE;
      },
    });
    renderWithApi(<ScorePage />, fake.api);
    await screen.findByText("dir_enum");

    act(() => fake.pushLive(MOCK_ALERTS[0]));

    await waitFor(() => expect(calls).toBe(2));
  });
});
