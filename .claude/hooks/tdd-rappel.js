#!/usr/bin/env node
// Hook UserPromptSubmit : rappelle la règle TDD à chaque prompt et remet à zéro la preuve de test
// utilisée par tdd-garde.js. « sans tdd » dans le prompt lève le garde-fou pour ce prompt.
const { ecrireEtat, lireEntree } = require("./tdd-commun.js");

const RAPPEL = `TDD obligatoire (règle du projet, sans exception : backend, frontend, scripts, labo, Dockerfile, compose, VM).
Pour chaque élément de comportement que tu ajoutes ou modifies :
1. Rouge : écris d'abord le test, montre-le, lance-le et montre qu'il échoue pour la bonne raison.
2. Vert : écris le minimum de code pour le faire passer, relance et montre qu'il passe.
3. Nettoyage : refactorise, relance toute la suite.
Un élément à la fois, jamais de code de production avant son test, jamais d'édition de code de production via Bash (sed, heredoc) pour contourner le garde-fou.
Si un changement te semble intestable, dis-le et propose comment le tester au lieu de le faire sans test. Méthode par stack : skill \`tdd\`.
Ne s'applique pas à une simple question, à la doc ni aux maquettes de ~/demo-claude.`;

const entree = lireEntree();
if (entree) {
    const desactive = /sans\s+tdd/i.test(entree.prompt || "");
    try {
        ecrireEtat(entree.session_id, { preuveTest: false, desactive });
    } catch {}
    const texte = desactive ? "TDD levé pour ce prompt à la demande du développeur (« sans tdd »)." : RAPPEL;
    process.stdout.write(JSON.stringify({ hookSpecificOutput: { hookEventName: "UserPromptSubmit", additionalContext: texte } }));
}
