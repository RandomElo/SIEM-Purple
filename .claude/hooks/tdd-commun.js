// Logique partagée des hooks TDD (tdd-rappel.js et tdd-garde.js).
// Règle : depuis le dernier prompt, aucun code de production ne s'écrit tant qu'un test
// n'a pas été écrit ou lancé. « sans tdd » dans le prompt lève la règle pour ce prompt.
const fs = require("fs");
const path = require("path");
const os = require("os");

const HOME = os.homedir();
const DOSSIER_ETAT = process.env.TDD_ETAT_DIR || path.join(HOME, ".claude", "cache", "tdd");

// ---------- Classement des fichiers ----------

const MOTIFS_TEST = [
    /(^|\/)(tests?|__tests__|spec)\//,
    /\.(test|spec)\.[cm]?[jt]sx?$/,
    /(^|\/)test_[^/]+$/,
    /(^|\/)[^/]+_test\.[a-z]+$/,
    /(^|\/)conftest\.py$/,
];

const EXT_PRODUCTION = new Set([
    ".js", ".mjs", ".cjs", ".jsx", ".ts", ".mts", ".cts", ".tsx", ".vue", ".svelte",
    ".py", ".c", ".h", ".cpp", ".hpp", ".go", ".rs", ".java", ".kt", ".php", ".rb", ".sql",
    ".sh", ".bash", ".ps1",
]);
const NOMS_PRODUCTION = [/^Dockerfile(\..+)?$/, /^(docker-)?compose(\.[\w-]+)?\.ya?ml$/];

// Fichiers de configuration et emplacements hors développement (démos, config Claude, temporaires)
const EXCLUS = [
    /(^|\/)[^/]+\.config\.[cm]?[jt]s$/,
    /(^|\/)node_modules\//,
    /(^|\/)\.claude\//,
    new RegExp(`^${HOME}/demo-claude/`),
    /^\/tmp\//,
];

function estFichierTest(p) {
    return MOTIFS_TEST.some((re) => re.test(p));
}

function estCodeProduction(p) {
    if (!p || estFichierTest(p) || EXCLUS.some((re) => re.test(p))) return false;
    const base = path.basename(p);
    return EXT_PRODUCTION.has(path.extname(base).toLowerCase()) || NOMS_PRODUCTION.some((re) => re.test(base));
}

const COMMANDE_TEST = /(^|[\s;&|(\/])(make\s+([\w-]+-)?(test|check)\b|npm\s+(run\s+)?test\b|pnpm\s+(run\s+)?test\b|yarn\s+test\b|(npx\s+)?(vitest|jest)\b|(python3?\s+-m\s+)?pytest\b|python3?\s+-m\s+unittest\b|node\s+--test\b|ctest\b|go\s+test\b|cargo\s+test\b|[\w.-]*(run_tests|integration_test|_test|test_[\w-]*)\.sh\b)/;

function estCommandeTest(commande) {
    return COMMANDE_TEST.test(commande || "");
}

// ---------- Décision ----------

const RAISON_REFUS =
    "TDD obligatoire : aucun test n'a été écrit ni lancé depuis le dernier prompt. " +
    "Écris d'abord le test qui décrit ce changement (ou lance le test existant qui le couvre), " +
    "fais-le échouer et montre l'échec, puis seulement modifie ce fichier. Détail : skill `tdd`.";

function decider(etat, entree) {
    const outil = entree.tool_name;
    const params = entree.tool_input || {};
    const nouvelEtat = { ...etat };

    if (outil === "Bash") {
        if (estCommandeTest(params.command)) nouvelEtat.preuveTest = true;
        return { decision: "allow", etat: nouvelEtat };
    }

    const fichier = params.file_path || params.notebook_path;
    if (fichier && estFichierTest(fichier)) {
        nouvelEtat.preuveTest = true;
        return { decision: "allow", etat: nouvelEtat };
    }
    if (estCodeProduction(fichier) && !etat.preuveTest && !etat.desactive) {
        return { decision: "deny", raison: RAISON_REFUS, etat: nouvelEtat };
    }
    return { decision: "allow", etat: nouvelEtat };
}

// ---------- État par session ----------

function cheminEtat(session) {
    return path.join(DOSSIER_ETAT, `${String(session || "inconnue").replace(/[^\w-]/g, "_")}.json`);
}

function lireEtat(session) {
    try {
        return JSON.parse(fs.readFileSync(cheminEtat(session), "utf8"));
    } catch {
        return { preuveTest: false, desactive: false };
    }
}

function ecrireEtat(session, etat) {
    fs.mkdirSync(DOSSIER_ETAT, { recursive: true });
    fs.writeFileSync(cheminEtat(session), JSON.stringify(etat));
}

function lireEntree() {
    try {
        return JSON.parse(fs.readFileSync(0, "utf8"));
    } catch {
        return null;
    }
}

module.exports = { estFichierTest, estCodeProduction, estCommandeTest, decider, lireEtat, ecrireEtat, lireEntree };
