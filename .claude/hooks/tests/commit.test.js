// Tests du hook de proposition de commit (commit-commun.js, commit-propose.js).
// Run: node --test .claude/hooks/tests/*.test.js
//
// Comportement : le hook Stop ne bloque jamais. S'il reste des changements non
// commités, il affiche directement, sans bloquer, la commande git prête à copier
// (message tiré de .claude/commits.md). Sans message, un simple rappel.
const test = require("node:test");
const assert = require("node:assert");
const fs = require("fs");
const os = require("os");
const path = require("path");
const { spawnSync } = require("child_process");

const { messageCommit, decider } = require("../commit-commun.js");

const COMMITS_REMPLI = `# Commits

## Non poussé

Message proposé :

\`\`\`
docs: met à jour la doc
\`\`\`

Englobe : des trucs.
`;

const COMMITS_VIDE = `# Commits

## Non poussé
`;

test("messageCommit extrait le message du bloc de la section Non poussé", () => {
    assert.strictEqual(messageCommit(COMMITS_REMPLI), "docs: met à jour la doc");
    assert.strictEqual(messageCommit(COMMITS_VIDE), null);
    assert.strictEqual(messageCommit("# Commits\n\nrien\n"), null);
});

test("decider n'affiche rien quand rien n'est modifié", () => {
    const r = decider({ aModifications: false, message: null });
    assert.strictEqual(r.systemMessage, null);
    assert.ok(!r.bloquer);
});

test("decider n'affiche rien si le hook de stop est déjà actif (anti-boucle)", () => {
    const r = decider({ stopHookActive: true, aModifications: true, message: "x: y" });
    assert.strictEqual(r.systemMessage, null);
});

test("decider affiche uniquement « Nom du commit : <message> »", () => {
    const r = decider({ aModifications: true, message: "docs: met à jour la doc" });
    assert.ok(!r.bloquer, "ne doit jamais bloquer");
    assert.strictEqual(r.systemMessage, "Nom du commit : docs: met à jour la doc");
});

test("decider n'affiche rien quand aucun message n'est prêt", () => {
    const r = decider({ aModifications: true, message: null });
    assert.ok(!r.bloquer);
    assert.strictEqual(r.systemMessage, null);
});

test("commit-propose.js laisse passer un dépôt propre (intégration)", () => {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), "commit-hook-"));
    spawnSync("git", ["init", "-q"], { cwd: dir });
    const res = spawnSync("node", [path.join(__dirname, "..", "commit-propose.js")], {
        input: JSON.stringify({ stop_hook_active: false }),
        env: { ...process.env, CLAUDE_PROJECT_DIR: dir },
        encoding: "utf8",
    });
    assert.strictEqual(res.stdout.trim(), "");
    fs.rmSync(dir, { recursive: true, force: true });
});

test("commit-propose.js ne bloque jamais la fin de réponse", () => {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), "commit-hook-"));
    spawnSync("git", ["init", "-q"], { cwd: dir });
    fs.writeFileSync(path.join(dir, "fichier.txt"), "modif\n");
    const res = spawnSync("node", [path.join(__dirname, "..", "commit-propose.js")], {
        input: JSON.stringify({ stop_hook_active: false }),
        env: { ...process.env, CLAUDE_PROJECT_DIR: dir },
        encoding: "utf8",
    });
    const sortie = res.stdout.trim() ? JSON.parse(res.stdout) : {};
    assert.notStrictEqual(sortie.decision, "block");
    fs.rmSync(dir, { recursive: true, force: true });
});
