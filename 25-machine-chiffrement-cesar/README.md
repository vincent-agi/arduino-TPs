# 🏛️ TP 25 — La Machine à Chiffrer de Jules César

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%204e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Maths%20(calcul%20litt%C3%A9ral)%20%7C%20Techno%20(ASCII%2C%20cha%C3%AEnes)%20%7C%20Histoire-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **« Veni, vidi, vici »… mais en code secret ! Cache tes messages comme un général romain.**

---

## 1. Le Concept (l'effet « Waouh »)

Il y a 2 000 ans, **Jules César** envoyait ses ordres militaires en **décalant chaque lettre de 3 places** : A devenait D, B devenait E… Un messager capturé ne lisait que du charabia ! Ta machine fait pareil : tu choisis la **clé** *k* avec un potentiomètre, tu tapes un message dans l'ordinateur, et l'Arduino le chiffre **en te montrant le calcul lettre par lettre**. Un bouton passe en mode **déchiffrement** (LED rouge) pour lire le message d'un camarade. Et si tu intercepte un message sans connaître la clé ? Tu peux le « casser » en 25 essais seulement !

## 2. Ce que l'on révise (le lien avec les cours)

- **Maths — Calcul littéral** : la lettre est remplacée par une **variable** *x* (son rang : A = 0, B = 1, … Z = 25). Chiffrer : **y = (x + k) mod 26**. Déchiffrer : **x = (y − k) mod 26**. On **substitue** les valeurs dans une expression algébrique.
- **Maths — Division euclidienne et reste** : « *mod 26* » = **le reste de la division par 26**. 27 mod 26 = 1 : après Z, on repart de A. Les nombres négatifs : −2 + 26 = 24.
- **Maths — Composition de fonctions** : chiffrer avec *k₁* puis *k₂* revient à chiffrer avec *k₁ + k₂* (voir défi n° 2).
- **Maths — Dénombrement** : il n'y a que **25 clés** possibles : c'est pour ça que le chiffre de César est **très facile à casser** !
- **Technologie — Codage ASCII** : un caractère est un **nombre** : 'A' = 65, 'a' = 97 (32 de plus). Passer en majuscules : soustraire 32. Le rang d'une lettre = son code − 65.
- **Technologie — Chaînes de caractères** : un texte est un **tableau de caractères** terminé par `'\0'`, qu'on parcourt avec une boucle.
- **Histoire — L'Antiquité romaine, la guerre des Gaules, l'histoire de la cryptographie** : César, la scytale spartiate, Enigma (1940), le chiffrement moderne.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : la **LED verte** est allumée (mode CHIFFRER). L'écran affiche `CHIFFRER k=3` et l'expression `(x+3)%26`. Tourne le potentiomètre : *k* varie de 1 à 25 et l'expression change (`(x+12)%26`…).
2. **Action** : tu appuies sur le **bouton** : mode DÉCHIFFRER, **LED rouge**, écran `DECHIFFRER k=3` / `(y-3)%26`. Un autre appui revient au chiffrement.
3. **Traitement** : tu ouvres le **Moniteur Série** (9600 bauds, « Nouvelle ligne » activé), tu tapes ton message et tu appuies sur **Entrée**. L'Arduino passe tout en **majuscules**, ne modifie **que les lettres A-Z** (les espaces, chiffres et ponctuation sont conservés) et affiche le **détail de chaque calcul** :
   ```
   S (x=18) + 3 = 21 -> V
   Y (x=24) + 3 = 27 -> 27 mod 26 = 1 -> B
   ```
   et en déchiffrement :
   ```
   V (y=21) - 3 = 18 -> S
   B (y=1) - 3 = -2 -> -2 + 26 = 24 -> Y
   ```
4. **Résultat** : `Resultat : VDOXW` dans le Moniteur Série, et sur l'écran LCD (ligne 2). S'il dépasse 16 caractères, il **défile**. Si tu changes *k* ou le mode, l'écran revient à l'expression.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Potentiomètre** | 10 kΩ, linéaire : choisit la clé *k* |
| 1 | Bouton poussoir | change le mode |
| 1 | Résistance **10 kΩ** | pull-down du bouton |
| 2 | LED (1 verte, 1 rouge) | 5 mm |
| 2 | Résistances | **220 Ω** |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~16 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

> ℹ️ Les lettres **accentuées** (é, è, ç…) ne sont pas des lettres de l'alphabet de César : elles sont recopiées **telles quelles**. Pour un message secret, évite-les ou remplace-les par leur lettre sans accent (é → e).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Potentiomètre** : patte de gauche → **GND**, patte de droite → **5V**, **patte du milieu (curseur) → A0**.
3. **Bouton + pull-down** : une patte du bouton au **5V**, l'autre patte à la **broche D8**. La résistance **10 kΩ** relie cette même patte (côté D8) au **GND** : bouton relâché = 0 V (LOW) ; bouton appuyé = 5 V (HIGH).
4. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche Arduino ; **cathode (patte courte, −)** → rail GND.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Potentiomètre | Patte 1 / patte 3 | **GND** / **5V** | |
| Potentiomètre | Patte 2 (curseur) | **A0** | clé *k* de 1 à 25 |
| Bouton | Patte 1 | **5V** | |
| Bouton | Patte 2 | **D8** | + résistance 10 kΩ vers GND (pull-down) |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | chiffrer ; cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D5** | déchiffrer ; cathode → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
                     Arduino Uno
                  ┌───────────────┐
   POTENTIOMÈTRE  │          5V   ├───┬────────────┐
    ┌────────┐    │         GND   ├─┐ │            │
 GND┤1       │    │               │ │ │         ┌──┴──┐
 A0 ◄┤2   ◄──┼────┤ A0            │ │ │         │BOUT.│
  5V┤3       │    │          D8   ├─┼─┼────┬────┴──┬──┘
    └────────┘    │               │ │ │    │     [10 kΩ]
                  │          D4   ├─[220Ω]─►|─ verte   │
                  │          D5   ├─[220Ω]─►|─ rouge  GND
                  │        A4/A5  ├──► LCD I2C        │
                  └───────────────┘                   │
                         rail GND (−) ────────────────┘

   Alphabet :  A  B  C  D  E ...  X  Y  Z
   rang x :    0  1  2  3  4 ... 23 24 25      x + 3  →  D E F G H ... A B C
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Ouvre le **Moniteur Série** (**9600 bauds**, et choisis **« Nouvelle ligne »** ou « Retour chariot » en bas de la fenêtre).
3. Tourne le potentiomètre : *k* = 3 (comme César). Tape `Veni vidi vici` puis **Entrée** : le détail du calcul s'affiche et le résultat apparaît sur l'écran.
4. Appuie sur le bouton (LED rouge), tape le message chiffré avec la même clé : tu retrouves le message d'origine !
5. **À deux** : un élève chiffre, l'autre déchiffre, sans se dire la clé à voix haute !

### 🧪 Pour l'animateur

```bash
make test-25
```

Les tests vérifient les formules (4 000+ cas : toutes les clés, toutes les lettres, aller-retour, ponctuation, accents), le détail des calculs, l'écran, le défilement, le bouton et le double chiffrement. Le sketch a aussi été **compilé avec `arduino-cli`** pour la carte Uno.

## 7. Pour aller plus loin (défis bonus)

1. **La force brute** : un camarade te donne un mot chiffré **sans te dire la clé** (ex. `QHXI`). Mets la machine en mode DÉCHIFFRER et **teste les 25 clés une par une avec le potentiomètre**, en tapant le mot à chaque fois, jusqu'à ce que le résultat ait un **sens**. Combien d'essais au maximum ? Pourquoi un tel code est-il facile à casser par un ordinateur (quelques microsecondes !) ?
2. **Double verrouillage** : chiffre un message avec **k₁ = 4**, puis **rechiffre** le résultat avec **k₂ = 7**. Quelle **clé unique** permet de tout déchiffrer d'un seul coup ? **Preuve par le calcul littéral** : après le 1er chiffrement, *y₁ = (x + 4) mod 26* ; après le 2ᵉ, *y₂ = (y₁ + 7) mod 26 = (x + 4 + 7) mod 26 = (x + 11) mod 26*. Il suffit donc de **déchiffrer avec k = 11**. Plus généralement, *k₁ puis k₂* équivaut à *(k₁ + k₂) mod 26*. Que se passe-t-il avec *k₁ = 13* et *k₂ = 13* ? Le double chiffrement est-il plus sûr ? (Non !)
