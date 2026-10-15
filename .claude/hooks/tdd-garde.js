#!/usr/bin/env node
// Hook PreToolUse (Write, Edit, MultiEdit, NotebookEdit, Bash) : refuse l'écriture de code de production
// tant qu'aucun test n'a été écrit ou lancé depuis le dernier prompt. Voir tdd-commun.js.
const { decider, lireEtat, ecrireEtat, lireEntree } = require("./tdd-commun.js");

const entree = lireEntree();
if (entree) {
    const resultat = decider(lireEtat(entree.session_id), entree);
    try {
        ecrireEtat(entree.session_id, resultat.etat);
    } catch {}
    if (resultat.decision === "deny") {
        process.stdout.write(JSON.stringify({ hookSpecificOutput: { hookEventName: "PreToolUse", permissionDecision: "deny", permissionDecisionReason: resultat.raison } }));
    }
}
