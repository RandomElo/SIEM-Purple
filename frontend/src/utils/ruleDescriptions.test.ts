import { describe, expect, it } from "vitest";
import { ruleDescription } from "./ruleDescriptions";

describe("ruleDescription", () => {
  it("describes a correlation rule in plain French", () => {
    expect(ruleDescription("risk_incident")).toBe(
      "Plusieurs alertes de cette IP, en peu de temps : au-delà d'un certain score, considéré comme une attaque sérieuse même sans motif fixe.",
    );
    expect(ruleDescription("attack_chain")).toContain("scan");
  });

  it("describes a known technique rule", () => {
    expect(ruleDescription("port_scan")).toContain("ports");
    expect(ruleDescription("ssh_bruteforce")).toContain("mot de passe");
  });

  it("falls back to a generic message for an unknown rule", () => {
    expect(ruleDescription("not_a_real_rule")).toBe("Pas de description pour cette règle.");
  });
});
