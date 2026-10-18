import { Activity, Bell, FileWarning, GitBranch, Target, type LucideIcon } from "lucide-react";
import { Navigate, NavLink, Route, Routes } from "react-router-dom";
import { ApiProvider } from "./api/ApiContext";
import type { SiemApi } from "./api/siemApi";
import { AlertsPage } from "./pages/AlertsPage";
import { LiveIndicator } from "./components/LiveIndicator";
import { ChainsPage } from "./pages/ChainsPage";
import { RejectedPage } from "./pages/RejectedPage";
import { ScorePage } from "./pages/ScorePage";
import { TimelinePage } from "./pages/TimelinePage";

const LINKS: { to: string; label: string; icon: LucideIcon }[] = [
  { to: "/timeline", label: "Timeline", icon: Activity },
  { to: "/alerts", label: "Alertes", icon: Bell },
  { to: "/score", label: "Score", icon: Target },
  { to: "/chains", label: "Chaînes", icon: GitBranch },
  { to: "/rejected", label: "Rejets", icon: FileWarning },
];

export function App({ api, mock }: { api: SiemApi; mock: boolean }) {
  return (
    <ApiProvider api={api}>
      <div className="min-h-screen bg-slate-950 text-slate-100">
        <header className="border-b border-slate-800">
          <div className="mx-auto flex max-w-6xl flex-wrap items-center gap-6 px-4 py-3">
            <span className="font-semibold text-purple-400">SIEM-Purple</span>
            <nav className="flex flex-wrap gap-1">
              {LINKS.map(({ to, label, icon: Icon }) => (
                <NavLink
                  key={to}
                  to={to}
                  className={({ isActive }) =>
                    `flex items-center gap-2 rounded px-3 py-1.5 text-sm ${
                      isActive ? "bg-slate-800 text-white" : "text-slate-400 hover:text-white"
                    }`
                  }
                >
                  <Icon size={16} aria-hidden="true" />
                  {label}
                </NavLink>
              ))}
            </nav>
            <LiveIndicator />
          </div>
        </header>
        {mock && (
          <p role="status" aria-label="Mode démonstration" className="bg-amber-900 px-4 py-1 text-center text-sm text-amber-100">
            Données factices (VITE_USE_MOCKS) : le backend n'est pas interrogé.
          </p>
        )}
        <main className="mx-auto max-w-6xl px-4 py-6">
          <Routes>
            <Route path="/timeline" element={<TimelinePage />} />
            <Route path="/alerts" element={<AlertsPage />} />
            <Route path="/score" element={<ScorePage />} />
            <Route path="/chains" element={<ChainsPage />} />
            <Route path="/rejected" element={<RejectedPage />} />
            <Route path="*" element={<Navigate to="/timeline" replace />} />
          </Routes>
        </main>
      </div>
    </ApiProvider>
  );
}
