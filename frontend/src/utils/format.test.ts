import { describe, expect, it } from "vitest";
import { formatDuration, formatTime } from "./format";

describe("formatTime", () => {
  it("formats epoch ms as a UTC time of day", () => {
    expect(formatTime(1760440001000)).toBe("11:06:41");
  });
});

describe("formatDuration", () => {
  it("formats milliseconds as readable durations", () => {
    expect(formatDuration(850)).toBe("850 ms");
    expect(formatDuration(8200)).toBe("8,2 s");
    expect(formatDuration(125000)).toBe("2 min 5 s");
  });

  it("shows a dash for a missing duration", () => {
    expect(formatDuration(null)).toBe("-");
  });
});
