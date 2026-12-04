# 🧂 TP 17 — Le Salinomètre de la Mer Morte

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%204e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Chimie%20(ions%2C%20concentration)%20%7C%20G%C3%A9ographie%20%7C%20Physique-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Dans la mer Morte, on flotte comme un bouchon ! Combien de sel y a-t-il dans ton verre d'eau ?**

---

## 1. Le Concept (l'effet « Waouh »)

Plonge deux vis en acier dans un verre d'eau du robinet : l'écran affiche « Eau douce ». Ajoute du sel, mélange : les **grammes de sel par litre** montent en direct ! Pourquoi ? Parce que le sel qui se dissout libère des **ions** qui transportent le courant électrique. Plus il y en a, mieux l'eau conduit. Tu peux alors fabriquer de l'« eau de mer » (35 g/L), voire de la « mer Morte »… et comprendre pourquoi on y flotte (275 g/L !).

## 2. Ce que l'on révise (le lien avec les cours)

- **Chimie — Dissolution et ions** : le sel (NaCl) se dissout en ions **Na⁺** et **Cl⁻**. Une solution d'eau salée **conduit** le courant ; l'eau pure presque pas.
- **Chimie — Concentration massique** : *Cm = masse de soluté ÷ volume de solution* (en **g/L**). Exemple : 10 g de sel dans 1 L → 10 g/L.
- **Chimie — Dilution et solution saturée** : on ne peut pas dissoudre autant de sel qu'on veut (environ 360 g/L à 20 °C).
- **Géographie — Mers et océans** : salinité moyenne de l'eau de mer ≈ **35 g/L**, mer Baltique ≈ 7, **mer Morte ≈ 275**. Pourquoi la mer Morte est-elle si salée (évaporation sans exutoire) ?
- **Physique — Électricité** : pont diviseur de tension, résistance (Ω), **conductance** *G = 1 ÷ R* (siemens), loi d'Ohm.
- **Physique — Flottaison** : plus l'eau est salée, plus elle est **dense** : on flotte mieux.
- **Techno — Calibration, électrolyse, compensation de température**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : le courant est **coupé** (broche D7 à LOW). Toutes les 500 ms, une mesure démarre.
2. **Action** : l'Arduino met **D7 à HIGH** (5 V) pendant 20 ms seulement, le temps de lire la tension du pont diviseur, puis remet **D7 à LOW** immédiatement. *Le courant ne passe dans l'eau que ~4 % du temps → pas d'électrolyse !*
3. **Traitement** : tension → résistance de l'eau → conductance (mS) → conductivité (mS/cm, corrigée de la température) → **concentration (g/L)** `Cm ≈ 0,58 × conductivité`.
4. **Résultat** : `Sel: 35.2 g/L` et `Eau de mer` sur l'écran. Au-delà de **60 g/L**, la relation n'est plus linéaire : l'écran affiche « Hors plage fiable ».

> 🔬 **Électrolyse** : un courant continu dans l'eau salée décompose l'eau (bulles d'hydrogène et d'oxygène) et **rouille** l'électrode reliée au +. Pour l'éviter, on n'alimente que pendant la mesure. On peut aussi inverser le sens du courant (défi bonus).

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Résistance | **1 kΩ** (marron-noir-rouge) |
| 2 | **Vis inox** (ou 2 clous inox) + fils | les 2 électrodes |
| 1 | Bouton poussoir | calibration (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Verre (plastique de préférence) + pince pour fixer les vis à 2 cm d'écart | |
| — | Sel de cuisine, balance (précision 0,1 g), eau, éprouvette graduée de 100 mL | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **GND** → rail bleu (−). Le **5 V du pont est fourni par la broche D7** (pas par le rail 5V !) : c'est elle qui coupe le courant entre les mesures.
2. **Pont diviseur** : **D7 → résistance 1 kΩ → point X**. Le point X va **à A0** et à l'**électrode 1** (vis n°1). L'**électrode 2** (vis n°2) va au **GND**.
3. Fixe les 2 vis **parallèles, à 2 cm l'une de l'autre**, plongées sur la même profondeur (3 cm). **Toujours la même disposition** entre deux mesures !
4. **Bouton** : une patte sur **D2**, l'autre au **GND**.
5. **LCD I2C** : VCC → 5V, GND → GND, **SDA → A4**, **SCL → A5**.
6. **Sécurité** : 5 V très basse tension, sans danger. Garde le LCD et l'Arduino **loin de l'eau** !

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Résistance 1 kΩ | Patte 1 | **D7** | alimentation du pont, seulement pendant la mesure |
| Résistance 1 kΩ | Patte 2 (point X) | **A0** | + électrode 1 |
| Électrode 1 (vis inox) | — | **A0** (point X) | |
| Électrode 2 (vis inox) | — | **GND** | |
| Bouton calibration | Patte 1 | **D2** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
   D7 ──[ 1 kΩ ]──┬──────────► A0
                  │
              ┌───┴───┐ ┌───────┐
              │ vis 1 │ │ vis 2 │──────► GND
              └───┬───┘ └───┬───┘
        ~~~~~~~~~~│~~~~~~~~~│~~~~~~~~~  eau salée (Na+  Cl-)
                  └──→ ions ←──┘        le courant passe par les ions

   Rref = 1 kΩ en haut, R eau en bas :
   tension en A0 = 5 V × R_eau / (1 kΩ + R_eau)
   plus l'eau est salée → R_eau diminue → tension en A0 diminue.
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. **Calibration** (indispensable !) : dissous **10 g de sel dans 1 L d'eau** (ou 1 g dans 100 mL), plonge les vis, **appuie sur le bouton** : « Calibre ! K=… ». Cette étape ajuste la constante *K* de **ta** cellule (taille et écart des vis).
3. Rince les vis à l'eau douce, puis mesure : eau du robinet, eau + 1 c. à café de sel, etc. Compare avec ta pesée.
4. Après la séance : **sèche** les vis et frotte-les au papier de verre si elles sont ternies.

### 🧪 Pour l'animateur

```bash
make test-17
```

Les tests simulent l'eau (résistance calculée pour 0,5 à 100 g/L), la calibration, le court-circuit, et vérifient que **le courant n'est actif que ~4 % du temps** (pas d'électrolyse continue). Le facteur 0,58 g/L par mS/cm est une **approximation** pour le NaCl entre 0 et 40 g/L : la mer Morte (275 g/L) sort de la plage fiable.

## 7. Pour aller plus loin (défis bonus)

1. **Courbe d'étalonnage** : prépare 0, 5, 10, 20, 30, 40 g/L. Note la conductivité pour chacun et trace *conductivité = f(concentration)*. C'est une droite ? Jusqu'où ?
2. **Inverse le courant** : ajoute une 2ᵉ broche (D8) reliée à l'autre vis : fais circuler le courant 10 ms dans un sens puis 10 ms dans l'autre (**courant alternatif**). Les vis rouillent-elles moins ? Pourquoi ?
