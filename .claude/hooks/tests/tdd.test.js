// Tests of the TDD hooks (tdd-commun.js, tdd-rappel.js, tdd-garde.js).
// Run: node --test .claude/hooks/tests/*.test.js
const test = require("node:test");
const assert = require("node:assert");
const fs = require("fs");
const os = require("os");
const path = require("path");
const { spawnSync } = require("child_process");

const { estFichierTest, estCodeProduction, estCommandeTest, decider } = require("../tdd-commun.js");

const HOME = os.homedir();
const PROJET = "/srv/projet";

test("estFichierTest reconnait les conventions de test courantes", () => {
    for (const p of [
        `${PROJET}/frontend/src/AlertTimeline.test.tsx`,
        `${PROJET}/src/api.spec.ts`,
        `${PROJET}/lab/tests/test_start.py`,
        `${PROJET}/lab/tests/shimlib.py`,
        `${PROJET}/backend/parsers/tests/test_parser_auth_log.c`,
        `${PROJET}/pkg/scan_test.go`,
        `${PROJET}/src/__tests__/useLiveAlerts.ts`,
        `${PROJET}/conftest.py`,
    ]) {
        assert.ok(estFichierTest(p), p);
    }
    for (const p of [`${PROJET}/src/App.tsx`, `${PROJET}/lab/run_scenario.py`, `${PROJET}/backend/parsers/parser_auth_log.c`]) {
        assert.ok(!estFichierTest(p), p);
    }
});

test("estCodeProduction couvre le code, le front, les scripts et la conf des conteneurs", () => {
    for (const p of [
        `${PROJET}/src/App.tsx`,
        `${PROJET}/src/apiClient.ts`,
        `${PROJET}/lab/run_scenario.py`,
        `${PROJET}/lab/start.sh`,
        `${PROJET}/backend/parsers/parser_auth_log.c`,
        `${PROJET}/backend/include/siem/alert.h`,
        `${PROJET}/lab/attacker/Dockerfile`,
        `${PROJET}/lab/docker-compose.yml`,
        `${PROJET}/compose.yaml`,
    ]) {
        assert.ok(estCodeProduction(p), p);
    }
});

test("estCodeProduction ignore tests, docs, config, demos et dossiers .claude", () => {
    for (const p of [
        `${PROJET}/src/App.test.tsx`,
        `${PROJET}/README.md`,
        `${PROJET}/package.json`,
        `${PROJET}/vite.config.ts`,
        `${PROJET}/eslint.config.js`,
        `${PROJET}/src/index.css`,
        `${PROJET}/.claude/hooks/tdd-garde.js`,
        `${HOME}/demo-claude/landing/app.js`,
        `${HOME}/.claude/hooks/securite.js`,
        `/tmp/essai.py`,
    ]) {
        assert.ok(!estCodeProduction(p), p);
    }
});

test("estCommandeTest reconnait les lanceurs de tests", () => {
    for (const c of ["make test", "cd lab && ./run_tests.sh", "./integration_test.sh", "npm test", "npm run test -- --run", "npx vitest run", "python3 -m pytest lab/tests", "python3 -m unittest lib.tests.test_scenario", "python -m unittest discover -s .", "node --test hooks/tests/", "ctest --output-on-failure", "make front-test", "make lab-test"]) {
        assert.ok(estCommandeTest(c), c);
    }
    for (const c of ["make lint", "make front-lint", "ls tests", "cat lab/tests/test_start.py", "npm install"]) {
        assert.ok(!estCommandeTest(c), c);
    }
});

test("decider refuse le code de production sans test depuis le dernier prompt", () => {
    const d = decider({ preuveTest: false, desactive: false }, { tool_name: "Edit", tool_input: { file_path: `${PROJET}/src/App.tsx` } });
    assert.strictEqual(d.decision, "deny");
    assert.match(d.raison, /test/i);
    assert.doesNotMatch(d.raison, /Eloi/);
    assert.doesNotMatch(d.raison, /\.\S/, "chaque phrase est suivie d'un espace");
});

test("decider autorise le code de production apres un test ecrit ou lance", () => {
    const d = decider({ preuveTest: true, desactive: false }, { tool_name: "Write", tool_input: { file_path: `${PROJET}/src/App.tsx` } });
    assert.strictEqual(d.decision, "allow");
});

test("decider autorise tout quand le TDD est desactive pour ce prompt", () => {
    const d = decider({ preuveTest: false, desactive: true }, { tool_name: "Edit", tool_input: { file_path: `${PROJET}/src/App.tsx` } });
    assert.strictEqual(d.decision, "allow");
});

test("decider marque la preuve quand on ecrit un test ou qu'on lance les tests", () => {
    const ecriture = decider({ preuveTest: false, desactive: false }, { tool_name: "Write", tool_input: { file_path: `${PROJET}/src/App.test.tsx` } });
    assert.strictEqual(ecriture.decision, "allow");
    assert.strictEqual(ecriture.etat.preuveTest, true);

    const lancement = decider({ preuveTest: false, desactive: false }, { tool_name: "Bash", tool_input: { command: "make test" } });
    assert.strictEqual(lancement.decision, "allow");
    assert.strictEqual(lancement.etat.preuveTest, true);
});

// ---------- End to end: both scripts share the session state ----------

function lancer(script, entree, dossierEtat) {
    const r = spawnSync("node", [path.join(__dirname, "..", script)], {
        input: JSON.stringify(entree),
        encoding: "utf8",
        env: { ...process.env, TDD_ETAT_DIR: dossierEtat },
    });
    assert.strictEqual(r.status, 0, r.stderr);
    return r.stdout ? JSON.parse(r.stdout) : null;
}

test("chaine complete : prompt, refus, test ecrit, puis code autorise", () => {
    const dossierEtat = fs.mkdtempSync(path.join(os.tmpdir(), "tdd-etat-"));
    const session = "session-test";
    const edition = (fichier) => ({ session_id: session, hook_event_name: "PreToolUse", tool_name: "Edit", tool_input: { file_path: fichier } });

    const rappel = lancer("tdd-rappel.js", { session_id: session, hook_event_name: "UserPromptSubmit", prompt: "ajoute un bouton" }, dossierEtat);
    assert.match(rappel.hookSpecificOutput.additionalContext, /TDD/);
    assert.doesNotMatch(rappel.hookSpecificOutput.additionalContext, /Eloi/);

    let sortie = lancer("tdd-garde.js", edition(`${PROJET}/src/App.tsx`), dossierEtat);
    assert.strictEqual(sortie.hookSpecificOutput.permissionDecision, "deny");

    sortie = lancer("tdd-garde.js", edition(`${PROJET}/src/App.test.tsx`), dossierEtat);
    assert.strictEqual(sortie, null);

    sortie = lancer("tdd-garde.js", edition(`${PROJET}/src/App.tsx`), dossierEtat);
    assert.strictEqual(sortie, null);

    // New prompt: the proof starts over
    lancer("tdd-rappel.js", { session_id: session, hook_event_name: "UserPromptSubmit", prompt: "autre chose" }, dossierEtat);
    sortie = lancer("tdd-garde.js", edition(`${PROJET}/src/App.tsx`), dossierEtat);
    assert.strictEqual(sortie.hookSpecificOutput.permissionDecision, "deny");

    // "sans tdd" in the prompt lifts the guard for that prompt
    lancer("tdd-rappel.js", { session_id: session, hook_event_name: "UserPromptSubmit", prompt: "corrige la typo, sans tdd" }, dossierEtat);
    sortie = lancer("tdd-garde.js", edition(`${PROJET}/src/App.tsx`), dossierEtat);
    assert.strictEqual(sortie, null);
});
