# 🔥 TP 35 — Le Calorimètre : quel est ce métal ?

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(3e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique-Chimie%20(%C3%A9nergie%20thermique)%20%7C%20Maths%20(%C3%A9quations)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Un petit objet métallique inconnu… et un thermomètre. Ton Arduino devine de quel métal il s'agit !**

---

## 1. Le Concept (l'effet « Waouh »)

Chauffe un morceau de métal dans de l'eau chaude, puis plonge-le dans un verre isolé d'eau froide. Le métal **cède** de la chaleur, l'eau en **gagne**, jusqu'à ce qu'ils soient à la **même température**. Selon le métal, l'eau chauffe plus ou moins : l'aluminium « stocke » beaucoup plus de chaleur que le plomb ! Ton Arduino mesure les températures, calcule la **chaleur massique** du métal et te dit : *« ~ Aluminium »*.

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique-Chimie — Énergie thermique** : pour chauffer une masse *m* d'une quantité ΔT, il faut une énergie **Q = m × c × ΔT**. *c* est la **chaleur massique** (en J/kg/°C) : l'**eau** a la plus grande valeur courante, **4 180 J/kg/°C**.
- **Physique-Chimie — Transferts thermiques** : la chaleur passe spontanément du **chaud** vers le **froid** jusqu'à l'**équilibre thermique**. Conservation de l'énergie : *Q perdue par le métal = Q gagnée par l'eau* (méthode des **mélanges**).
- **Maths — Équations du 1ᵉʳ degré** : on **isole c** dans *m_métal × c × (T_métal − T_éq) = m_eau × c_eau × (T_éq − T_eau)*.
- **Maths — Unités et conversions** : g ↔ kg, J/g/°C ↔ J/kg/°C (× 1000).
- **Techno — Capteur numérique DS18B20, étapes validées par un bouton, détection d'un maximum**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : écran `1)Eau froide [OK]` : la sonde est dans l'eau froide du calorimètre. Tu valides quand la température est stable.
2. **Action** : `2)Metal chaud[OK]` : tu mets la sonde dans le **bain chaud** où le métal a chauffé 5 minutes. Tu valides.
3. **Traitement** : `3)Equilibre [OK]` : tu sors le métal (avec une pince !), tu le plonges **vite** dans le calorimètre, tu y remets la sonde et tu remues doucement. L'Arduino suit la **température maximale** atteinte par l'eau. Quand elle ne monte plus, tu valides.
4. **Résultat** : `c = m_eau × 4,18 × (T_éq − T_eau) ÷ (m_métal × (T_métal − T_éq))`. L'écran affiche `c=897 J/kg/C` et `~ Aluminium`. Le Moniteur Série détaille les énergies en joules.

| Métal | Chaleur massique (J/kg/°C) |
|---|:--:|
| Aluminium | 897 |
| Fer / acier | 450 |
| Cuivre | 385 |
| Étain | 228 |
| Plomb | 129 |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Sonde **DS18B20** étanche | |
| 1 | Résistance **4,7 kΩ** | pull-up DATA → 5 V |
| 1 | Bouton poussoir | validation (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | **Calorimètre** : gobelet en polystyrène (ou thermos) avec couvercle percé | isole de l'extérieur |
| 1 | **Balance** (précision 1 g), éprouvette graduée | peser l'eau et le métal |
| 1 | Objet **métallique** de 40 à 60 g (écrou, barre, rondelle…) + pince, ficelle | à chauffer dans de l'eau chaude (≈ 90 °C) |
| 1 | Casserole d'eau chaude **avec l'animateur** | manipulation dangereuse seule |

**Bibliothèques à installer** : `OneWire`, `DallasTemperature`, `LiquidCrystal I2C`.

> 🔥 **Sécurité** : **jamais seul** avec de l'eau chaude (≈ 90 °C). Utilise une pince, des gants, et manipule à distance du bord de la table. L'Arduino reste loin de l'eau !

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **DS18B20** : fil **rouge → 5V**, **noir → GND**, **jaune (DATA) → D2**, avec une **résistance 4,7 kΩ entre D2 et 5V**.
3. **Bouton** : une patte sur **D3**, l'autre au GND.
4. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
5. Modifie dans le code `MASSE_EAU_G` et `MASSE_METAL_G` avec **tes** pesées.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| DS18B20 | VCC (rouge) | **5V** | |
| DS18B20 | DATA (jaune) | **D2** | + 4,7 kΩ vers 5V |
| DS18B20 | GND (noir) | **GND** | |
| Bouton | Patte 1 | **D3** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
                      sonde DS18B20 (étanche)
                           │
             ┌─────────────┴────────────┐
             │   calorimètre isolé       │
             │   ≈≈≈ 200 g d'eau ≈≈≈     │   ← le métal chaud (50 g, 90 °C) plonge dedans
             └──────────────────────────┘

   Avant : eau 20 °C, métal 90 °C       Après : équilibre à T_éq
   Q métal perdue = Q eau gagnée :   m_métal × c × (90 − T_éq) = m_eau × 4,18 × (T_éq − 20)
```

## 6. Installation & Lancement

1. Installe les bibliothèques, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Pèse** 200 g d'eau froide dans le calorimètre, et ton métal. Corrige `MASSE_EAU_G` et `MASSE_METAL_G` dans le code.
3. Sonde dans l'eau froide : valide (étape 1). Chauffe le métal 5 min dans de l'eau chaude, mets la sonde dans ce bain, valide (étape 2).
4. Sors le métal avec la pince, plonge-le **vite** dans le calorimètre, replonge la sonde, remue doucement. Quand la température se stabilise, valide (étape 3).
5. Lis le résultat. Refais avec un 2ᵉ métal.

### 🧪 Pour l'animateur

```bash
make test-35
```

Les tests simulent l'expérience complète pour 5 métaux (température d'équilibre calculée par la formule), la sonde absente, le déplacement de la sonde du bain chaud (qui ne doit pas fausser le maximum) et une mesure invalide. En vrai, les **pertes de chaleur** font sous-estimer *c* de 5 à 15 % : plus ton calorimètre est isolé, meilleur est le résultat.

## 7. Pour aller plus loin (défis bonus)

1. **Estime les pertes** : refais la même expérience avec le gobelet seul, puis avec un 2ᵉ gobelet autour (isolation). Quelle erreur sur *c* ? Comment l'améliorer ?
2. **Pourquoi l'eau ?** Calcule l'énergie qu'il faut pour chauffer 1 kg d'eau de 20 °C à 100 °C (Q = 1 × 4180 × 80 ≈ 334 kJ). À combien de secondes de bouilloire de 2 000 W cela correspond-il ?
