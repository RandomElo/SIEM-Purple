# Module scorer (domaine B. Cœur)

Confronte la vérité terrain (`contracts/ground-truth.md`) aux alertes et produit
la matrice de confusion.

- Périmètre : `backend/src/scorer/`, `storage/`, `detection/` uniquement.
- Implémente : `siem/scorer.h`. Dépend de : `siem/alert.h`. Contrats en lecture seule.
- TDD : vérité terrain et alertes fixées en entrée, matrice attendue en sortie.
- Seul module autorisé à lire la vérité terrain (`/var/lib/siem/runs/` en production,
  voir `contracts/lab.md`).

## Détectabilité (score composite 0 à 100)

En plus de la matrice de confusion (inchangée), le scoreur calcule une note
par action offensive (une ligne de vérité terrain), puis l'agrège par
technique. Conception demandée par Eloi, pensée par un agent Opus dédié avec
le code existant sous les yeux, implémentée ici en TDD. Lecture unique du
nombre : **haut = attaque bruyante, vite repérée = bonne défense** (la
lecture inverse, « furtivité », n'est qu'un `100 - D` affiché en petit côté
dashboard, jamais stockée).

### Rattachement d'une alerte à une action

Fenêtre large (pas celle, plus stricte, de la matrice) : `[start_ms - 1000,
end_ms + 5000]`. Une alerte y est rattachée si son acteur correspond à
`attacker` **ou** sa règle correspond à `technique` de l'action.

**Règle d'exclusivité** : un rattachement par acteur seul (la règle ne
correspond pas) est refusé si cette même règle est le nom exact d'une AUTRE
action dont la fenêtre contient aussi cet horodatage — sinon un `port_scan`
juste avant un `ssh_bruteforce` de la même IP gonflerait la profondeur du
second. Un rattachement par règle exacte n'est jamais refusé.

`risk_incident` et `attack_chain` sont traitées à part (voir « Escalade »
plus bas), jamais comme une alerte de détection ordinaire.

### Les 5 facteurs (0 à 1 chacun) et la formule

`D = 30·F_id + 20·F_vit + 20·F_prof + 15·F_conf + 15·F_esc`, bornée à [0, 100].

- **F_id (30)**, identification : `1.0` si une alerte rattachée a `rule ==
  technique` (`SCORER_MATCH_EXACT`) ; sinon `0.6` si son `mitre` est non vide
  et égal à celui de l'action (`SCORER_MATCH_MITRE`, famille reconnue, ex.
  `sqli_union` pour `sql_injection`) ; sinon `0`.
- **F_vit (20)**, rapidité : `L` = délai (≥ 0) avant la première alerte
  rattachée. `1.0` si `L ≤ 1000 ms` ; sinon décroissance en demi-vie de
  15 s : `2^(-(L-1000)/15000)`. Les 15 s reprennent les fenêtres du moteur
  (C2, brute force HTTP, dir_enum).
- **F_prof (20)**, profondeur : `n` = nombre de **noms de règle distincts**
  rattachés (`repeat_count` ignoré). `F_prof = 1 - 0.5^n` (1 règle → 0.5,
  2 → 0.75, 3 → 0.875) : la probabilité qu'au moins une couche indépendante
  voie l'attaque si chacune la rate une fois sur deux. Distingue un coup de
  chance d'une détection robuste à plusieurs couches.
- **F_conf (15)**, qualité du signal : le maximum, parmi les alertes
  rattachées, de `confidence × sévérité` (sévérité : INFO 0.25, LOW 0.5,
  MEDIUM 0.75, HIGH 1.0).
- **F_esc (15)**, escalade : `1.0` s'il existe un `risk_incident` ou
  `attack_chain` du même acteur, dans `[start_ms - 1000, end_ms + 120000]`
  (120 s reprend `CORR_WINDOW_MS` du moteur), qui partage **au moins un
  `event_id`** avec les alertes de détection rattachées — pas juste le même
  acteur au même moment, une vraie preuve commune. Sinon `0`.

### Agrégation par technique (`techniques[]`)

Une technique relancée plusieurs fois dans la journée donne plusieurs
actions, donc plusieurs `D`. Agrégés en **moyenne** (pas médiane : avec 2 à
5 lancements, un raté sur cinq doit peser), avec `d_min`/`d_max` et un
drapeau `unstable` si `d_max - d_min >= 30` (la même attaque passe parfois,
pas toujours — signal utile pour le purple team). `global_detectability` =
moyenne des `d_mean` **par technique**, pas par lancement.

### Pièges déjà rencontrés

- Les constantes (15 s, 120 s, poids 30/20/20/15/15) viennent des fenêtres
  du moteur ou d'une justification simple (demi-vie, `1 - 0.5^n") : ne pas
  les retoucher pour qu'un run précis "ait l'air bien".
- Jamais de crédit MITRE quand les deux `mitre` sont vides (`"" == ""`) :
  testé explicitement.
- `repeat_count`/`last_seen_ms` ne comptent ni en profondeur ni en rapidité :
  toujours `timestamp_ms`, l'instant de la première détection.
- Plus de `SCORER_RESULTS_MAX` (128) lignes de vérité terrain : `truncated`
  à `1`, le reste n'est pas pris en compte.
- `scorer_result_t`/`scorer_report_t` ont grossi (~10 Ko → ~50 Ko) : pas sur
  la pile d'un petit thread (le pipeline appelle `scorer_compute` sous le
  mutex de `app_pipeline.c`, une variable locale suffit, voir `scorer_compute`).
