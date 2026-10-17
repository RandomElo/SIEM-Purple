#!/usr/bin/env node
// Hook Stop : avant que l'assistant conclue, vérifie que la proposition de
// commit de .claude/commits.md est présente et à jour s'il reste des
// changements non commités. Sinon, bloque pour faire reformuler le message.
// Voir commit-commun.js.
const { decider, etatDepuisDepot } = require("./commit-commun.js");

let entree = {};
try {
    entree = JSON.parse(require("fs").readFileSync(0, "utf8"));
} catch {}

const projet = process.env.CLAUDE_PROJECT_DIR || process.cwd();
const etat = { ...etatDepuisDepot(projet), stopHookActive: entree.stop_hook_active === true };
const resultat = decider(etat);

if (resultat.bloquer) {
    process.stdout.write(JSON.stringify({ decision: "block", reason: resultat.raison }));
}
