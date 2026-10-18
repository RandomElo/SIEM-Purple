import { screen, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { describe, expect, it, vi } from "vitest";
import { MOCK_REJECTED } from "../mocks/mockData";
import type { RejectedLine } from "../types/api";
import { createFakeApi } from "../test/fakeApi";
import { renderWithApi } from "../test/renderWithApi";
import { RejectedPage } from "./RejectedPage";

describe("RejectedPage", () => {
  it("lists rejected lines newest first with source, reason and raw line", async () => {
    const fake = createFakeApi({ fetchRejected: async () => MOCK_REJECTED });

    renderWithApi(<RejectedPage />, fake.api);

    const items = await screen.findAllByRole("listitem");
    expect(items).toHaveLength(2);
    const newest = within(items[0]);
    expect(newest.getByText("Web")).toBeInTheDocument();
    expect(newest.getByText("malformed request line")).toBeInTheDocument();
    expect(within(items[1]).getByText(MOCK_REJECTED[0].raw)).toBeInTheDocument();
  });

  it("explains what the page is for", async () => {
    const fake = createFakeApi();

    renderWithApi(<RejectedPage />, fake.api);

    expect(await screen.findByText("Aucune ligne rejetée : tous les logs ont été compris.")).toBeInTheDocument();
    expect(screen.getByText(/aucune détection ne les voit/)).toBeInTheDocument();
  });

  it("refreshes with since set to the latest known line", async () => {
    const user = userEvent.setup();
    const newer: RejectedLine = { ...MOCK_REJECTED[0], id: 9, timestamp_ms: 1760440099000 };
    const fetchRejected = vi.fn().mockResolvedValueOnce(MOCK_REJECTED).mockResolvedValueOnce([newer]);
    const fake = createFakeApi({ fetchRejected });
    renderWithApi(<RejectedPage />, fake.api);
    await screen.findAllByRole("listitem");

    await user.click(screen.getByRole("button", { name: /Actualiser/ }));

    expect(fetchRejected).toHaveBeenLastCalledWith({ since: MOCK_REJECTED[1].timestamp_ms, limit: 1000 });
    expect(await screen.findAllByRole("listitem")).toHaveLength(3);
  });

  it("shows the loading error", async () => {
    const fake = createFakeApi({
      fetchRejected: async () => {
        throw new Error("network down");
      },
    });

    renderWithApi(<RejectedPage />, fake.api);

    expect(await screen.findByRole("alert")).toHaveTextContent("network down");
  });
});
