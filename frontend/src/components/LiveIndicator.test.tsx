import { act, screen } from "@testing-library/react";
import { describe, expect, it } from "vitest";
import { createFakeApi } from "../test/fakeApi";
import { renderWithApi } from "../test/renderWithApi";
import { LiveIndicator } from "./LiveIndicator";

describe("LiveIndicator", () => {
  it("follows the live connection status", () => {
    const fake = createFakeApi();
    renderWithApi(<LiveIndicator />, fake.api);

    const indicator = screen.getByRole("status", { name: "Connexion temps réel" });
    expect(indicator).toHaveTextContent("En direct");
    expect(indicator).toHaveAttribute("data-status", "open");

    act(() => fake.setStatus("closed"));
    expect(indicator).toHaveTextContent("Déconnecté, reconnexion…");
    expect(indicator).toHaveAttribute("data-status", "closed");

    act(() => fake.setStatus("connecting"));
    expect(indicator).toHaveTextContent("Connexion…");
  });

  it("stops listening on unmount", () => {
    const fake = createFakeApi();
    const { unmount } = renderWithApi(<LiveIndicator />, fake.api);

    unmount();
    act(() => fake.setStatus("closed"));

    expect(screen.queryByRole("status")).not.toBeInTheDocument();
  });
});
