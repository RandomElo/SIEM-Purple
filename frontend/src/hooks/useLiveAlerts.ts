import { useEffect, useState } from "react";
import { useApi } from "../api/ApiContext";
import type { Alert } from "../types/api";

export interface LiveAlertsState {
  alerts: Alert[];
  loading: boolean;
  error: string | null;
}

function addAlert(alerts: Alert[], alert: Alert): Alert[] {
  return alerts.some((known) => known.id === alert.id) ? alerts : [...alerts, alert];
}

// Stored alerts from GET /api/alerts, then every alert pushed on WS /ws/live.
export function useLiveAlerts(): LiveAlertsState {
  const api = useApi();
  const [state, setState] = useState<LiveAlertsState>({ alerts: [], loading: true, error: null });

  useEffect(() => {
    let active = true;
    api
      .fetchAlerts()
      .then((stored) => {
        if (!active) return;
        setState((current) => ({
          alerts: current.alerts.reduce(addAlert, stored),
          loading: false,
          error: null,
        }));
      })
      .catch((error: unknown) => {
        if (!active) return;
        setState((current) => ({
          ...current,
          loading: false,
          error: error instanceof Error ? error.message : String(error),
        }));
      });
    const unsubscribe = api.subscribeLive((alert) => {
      setState((current) => ({ ...current, alerts: addAlert(current.alerts, alert) }));
    });
    return () => {
      active = false;
      unsubscribe();
    };
  }, [api]);

  return state;
}
