# 🧂❄️ TP 36 — Pourquoi sale-t-on les routes ?

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Chimie%20(solutions%2C%20changements%20d'%C3%A9tat)%20%7C%20Maths%20%7C%20EMC-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Du sel sur la neige et la glace fond ! Mais de combien baisse la température de congélation ? Ton Arduino la mesure.**

---

## 1. Le Concept (l'effet « Waouh »)

Mets deux gobelets de 100 mL au congélateur : un d'**eau douce**, l'autre d'**eau salée** (10 g de sel). Une sonde de température plonge dans chacun. L'eau douce gèle à **0 °C**… mais l'eau salée reste liquide bien en dessous : elle ne gèle que vers **−6 °C** ! L'Arduino repère le **palier** de congélation (la température reste fixe pendant que l'eau gèle) et compare avec la **théorie**. C'est exactement ce que fait le sel de déneigement : la glace fond à −5 °C parce que le sel **abaisse** son point de congélation.

## 2. Ce que l'on révise (le lien avec les cours)

- **Chimie — Changements d'état** : fusion/solidification de l'eau à 0 °C. Pendant un changement d'état d'un corps pur, la **température reste constante** (le **palier**).
- **Chimie — Solutions** : un **soluté** (sel) dissous dans un **solvant** (eau). **Dissolution** : le sel libère des **ions** Na⁺ et Cl⁻. L'eau salée ne gèle qu'à une température **plus basse** (**cryoscopie**).
- **Chimie — Masse molaire et quantité de matière** : *n = m ÷ M* ; **molalité** = mol de sel par kg d'eau.
- **Maths — Proportionnalité** : *ΔT = 1,86 × 2 × m(sel)/M ÷ m(eau)*. Doubler la masse de sel double l'abaissement (jusqu'à la limite de −21 °C).
- **Maths — Statistiques** : amplitude (écart entre max et min) d'une série de mesures ; moyenne ; détection d'un palier.
- **EMC / Environnement** : salage des routes, sécurité routière, **pollution** des sols et de l'eau par le sel.
- **Techno — Deux sondes sur un bus 1-Wire, fenêtre glissante de mesures**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino lit la masse de sel réglée par le potentiomètre (0 à 30 g pour 100 mL) et suit les **deux sondes**.
2. **Action** : toutes les 5 secondes, une mesure de chaque gobelet (sans bloquer le programme).
3. **Traitement** : il garde les **24 dernières mesures** (2 minutes). S'il y a un **palier** (écart max − min < 0,25 °C, température ≤ 1 °C), alors l'eau est en train de **geler** : il note le point de congélation.
4. **Résultat** : l'écran alterne 3 pages : températures `D:-2.5 S:-9.0`, théorie `Sel: 10g/100mL / Theorie -6.4C`, mesures `Mesure D:0.0 / Mesure S:-6.3`. Le Moniteur Série annonce : « L'eau SALÉE gèle à −6,3 °C — le sel a abaissé le point de congélation de 6,3 °C (théorie : 6,4 °C) ».

| Sel pour 100 mL | Point de congélation théorique |
|:--:|:--:|
| 0 g | 0 °C |
| 3,5 g (eau de mer ≈ 35 g/L) | −2,2 °C |
| 10 g | −6,4 °C |
| 20 g | −12,7 °C |
| plus de 33 g | −21 °C (limite avec le sel de cuisine) |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 2 | Sondes **DS18B20** étanches | sur le **même** bus |
| 1 | Résistance **4,7 kΩ** | pull-up DATA → 5 V (une seule pour les 2 sondes) |
| 1 | **Potentiomètre** | 10 kΩ : masse de sel (0 à 30 g) |
| 1 | Bouton poussoir | recommencer (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 2 | Gobelets (de 150 mL environ) | un d'**eau douce**, un d'**eau salée** |
| 1 | Balance (précision 0,1 g), sel de cuisine fin, éprouvette | |
| 1 | **Congélateur** (ou bac de glace + sel : −10 °C) | passage du câble dans le joint de porte |

**Bibliothèques à installer** : `OneWire`, `DallasTemperature`, `LiquidCrystal I2C`.

> ❄️ **Astuce** : pour un refroidissement rapide **sans congélateur**, plonge les gobelets dans un grand bac de **glaçons + beaucoup de sel** (mélange réfrigérant ≈ −15 °C). Remue l'eau des gobelets doucement.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **2 sondes DS18B20** : **rouge → 5V**, **noir → GND**, **jaune (DATA) → D2** (les deux sondes ensemble) ; **résistance 4,7 kΩ entre D2 et 5V**.
3. **Potentiomètre** : patte gauche → **GND**, patte droite → **5V**, **curseur → A0**.
4. **Bouton** : une patte sur **D3**, l'autre au GND. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
5. **Sonde n° 0 = eau douce, n° 1 = eau salée** : si tu les inverses, échange les gobelets (ou les valeurs dans le code).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| DS18B20 (×2) | VCC / GND | **5V** / **GND** | |
| DS18B20 (×2) | DATA | **D2** | + 4,7 kΩ vers 5V |
| Potentiomètre | Curseur | **A0** | masse de sel |
| Bouton | Patte 1 | **D3** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
       gobelet D (eau douce)          gobelet S (eau + 10 g de sel)
         ┌────────────┐                  ┌────────────┐
         │  sonde 0 ─┐│                  │  sonde 1 ─┐│
         └───────────┼┘                  └───────────┼┘
                     └────────── D2 ─────────────────┘
                         + résistance 4,7 kΩ vers 5V

     Température
        8 °C ╲                   Eau douce : palier à 0 °C
         0 °C ─╲___________________________
                 ╲
       −6 °C ─────╲_______________________   Eau salée : palier à −6,4 °C
```

## 6. Installation & Lancement

1. Installe les bibliothèques, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Prépare** : gobelet D = 100 mL d'eau du robinet ; gobelet S = 100 mL d'eau + **10 g** de sel (dissous !). Règle le potentiomètre sur **10 g**.
3. Plonge une sonde dans chaque gobelet (à mi-hauteur), mets-les au congélateur. Passe le câble dans la porte.
4. Observe les températures. Après 30 à 60 minutes, les paliers apparaissent. Compare le point de congélation **mesuré** et **théorique**.
5. Sors les gobelets, goûte… non ! Ne goûte **jamais** : tu manipules des sondes et des câbles.

### 🧪 Pour l'animateur

```bash
make test-36
```

Les tests simulent un refroidissement de 55 minutes avec paliers à 0 °C et −6,4 °C, les cas sans palier, les 3 pages de l'écran, la sonde absente et la formule de cryoscopie. Dans un vrai congélateur, l'eau salée peut aussi **surfondre** (rester liquide sous son point de congélation puis geler d'un coup) : le palier reste détectable.

## 7. Pour aller plus loin (défis bonus)

1. **Le meilleur dosage** : prépare 5 gobelets avec 0, 5, 10, 15, 20 g de sel. Trace *point de congélation = f(masse de sel)* : obtiens-tu une droite ? Jusqu'où ?
2. **Sel ou sucre ?** Refais l'expérience avec du **sucre** (même masse). Pourquoi l'abaissement est-il bien plus faible ? (Indice : une molécule de sucre ne se casse pas en ions, et elle pèse beaucoup plus.)
