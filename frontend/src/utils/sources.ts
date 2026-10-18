import type { EventSource } from "../types/api";

export const SOURCES: { value: EventSource; label: string }[] = [
  { value: "auth", label: "Auth" },
  { value: "network", label: "Réseau" },
  { value: "web", label: "Web" },
  { value: "agent", label: "Agent" },
];

export function sourceLabel(source: EventSource): string {
  return SOURCES.find((item) => item.value === source)?.label ?? source;
}
