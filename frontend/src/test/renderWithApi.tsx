import { render } from "@testing-library/react";
import type { ReactElement } from "react";
import { MemoryRouter } from "react-router-dom";
import { ApiProvider } from "../api/ApiContext";
import type { SiemApi } from "../api/siemApi";

export function renderWithApi(ui: ReactElement, api: SiemApi, route = "/") {
  return render(
    <ApiProvider api={api}>
      <MemoryRouter initialEntries={[route]}>{ui}</MemoryRouter>
    </ApiProvider>,
  );
}
