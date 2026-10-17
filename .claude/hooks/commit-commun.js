// Logique partagée du hook Stop qui propose un commit.
// Comportement : le hook ne bloque jamais la fin de réponse. S'il reste des
// changements non commités, il affiche directement, sans bloquer, la commande
// git prête à copier (le message vient de la section « ## Non poussé » de
// .claude/commits.md). Sans message prêt, il affiche un simple rappel.
const fs = require("fs");
const path = require("path");
const { execFileSync } = require("child_process");

// ---------- Analyse de commits.md ----------

function trouverSectionNonPousse(texte) {
    const m = /^##\s+Non pouss[ée]\s*$/m.exec(texte || "");
    if (!m) return null;
    const debut = m.index + m[0].length;
    const suite = (texte || "").slice(debut);
    const fin = /^##\s+/m.exec(suite);
    return fin ? suite.slice(0, fin.index) : suite;
}

// Première ligne non vide du premier bloc ``` de la section « Non poussé ».
function messageCommit(texte) {
    const section = trouverSectionNonPousse(texte);
    if (!section) return null;
    const bloc = /```[^\n]*\n([\s\S]*?)```/.exec(section);
    if (!bloc) return null;
    const lignes = bloc[1].split("\n").map((l) => l.trim()).filter(Boolean);
    return lignes.length ? lignes[0] : null;
}

// ---------- Décision (pure) ----------

// Affiche seulement « Nom du commit : <message> » quand un message est prêt et
// pas déjà commité ; sinon rien du tout. Ne bloque jamais la fin de réponse.
function decider(etat) {
    if (etat.stopHookActive) return { bloquer: false, systemMessage: null };
    if (!etat.aModifications) return { bloquer: false, systemMessage: null };
    if (etat.message && !etat.dejaCommite) {
        return { bloquer: false, systemMessage: `Nom du commit : ${etat.message}` };
    }
    return { bloquer: false, systemMessage: null };
}

// ---------- Collecte depuis le dépôt (non pur, non testé unitairement) ----------

function fichiersModifies(projet) {
    const sortie = execFileSync("git", ["-C", projet, "status", "--porcelain"], {
        encoding: "utf8",
        stdio: ["ignore", "pipe", "ignore"],
    });
    return sortie.split("\n").filter((l) => l.trim().length > 0);
}

// Sujet du dernier commit, pour savoir si le message proposé a déjà été commité.
function dernierSujet(projet) {
    try {
        return execFileSync("git", ["-C", projet, "log", "-1", "--format=%s"], {
            encoding: "utf8",
            stdio: ["ignore", "pipe", "ignore"],
        }).trim();
    } catch {
        return "";
    }
}

function etatDepuisDepot(projet) {
    let fichiers = [];
    try {
        fichiers = fichiersModifies(projet);
    } catch {
        return { aModifications: false, message: null };
    }
    if (fichiers.length === 0) return { aModifications: false, message: null };

    let contenu = "";
    try {
        contenu = fs.readFileSync(path.join(projet, ".claude", "commits.md"), "utf8");
    } catch {}
    const message = messageCommit(contenu);
    return { aModifications: true, message, dejaCommite: message != null && message === dernierSujet(projet) };
}

module.exports = { trouverSectionNonPousse, messageCommit, decider, etatDepuisDepot };
