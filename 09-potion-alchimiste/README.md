# 🧪 TP 09 — La Potion de l'Alchimiste

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Chimie%20(pH)%20%7C%20Physique%20(optique)%20%7C%20Maths-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Le chou rouge est un pH-mètre naturel… et ton Arduino sait lire ses couleurs !**

---

## 1. Le Concept (l'effet « Waouh »)

Fais bouillir du chou rouge : le jus violet obtenu change de couleur selon le liquide qu'on y verse. **Citron : rose. Eau : violet. Bicarbonate : bleu. Lessive diluée : vert.** Ton capteur de couleur « voit » la teinte, l'Arduino estime le **pH**, l'écran affiche *Acide / Neutre / Basique* et la **LED RVB** reproduit exactement la couleur de ta potion. Un vrai laboratoire d'alchimiste !

## 2. Ce que l'on révise (le lien avec les cours)

- **Chimie — Acides et bases, pH** : échelle de 0 à 14, acide (< 7), neutre (7), basique (> 7). L'**indicateur coloré** (la molécule du chou rouge, l'anthocyane) change de couleur selon le pH.
- **Chimie — Solutions du quotidien** : citron, vinaigre (acides), eau (neutre), bicarbonate, savon, lessive (bases).
- **Physique — Optique et lumière** : la lumière blanche est un mélange de couleurs. La **synthèse additive** : rouge + vert + bleu = blanc. Un **filtre rouge** ne laisse passer que le rouge.
- **Physique — Ondes** : un signal dont la **période** diminue quand la lumière augmente (fréquence = 1 ÷ période).
- **Maths — Proportionnalité** : produit en croix pour passer d'une période (µs) à une valeur de 0 à 255.
- **Maths — Angles et interpolation** : la **teinte** est un angle sur un cercle (0° à 360°) ; on relie des points connus par des droites pour estimer le pH.
- **Technologie — Capteur de couleur, PWM, calibration**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : le capteur est réglé à 20 % de sa fréquence maximale. Pose une **feuille blanche** sous le capteur et appuie sur le bouton : c'est la calibration (« voici ce qu'est 255 »).
2. **Action** : toutes les 500 ms, l'Arduino sélectionne tour à tour le filtre **rouge**, **vert**, **bleu** et mesure la période du signal.
3. **Traitement** : période → valeur 0-255 pour R, V, B → **teinte** (angle de 0° à 360°) → **pH estimé** par interpolation entre les points de la table (rose = 2, violet = 7, bleu = 9, vert = 11,5…).
4. **Résultat** : l'écran affiche `R.. V.. B..` puis `pH~7.0 Neutre`. La LED RVB prend la couleur du liquide. Le Moniteur Série détaille tout.

| Couleur du jus | pH approximatif | Exemple |
|---|---|---|
| Rose / rouge | 1 – 3 | jus de citron |
| Rose-violet | 4 – 6 | vinaigre dilué |
| Violet | 7 | eau |
| Bleu | 8 – 10 | eau + bicarbonate |
| Vert | 11 – 12 | eau savonneuse / lessive très diluée |
| Jaune | 13 | (base très forte, non manipulée en classe) |

> ⚠️ **L'estimation du pH est approximative** (±1 unité) : elle dépend du chou, de la concentration, de la lumière. Pour un vrai pH, on utilise un pH-mètre ou du papier pH. À toi de **comparer** !

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Capteur de couleur **TCS3200** (module à 4 LED blanches) | broches : S0, S1, S2, S3, OUT, VCC, GND |
| 1 | **LED RVB à cathode commune** (4 pattes) | la plus longue patte = cathode (−) |
| 3 | Résistances | **220 Ω** |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Bouton poussoir | calibration (`INPUT_PULLUP`) |
| 1 | Breadboard + ~20 fils dupont | |
| — | **Chou rouge**, eau chaude, petits verres transparents (2 cm de liquide), citron, vinaigre, bicarbonate, eau savonneuse | À préparer par l'animateur |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

> 🔒 **Sécurité chimique** : pas de javel, pas de déboucheur, pas de produit corrosif ! Seulement des liquides du quotidien, avec lunettes et gants si possible, et l'animateur près des élèves.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **TCS3200** : VCC → +, GND → −, **S0 → D4**, **S1 → D5**, **S2 → D6**, **S3 → D7**, **OUT → D8**. (Le module a sa propre LED blanche : garde le capteur à **2-3 cm** du verre, à l'abri de la lumière directe.)
3. **LED RVB cathode commune** : la plus longue patte (**cathode**) → rail **GND**. Les 3 autres pattes (rouge, vert, bleu) → chacune une **résistance 220 Ω** → **D9**, **D10**, **D11** (broches PWM `~`).
4. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
5. **Bouton** : une patte sur **D2**, l'autre sur **GND**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| TCS3200 | VCC / GND | **5V** / **GND** | |
| TCS3200 | S0 | **D4** | fréquence (avec S1) |
| TCS3200 | S1 | **D5** | |
| TCS3200 | S2 | **D6** | filtre de couleur |
| TCS3200 | S3 | **D7** | |
| TCS3200 | OUT | **D8** | signal dont on mesure la période |
| LED RVB + 220 Ω | Rouge (via résistance) | **D9** (PWM) | |
| LED RVB + 220 Ω | Vert (via résistance) | **D10** (PWM) | |
| LED RVB + 220 Ω | Bleu (via résistance) | **D11** (PWM) | |
| LED RVB | Cathode (patte la plus longue) | **GND** | |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |
| Bouton | Patte 1 | **D2** | patte 2 → GND |

### Schéma ASCII

```text
        Arduino Uno                         TCS3200
      ┌──────────────┐                   ┌──────────────┐
      │         5V   ├───────────────────┤ VCC          │
      │        GND   ├───────────────────┤ GND          │
      │         D4   ├───────────────────┤ S0           │
      │         D5   ├───────────────────┤ S1           │
      │         D6   ├───────────────────┤ S2           │
      │         D7   ├───────────────────┤ S3           │
      │         D8   ├◄──────────────────┤ OUT          │
      │              │                   └──────────────┘
      │         D9~  ├──[220Ω]── R ┐
      │        D10~  ├──[220Ω]── V ├─ LED RVB (cathode commune)
      │        D11~  ├──[220Ω]── B ┘
      │        GND   ├────────── cathode (patte longue)
      │              │
      │         D2   ├──[ BOUTON ]── GND
      │       A4/A5  ├── SDA/SCL ──► LCD I2C (+ VCC, GND)
      └──────────────┘
```

## 6. Installation & Lancement

1. Installe la bibliothèque **LiquidCrystal I2C**.
2. Ouvre `src/main.ino` dans l'**IDE Arduino**, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
3. **Prépare le jus** : coupe du chou rouge, laisse infuser 10 min dans de l'eau chaude, filtre, laisse refroidir. Verse ~2 cm de jus dans 5 verres.
4. **Calibre le blanc** : place une feuille blanche à ~2 cm du capteur, appuie sur le bouton. (Si tout reste noir ou saturé, change `PERIODE_NOIR_US` : lis la période dans l'obscurité avec le Moniteur Série.)
5. Ajoute dans chaque verre : citron, vinaigre, rien (eau), bicarbonate, eau savonneuse. Place le capteur au-dessus et lis le pH estimé !

### 🧪 Pour l'animateur

```bash
make test-09
```

Les tests simulent le capteur (périodes calculées à partir de couleurs connues) mais ne remplacent pas un essai avec les vrais liquides : les seuils de la table `TABLE_TEINTE` / `TABLE_PH` sont à **ajuster** avec votre chou et votre éclairage (mesurez la teinte de chaque liquide connu dans le Moniteur Série).

## 7. Pour aller plus loin (défis bonus)

1. **Étalonne ta propre table** : mesure la teinte du jus avec 5 liquides dont tu connais le pH (papier pH), puis modifie `TABLE_TEINTE` et `TABLE_PH`. Ton estimation est-elle plus précise ?
2. **Titrage express** : ajoute du bicarbonate **goutte à goutte** dans du jus de citron et note la couleur et le pH estimé à chaque goutte. Trace la courbe pH = f(nombre de gouttes).
