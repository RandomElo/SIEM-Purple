import { render, screen, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { describe, expect, it } from "vitest";
import { App } from "./App";
import { MOCK_ALERTS } from "./mocks/mockData";
import { createFakeApi } from "./test/fakeApi";

function renderApp(route = "/", mock = false) {
  const fake = createFakeApi({ fetchAlerts: async () => MOCK_ALERTS });
  render(
    <MemoryRouter initialEntries={[route]}>
      <App api={fake.api} mock={mock} />
    </MemoryRouter>,
  );
}

describe("App", () => {
  it("opens on the alerts page", async () => {
    renderApp("/");

    expect(await screen.findByRole("heading", { name: "Alertes" })).toBeInTheDocument();
    expect(screen.getByRole("link", { name: /Alertes/ })).toHaveAttribute("aria-current", "page");
  });

  it("lists the nav links with Vue d'ensemble above Alertes", async () => {
    renderApp("/");

    const links = await screen.findAllByRole("link");
    const labels = links.map((link) => link.textContent);
    expect(labels.indexOf("Vue d'ensemble")).toBeLessThan(labels.indexOf("Alertes"));
  });

  it("navigates between the six pages", async () => {
    const user = userEvent.setup();
    renderApp("/");

    await user.click(screen.getByRole("link", { name: /Vue d'ensemble/ }));
    expect(await screen.findByRole("heading", { name: "Vue d'ensemble" })).toBeInTheDocument();
    await user.click(screen.getByRole("link", { name: /Score/ }));
    expect(await screen.findByRole("heading", { name: "Score" })).toBeInTheDocument();
    await user.click(screen.getByRole("link", { name: /Chaînes/ }));
    expect(await screen.findByRole("heading", { name: "Chaînes d'attaque" })).toBeInTheDocument();
    await user.click(screen.getByRole("link", { name: "Timeline" }));
    expect(await screen.findByRole("heading", { name: "Timeline" })).toBeInTheDocument();
    await user.click(screen.getByRole("link", { name: /Rejets/ }));
    expect(await screen.findByRole("heading", { name: "Lignes rejetées" })).toBeInTheDocument();
  });

  it("shows the live connection status in the header", () => {
    renderApp("/");

    expect(within(screen.getByRole("banner")).getByRole("status", { name: "Connexion temps réel" })).toBeInTheDocument();
  });

  it("says when it shows mock data", () => {
    renderApp("/", true);

    expect(screen.getByRole("status", { name: "Mode démonstration" })).toHaveTextContent("Données factices");
  });

  it("hides the mock banner on real data", () => {
    renderApp("/", false);

    expect(screen.queryByText(/Données factices/)).not.toBeInTheDocument();
  });

  it("redirects unknown routes to the alerts page", async () => {
    renderApp("/nowhere");

    expect(await screen.findByRole("heading", { name: "Alertes" })).toBeInTheDocument();
  });
});
