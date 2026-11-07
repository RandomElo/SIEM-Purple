// Types of contracts/api.md. JSON fields keep the snake_case of the contract.

export type Severity = "info" | "low" | "medium" | "high";
export type EventSource = "auth" | "network" | "web" | "agent";
export type EventType =
  | "auth_fail"
  | "auth_success"
  | "port_scan"
  | "new_process"
  | "outbound_conn"
  | "http_request";

// Named SiemEvent to avoid clashing with the DOM Event type.
export interface SiemEvent {
  id: number;
  timestamp_ms: number;
  source: EventSource;
  type: EventType;
  actor: string;
  target: string;
  severity: Severity;
  raw: string;
  details: Record<string, unknown>;
}

export interface Alert {
  id: number;
  rule: string;
  mitre: string;
  actor: string;
  timestamp_ms: number;
  last_seen_ms: number;
  repeat_count: number;
  severity: Severity;
  confidence: number;
  event_ids: number[];
  chain_id: number | null;
}

// A raw line no parser understood (GET /api/rejected).
export interface RejectedLine {
  id: number;
  timestamp_ms: number;
  source: EventSource;
  raw: string;
  reason: string;
}

export interface TechniqueResult {
  technique: string;
  detected: boolean;
  detection_ms: number | null;
}

export interface ScoreReport {
  true_positives: number;
  false_negatives: number;
  false_positives: number;
  mean_detection_ms: number;
  by_technique: TechniqueResult[];
}

export interface LiveMessage {
  kind: "alert";
  data: Alert;
}

export interface ListParams {
  since?: number;
  limit?: number;
}
