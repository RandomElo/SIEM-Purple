#!/usr/bin/env node
// Hook Stop : à la fin d'une réponse, s'il reste des changements non commités,
// affiche directement (sans bloquer) la commande git prête à copier, tirée de
// .claude/commits.md. Ne bloque jamais la fin de réponse. Voir commit-commun.js.
const fs = require("fs");
const { decider, etatDepuisDepot } = require("./commit-commun.js");

let entree = {};
try {
    entree = JSON.parse(fs.readFileSync(0, "utf8"));
} catch {}

const projet = process.env.CLAUDE_PROJECT_DIR || process.cwd();
const etat = { ...etatDepuisDepot(projet), stopHookActive: entree.stop_hook_active === true };
const resultat = decider(etat);

if (resultat.systemMessage) {
    process.stdout.write(JSON.stringify({ systemMessage: resultat.systemMessage, suppressOutput: true }));
}
