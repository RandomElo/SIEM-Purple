import type { Alert, ListParams, RejectedLine, ScoreReport, SiemEvent } from "../types/api";

export const API_BASE_URL: string = import.meta.env.VITE_API_URL ?? "http://localhost:8080";

export class ApiError extends Error {
  readonly status: number;

  constructor(status: number, message: string) {
    super(message);
    this.name = "ApiError";
    this.status = status;
  }
}

function withQuery(url: string, params: ListParams): string {
  const query = new URLSearchParams();
  if (params.since !== undefined) query.set("since", String(params.since));
  if (params.limit !== undefined) query.set("limit", String(params.limit));
  const text = query.toString();
  return text ? `${url}?${text}` : url;
}

async function errorMessage(response: Response): Promise<string> {
  try {
    const body = (await response.json()) as { error?: string };
    return body.error ?? response.statusText;
  } catch {
    return response.statusText;
  }
}

async function getJson<T>(url: string): Promise<T> {
  const response = await fetch(url);
  if (!response.ok) {
    throw new ApiError(response.status, await errorMessage(response));
  }
  return (await response.json()) as T;
}

export function fetchEvents(params: ListParams = {}, baseUrl = API_BASE_URL): Promise<SiemEvent[]> {
  return getJson(withQuery(`${baseUrl}/api/events`, params));
}

export function fetchAlerts(params: ListParams = {}, baseUrl = API_BASE_URL): Promise<Alert[]> {
  return getJson(withQuery(`${baseUrl}/api/alerts`, params));
}

export function fetchRejected(params: ListParams = {}, baseUrl = API_BASE_URL): Promise<RejectedLine[]> {
  return getJson(withQuery(`${baseUrl}/api/rejected`, params));
}

// The API answers 503 until the scorer has run once.
export async function fetchScore(baseUrl = API_BASE_URL): Promise<ScoreReport | null> {
  try {
    return await getJson<ScoreReport>(`${baseUrl}/api/score`);
  } catch (error) {
    if (error instanceof ApiError && error.status === 503) return null;
    throw error;
  }
}

export function liveUrl(baseUrl = API_BASE_URL): string {
  return `${baseUrl.replace(/\/$/, "").replace(/^http/, "ws")}/ws/live`;
}
