import { describe, expect, it } from "vitest";
import { detectabilityBand } from "./detectability";

describe("detectabilityBand", () => {
  it.each([
    [0, "Invisible"],
    [1, "Discrète"],
    [39, "Discrète"],
    [40, "Repérée"],
    [74, "Repérée"],
    [75, "Grillée"],
    [100, "Grillée"],
  ] as const)("labels %i as %s", (d, label) => {
    expect(detectabilityBand(d).label).toBe(label);
  });
});
