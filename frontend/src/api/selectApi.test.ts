import { describe, expect, it } from "vitest";
import { MOCK_SCORE } from "../mocks/mockData";
import { selectApi } from "./selectApi";

describe("selectApi", () => {
  it("uses the mock api when VITE_USE_MOCKS is true", async () => {
    const { api, mock } = selectApi({ VITE_USE_MOCKS: "true" });

    expect(mock).toBe(true);
    await expect(api.fetchScore()).resolves.toEqual(MOCK_SCORE);
  });

  it("uses the http api otherwise", () => {
    expect(selectApi({}).mock).toBe(false);
    expect(selectApi({ VITE_USE_MOCKS: "false" }).mock).toBe(false);
  });
});
