# 🌻 TP 19 — Le Tournesol Robotique

![Niveau](https://img.shields.io/badge/Niveau-Primaire%20(CM2)%20%2F%206e-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(phototropisme)%20%7C%20Technologie%20(servomoteur)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Les plantes cherchent la lumière. Ton robot aussi : approche une lampe et regarde la fleur se tourner !**

---

## 1. Le Concept (l'effet « Waouh »)

Un tournesol suit le Soleil de l'est à l'ouest pendant la journée. Ton **tournesol robot** fait pareil avec une lampe de poche : deux « yeux » (photorésistances) séparés par un carton comparent la lumière à gauche et à droite, et un petit moteur tourne la fleur **vers le côté le plus éclairé**. Déplace la lampe : la fleur la suit ! La nuit, comme un vrai tournesol, elle se **retourne vers l'est** pour attendre le soleil levant.

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Phototropisme** : les plantes **poussent et se tournent vers la lumière** pour faire la **photosynthèse** (elles fabriquent leur nourriture avec lumière, eau et CO₂). Les jeunes tournesols suivent le soleil, c'est l'**héliotropisme**.
- **SVT — Réaction des êtres vivants à leur environnement** : stimulus (la lumière) → récepteur (capteur) → traitement → réponse (mouvement).
- **Physique — La lumière** : elle se propage en ligne droite, le carton fait de l'ombre. La **photorésistance** voit sa résistance **baisser** quand elle est éclairée.
- **Maths — Comparaison et proportionnalité** : « plus l'écart est grand, plus le moteur tourne vite » (asservissement proportionnel), plage de valeurs 0-1023, angles de 0° à 180°.
- **Techno — Servomoteur, capteurs, régulation** : le moteur tourne à un angle précis ; **zone morte** pour éviter de trembler ; retour à l'est la nuit.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : la fleur est au centre (90°). Toutes les 40 ms, l'Arduino se réveille.
2. **Action** : il lit les deux photorésistances (moyenne de 8 lectures chacune).
3. **Traitement** : `écart = droite − gauche`. Si l'écart est petit (zone morte de 30), rien ne bouge. Sinon, le **pas** est proportionnel à l'écart : de 1° à 3° maximum. Si les deux côtés sont très sombres, c'est la **nuit**.
4. **Résultat** : le servo tourne la fleur vers le côté le plus lumineux. De jour : elle suit la lampe. La nuit (après 8 s) : elle revient **doucement vers l'est** (10°), et au « lever du jour » elle repart à la chasse à la lumière.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 2 | **Photorésistances** (LDR) | ex. GL5528 |
| 2 | Résistances | **10 kΩ** (marron-noir-orange) |
| 1 | **Micro-servomoteur SG90** | 3 fils : marron (GND), rouge (5 V), orange (signal) |
| 1 | **Séparateur en carton** (planchette noire, ~8 cm de haut) | entre les 2 LDR |
| 1 | Fleur en papier + tige (paille/baguette) collée sur le bras du servo | à décorer ! |
| 1 | Lampe de poche (ou lampe de bureau) | |
| 1 | Breadboard + ~12 fils dupont | |

**Bibliothèque : `Servo`** (déjà fournie avec l'IDE).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Chaque LDR forme un pont diviseur** avec une résistance 10 kΩ : une patte de la **LDR au 5V**, l'autre patte au **point X** ; la résistance **10 kΩ relie X au GND** ; **X va à l'entrée analogique**. Résultat : plus il y a de lumière, plus la valeur lue **monte**.
   - LDR **gauche** → point X relié à **A0**.
   - LDR **droite** → point X relié à **A1**.
3. **Servo SG90** : fil **marron → GND**, **rouge → 5V**, **orange → D9**.
4. Place les deux LDR **de chaque côté du séparateur en carton**, orientées vers le haut/l'avant et **côte à côte** : le carton fait de l'ombre au capteur opposé.
5. Colle la fleur sur le bras du servo : elle tourne avec lui.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| LDR gauche | Patte 1 | **5V** | patte 2 → point X (A0) |
| Résistance 10 kΩ gauche | Patte 1 (point X) / patte 2 | **A0** / **GND** | pont diviseur |
| LDR droite | Patte 1 | **5V** | patte 2 → point X (A1) |
| Résistance 10 kΩ droite | Patte 1 (point X) / patte 2 | **A1** / **GND** | pont diviseur |
| Servo SG90 | Fil orange (signal) | **D9** (PWM) | |
| Servo SG90 | Fil rouge / marron | **5V** / **GND** | |

### Schéma ASCII

```text
                 🌻  (fleur collée sur le bras du servo)
                  │
              [ SERVO SG90 ]
                  │            ☀ lampe →
      ┌───────────┴───────────┐
      │ ┌─────┐ ║ carton ║ ┌─────┐ │
      │ │LDR G│ ║        ║ │LDR D│ │
      │ └──┬──┘ ║        ║ └──┬──┘ │
      └────┼────╨────────╨────┼────┘
           │                  │

   5V ──[LDR G]──┬── A0        5V ──[LDR D]──┬── A1
                 │                          │
              [10kΩ]                      [10kΩ]
                 │                          │
                GND                        GND

   Servo : orange → D9 ; rouge → 5V ; marron → GND
   Si droite plus lumineuse que gauche → le servo tourne vers la droite.
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Éclaire le tournesol **de face** : il reste centré. Déplace la lampe à **droite** : la fleur tourne à droite. À **gauche** : elle revient.
3. **Si la fleur tourne dans le mauvais sens**, inverse les deux LDR (A0 ↔ A1) ou change `ecartLumiere` en `gauche − droite`.
4. Éteins la lampe (ou couvre les capteurs) : après 8 s, la fleur se retourne vers l'**est**. Rallume : elle repart.

### 🧪 Pour l'animateur

```bash
make test-19
```

Les tests simulent la lampe qui bouge (le capteur de lumière dépend de l'angle de la fleur) et vérifient la convergence vers la lampe, la zone morte, les butées et le retour à l'est. Le **séparateur en carton** est essentiel : sans lui, les deux LDR reçoivent presque la même lumière.

## 7. Pour aller plus loin (défis bonus)

1. **L'expérience de la vraie plante** : place un haricot en germination dans une boîte à chaussures avec **un seul trou** de lumière. Que se passe-t-il en une semaine ? Compare à ton robot.
2. **Plus fin, plus vite** : change `ZONE_MORTE` (10, 30, 100) et `PAS_MAX_DEGRES` (1, 3, 10). Que se passe-t-il : la fleur **tremble**-t-elle ? est-elle **trop lente** ? Trouve le meilleur réglage.
