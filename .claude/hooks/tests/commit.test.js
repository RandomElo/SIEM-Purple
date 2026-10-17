// Tests du hook de proposition de commit (commit-commun.js, commit-propose.js).
// Run: node --test .claude/hooks/tests/*.test.js
const test = require("node:test");
const assert = require("node:assert");
const fs = require("fs");
const os = require("os");
const path = require("path");
const { spawnSync } = require("child_process");

const { sectionNonVide, decider } = require("../commit-commun.js");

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

test("sectionNonVide distingue une proposition remplie d'une section vide", () => {
    assert.ok(sectionNonVide(COMMITS_REMPLI));
    assert.ok(!sectionNonVide(COMMITS_VIDE));
    assert.ok(!sectionNonVide("# Commits\n\nrien de la bonne section\n"));
});

test("decider laisse passer quand rien n'est modifié", () => {
    assert.ok(!decider({ aModifications: false, sectionNonVide: false, propositionAJour: false }).bloquer);
});

test("decider laisse passer si le hook de stop est déjà actif (anti-boucle)", () => {
    assert.ok(!decider({ stopHookActive: true, aModifications: true, sectionNonVide: false, propositionAJour: false }).bloquer);
});

test("decider bloque quand il y a des modifications sans proposition", () => {
    const r = decider({ aModifications: true, sectionNonVide: false, propositionAJour: true });
    assert.ok(r.bloquer);
    assert.match(r.raison, /commits\.md/);
});

test("decider bloque quand la proposition est périmée", () => {
    assert.ok(decider({ aModifications: true, sectionNonVide: true, propositionAJour: false }).bloquer);
});

test("decider laisse passer quand la proposition est présente et à jour", () => {
    assert.ok(!decider({ aModifications: true, sectionNonVide: true, propositionAJour: true }).bloquer);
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
