import { render, screen } from "@testing-library/react";
import { describe, expect, it } from "vitest";
import { SeverityBadge } from "./SeverityBadge";

describe("SeverityBadge", () => {
  it.each([
    ["info", "Info", "bg-slate"],
    ["low", "Faible", "bg-sky"],
    ["medium", "Moyenne", "bg-amber"],
    ["high", "Haute", "bg-red"],
  ] as const)("shows %s as %s with its color", (severity, label, color) => {
    render(<SeverityBadge severity={severity} />);

    const badge = screen.getByText(label);
    expect(badge).toHaveAttribute("data-severity", severity);
    expect(badge.className).toContain(color);
  });
});
