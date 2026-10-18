import { act, screen, waitFor, within } from "@testing-library/react";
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

  it("marks each technique as detected or missed", async () => {
    const fake = createFakeApi({ fetchScore: async () => MOCK_SCORE });

    renderWithApi(<ScorePage />, fake.api);

    const missed = (await screen.findByText("dir_enum")).closest("tr")!;
    expect(within(missed).getByText("Passée sous le radar")).toBeInTheDocument();
    const detected = screen.getByText("ssh_bruteforce").closest("tr")!;
    expect(within(detected).getByText("Détectée")).toBeInTheDocument();
    expect(within(detected).getByText("3,5 s")).toBeInTheDocument();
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
