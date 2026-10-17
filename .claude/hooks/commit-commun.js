// Logique partagée du hook Stop qui tient la proposition de commit à jour.
// Règle : avant de conclure, si le dépôt a des changements non commités, la
// section « ## Non poussé » de .claude/commits.md doit exister, être non vide
// et plus récente que le dernier fichier modifié. Sinon on bloque la fin de
// réponse pour que l'assistant reformule le message englobant.
const fs = require("fs");
const path = require("path");
const { execFileSync } = require("child_process");

const RAISON =
    "Avant de conclure : des fichiers ont changé mais la proposition de commit " +
    "de .claude/commits.md (section « ## Non poussé ») est absente ou périmée. " +
    "Relis les changements et écris le message de commit englobant (un seul " +
    "message couvrant tout le travail non poussé) dans ce fichier, puis conclus.";

// ---------- Analyse de commits.md ----------

function trouverSectionNonPousse(texte) {
    const m = /^##\s+Non pouss[ée]\s*$/m.exec(texte || "");
    if (!m) return null;
    const debut = m.index + m[0].length;
    const suite = (texte || "").slice(debut);
    const fin = /^##\s+/m.exec(suite);
    return fin ? suite.slice(0, fin.index) : suite;
}

function sectionNonVide(texte) {
    const section = trouverSectionNonPousse(texte);
    return section != null && section.trim().length > 0;
}

// ---------- Décision ----------

function decider(etat) {
    if (etat.stopHookActive) return { bloquer: false };
    if (!etat.aModifications) return { bloquer: false };
    if (etat.sectionNonVide && etat.propositionAJour) return { bloquer: false };
    return { bloquer: true, raison: RAISON };
}

// ---------- Collecte depuis le dépôt (non pur, non testé unitairement) ----------

function fichiersModifies(projet) {
    const sortie = execFileSync("git", ["-C", projet, "status", "--porcelain"], {
        encoding: "utf8",
    });
    return sortie
        .split("\n")
        .filter((l) => l.trim().length > 0)
        .map((l) => l.slice(3).replace(/^"(.*)"$/, "$1"))
        .map((l) => l.split(" -> ").pop());
}

function mtimeMax(projet, fichiers) {
    let max = 0;
    for (const f of fichiers) {
        try {
            max = Math.max(max, fs.statSync(path.join(projet, f)).mtimeMs);
        } catch {}
    }
    return max;
}

function etatDepuisDepot(projet) {
    let fichiers = [];
    try {
        fichiers = fichiersModifies(projet);
    } catch {
        return { aModifications: false };
    }
    if (fichiers.length === 0) return { aModifications: false };

    const cheminCommits = path.join(projet, ".claude", "commits.md");
    let contenu = "";
    let commitsMtime = 0;
    try {
        contenu = fs.readFileSync(cheminCommits, "utf8");
        commitsMtime = fs.statSync(cheminCommits).mtimeMs;
    } catch {}

    const changesSansCommits = fichiers.filter((f) => f !== ".claude/commits.md");
    const dernierChangement = mtimeMax(projet, changesSansCommits);
    return {
        aModifications: true,
        sectionNonVide: sectionNonVide(contenu),
        propositionAJour: commitsMtime >= dernierChangement,
    };
}

module.exports = { trouverSectionNonPousse, sectionNonVide, decider, etatDepuisDepot };
