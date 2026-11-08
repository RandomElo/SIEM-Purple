// Short, plain-French explanation of each detection rule, shown in an
// alert's detail. New rule in the backend (backend/src/detection) and no
// entry here: the detail just shows nothing extra, not an error.
const DESCRIPTIONS: Record<string, string> = {
  attack_chain: "Un scan de ports suivi de près par un brute force depuis la même IP : repérage puis tentative d'accès.",
  risk_incident:
    "Plusieurs alertes de cette IP, en peu de temps : au-delà d'un certain score, considéré comme une attaque sérieuse même sans motif fixe.",
  new_process_seen: "Première fois que ce programme tourne sur ce poste.",
  new_destination_seen: "Première fois que ce poste contacte cette destination.",
  port_scan: "Beaucoup de ports différents sondés rapidement depuis la même IP.",
  service_version_scan: "Après un scan de ports, une connexion menée à bien : l'attaquant identifie les services (nmap -sV).",
  web_scan: "Beaucoup de chemins web différents sondés rapidement (liste de chemins connus).",
  dir_enum: "Comme web_scan, mais avec un dictionnaire bien plus large (gobuster) : beaucoup plus de chemins testés.",
  ssh_bruteforce: "Plusieurs échecs de mot de passe SSH sur le même compte, en peu de temps.",
  ssh_root_bruteforce: "Brute force SSH ciblant spécifiquement le compte root.",
  ssh_user_enum: "Échecs SSH sur des comptes tous différents : l'attaquant cherche quels comptes existent.",
  http_login_bruteforce: "Plusieurs tentatives de connexion web échouées sur la même page, en peu de temps.",
  default_login: "Connexion réussie avec un identifiant/mot de passe par défaut connu (admin/admin...).",
  idor_enum: "Des identifiants numériques consécutifs testés dans l'URL (accès à des données d'autres comptes).",
  sql_injection: "Motif d'injection SQL détecté dans la requête.",
  sqli_union: "Injection SQL de type UNION (récupération de données d'une autre table).",
  sqli_login: "Injection SQL dans un formulaire de connexion (contournement de l'authentification).",
  xss_reflected: "Script injecté dans un paramètre, renvoyé tel quel par le serveur.",
  xss_stored: "Script injecté dans un contenu enregistré par le serveur (affiché aux autres visiteurs).",
  ssti: "Injection de template côté serveur : exécution de code via un moteur de gabarits.",
  xxe: "Injection XML externe : lecture de fichiers ou requêtes via un parseur XML mal configuré.",
  lfi: "Inclusion d'un fichier local du serveur via un paramètre.",
  path_traversal: "Tentative de sortir du dossier web (../../etc/passwd...).",
  cmd_injection: "Motif d'injection de commande système dans un paramètre.",
  open_redirect: "Redirection vers un domaine externe non vérifié, via un paramètre.",
  file_upload_webshell: "Fichier envoyé avec une extension exécutable (.php, .jsp...) : dépôt possible d'un webshell.",
  git_dump: "Tentative d'accès au dossier .git exposé (récupération du code source).",
  backup_hunt: "Recherche de fichiers de sauvegarde exposés (.bak, .zip, .sql...).",
  api_enum: "Beaucoup de routes d'API différentes sondées rapidement.",
  host_recon: "Commande de reconnaissance système (whoami, uname, id...).",
  network_discovery: "Commande d'exploration du réseau local.",
  credential_access: "Commande qui cherche des identifiants ou secrets sur le poste.",
  privilege_escalation: "Commande typique d'une tentative d'élévation de privilèges.",
  defense_evasion: "Commande qui efface des traces ou désactive une protection.",
  suspicious_download: "Téléchargement d'un fichier exécutable depuis Internet.",
  persistence_cron: "Ajout d'une tâche planifiée pour rester présent après redémarrage.",
  lateral_movement: "Connexion vers une autre machine du réseau interne (déplacement latéral).",
  reverse_shell: "Connexion sortante typique d'un shell inversé (le poste rappelle l'attaquant).",
  data_exfil: "Volume de données sortant inhabituel vers une destination externe.",
  c2_beacon: "Connexions répétées et régulières vers la même destination (balise de commande et contrôle).",
};

export function ruleDescription(rule: string): string {
  return DESCRIPTIONS[rule] ?? "Pas de description pour cette règle.";
}
