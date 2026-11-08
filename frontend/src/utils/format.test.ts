import { describe, expect, it } from "vitest";
import { formatDuration, formatShortTime, formatTime } from "./format";

function pad(n: number): string {
  return n.toString().padStart(2, "0");
}

describe("formatTime", () => {
  it("formats epoch ms as a local time of day (not UTC, which confused Eloi)", () => {
    const d = new Date(1760440001000);
    const expected = `${pad(d.getHours())}:${pad(d.getMinutes())}:${pad(d.getSeconds())}`;
    expect(formatTime(1760440001000)).toBe(expected);
  });
});

describe("formatShortTime", () => {
  it("formats epoch ms as hour and minute, French style, no seconds", () => {
    const d = new Date(1760440001000);
    const expected = `${pad(d.getHours())}h${pad(d.getMinutes())}`;
    expect(formatShortTime(1760440001000)).toBe(expected);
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
