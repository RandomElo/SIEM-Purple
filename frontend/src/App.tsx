import { Activity, Bell, FileWarning, GitBranch, LayoutDashboard, Target, type LucideIcon } from "lucide-react";
import { Navigate, NavLink, Route, Routes } from "react-router-dom";
import { ApiProvider } from "./api/ApiContext";
import type { SiemApi } from "./api/siemApi";
import { AlertsPage } from "./pages/AlertsPage";
import { LiveIndicator } from "./components/LiveIndicator";
import { ChainsPage } from "./pages/ChainsPage";
import { OverviewPage } from "./pages/OverviewPage";
import { RejectedPage } from "./pages/RejectedPage";
import { ScorePage } from "./pages/ScorePage";
import { TimelinePage } from "./pages/TimelinePage";

const LINKS: { to: string; label: string; icon: LucideIcon }[] = [
  { to: "/overview", label: "Vue d'ensemble", icon: LayoutDashboard },
  { to: "/alerts", label: "Alertes", icon: Bell },
  { to: "/score", label: "Score", icon: Target },
  { to: "/chains", label: "Chaînes", icon: GitBranch },
  { to: "/timeline", label: "Timeline", icon: Activity },
  { to: "/rejected", label: "Rejets", icon: FileWarning },
];

export function App({ api, mock }: { api: SiemApi; mock: boolean }) {
  return (
    <ApiProvider api={api}>
      <div className="flex min-h-screen bg-slate-950 text-slate-100">
        <aside className="flex w-52 flex-none flex-col border-r border-slate-800 p-3">
          <div className="mb-4 flex items-center gap-2 px-2 py-2">
            <span className="h-2 w-2 rounded-full bg-purple-400" aria-hidden="true" />
            <span className="font-semibold text-purple-400">SIEM-Purple</span>
          </div>
          <nav className="flex flex-col gap-1">
            {LINKS.map(({ to, label, icon: Icon }) => (
              <NavLink
                key={to}
                to={to}
                className={({ isActive }) =>
                  `flex items-center gap-2.5 rounded-lg px-2.5 py-2 text-sm ${
                    isActive ? "bg-purple-950 text-white" : "text-slate-400 hover:bg-slate-900 hover:text-white"
                  }`
                }
              >
                <Icon size={16} aria-hidden="true" />
                {label}
              </NavLink>
            ))}
          </nav>
        </aside>

        <div className="flex min-w-0 flex-1 flex-col">
          <header className="flex items-center justify-end border-b border-slate-800 px-4 py-2">
            <LiveIndicator />
          </header>
          {mock && (
            <p role="status" aria-label="Mode démonstration" className="bg-amber-900 px-4 py-1 text-center text-sm text-amber-100">
              Données factices (VITE_USE_MOCKS) : le backend n'est pas interrogé.
            </p>
          )}
          <main className="min-w-0 flex-1 px-6 py-6">
            <Routes>
              <Route path="/overview" element={<OverviewPage />} />
              <Route path="/alerts" element={<AlertsPage />} />
              <Route path="/score" element={<ScorePage />} />
              <Route path="/chains" element={<ChainsPage />} />
              <Route path="/timeline" element={<TimelinePage />} />
              <Route path="/rejected" element={<RejectedPage />} />
              <Route path="*" element={<Navigate to="/alerts" replace />} />
            </Routes>
          </main>
        </div>
      </div>
    </ApiProvider>
  );
}
