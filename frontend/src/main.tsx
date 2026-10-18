import { StrictMode } from "react";
import { createRoot } from "react-dom/client";
import { BrowserRouter } from "react-router-dom";
import { App } from "./App";
import { selectApi } from "./api/selectApi";
import "./index.css";

const { api, mock } = selectApi(import.meta.env);

createRoot(document.getElementById("root")!).render(
  <StrictMode>
    <BrowserRouter>
      <App api={api} mock={mock} />
    </BrowserRouter>
  </StrictMode>,
);
