// Bande nommée pour une note de détectabilité (0 à 100, voir
// backend/src/scorer/CLAUDE.md). Haut = attaque bruyante, vite repérée =
// bonne défense ; c'est la seule lecture retenue dans l'interface.
export interface DetectabilityBand {
  label: string;
  tone: "invisible" | "discrete" | "repere" | "grille";
}

export function detectabilityBand(d: number): DetectabilityBand {
  if (d <= 0) return { label: "Invisible", tone: "invisible" };
  if (d < 40) return { label: "Discrète", tone: "discrete" };
  if (d < 75) return { label: "Repérée", tone: "repere" };
  return { label: "Grillée", tone: "grille" };
}
