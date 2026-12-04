# 🌧️ TP 26 — Le Pluviomètre à Bascule

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(6e%20--%204e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(cycle%20de%20l'eau)%20%7C%20Maths%20(aires%2C%20volumes)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Il a plu combien ? Pas « beaucoup » : 12,7 millimètres ! Mesure la pluie comme un météorologue.**

---

## 1. Le Concept (l'effet « Waouh »)

Un **entonnoir** recueille la pluie et la verse dans un **petit godet à bascule**. Quand il contient 2 mL, il **bascule** avec un « clac » : un aimant passe devant un capteur et l'Arduino compte **une bascule**. À l'écran : le **total de pluie en mm**, l'**intensité en mm/h** et un niveau (*Faible, Modérée, Forte…*). Pas de pluie ? Fais-la toi-même avec un arrosoir au-dessus de l'entonnoir !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Cycle de l'eau et météo** : évaporation, condensation, précipitations ; mesurer la pluie sur plusieurs jours ; différence entre **cumul** (total) et **intensité** (rythme).
- **Maths — Aire d'un disque** : *S = π × r²*. L'ouverture de 10 cm de diamètre a une surface de 78,5 cm².
- **Maths — Volumes et conversions** : 1 mL = 1 cm³. *hauteur (mm) = volume (cm³) ÷ surface (cm²) × 10*. **1 mm de pluie = 1 litre par m²**.
- **Maths — Proportionnalité** : intensité en mm/h = mm sur 10 min × 6. Si on double le diamètre, la surface est multipliée par **4**.
- **Techno — Capteur tout-ou-rien (reed), anti-rebond, historique glissant** de 60 minutes.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : les compteurs sont à zéro. L'Arduino calcule combien de mm vaut une bascule (`0,255 mm` pour 2 mL et un entonnoir de 10 cm).
2. **Action** : à chaque bascule, l'aimant ferme le **reed** : la broche D2 passe à LOW.
3. **Traitement** : +1 bascule (en ignorant les rebonds < 150 ms), rangée dans la case de la **minute en cours** d'un historique de 60 minutes. Intensité = bascules des 10 dernières minutes × 0,255 mm × 6.
4. **Résultat** : `Total: 12.7 mm` / `5.1mm/h Moderee`. Le bouton remet tout à zéro.

| Intensité | Niveau |
|---|---|
| 0 | Sec |
| moins de 2,5 mm/h | Faible |
| 2,5 à 7,6 mm/h | Modérée |
| 7,6 à 50 mm/h | Forte |
| plus de 50 mm/h | Violente |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Capteur **reed** (ampoule à lames souples) | ferme le circuit près d'un aimant |
| 1 | Petit aimant | collé sur le godet |
| 1 | Godet basculeur (auget) | 2 coupelles collées sur un pivot (bascule à ~2 mL) |
| 1 | Entonnoir | diamètre d'ouverture mesuré avec une règle |
| 1 | Bouton poussoir | remise à zéro |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + fils dupont | **ne pas laisser l'électronique sous la pluie** : boîtier étanche |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

> 💧 **Étalonnage** : verse 100 mL d'eau avec une seringue : compte les bascules. Volume d'une bascule = 100 ÷ nombre de bascules. Recopie-le dans `VOLUME_BASCULE_ML`.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **GND** → rail bleu (−). Pas de 5 V nécessaire pour le reed.
2. **Reed** : une patte sur **D2**, l'autre au **GND** (`INPUT_PULLUP` : LOW quand l'aimant est devant).
3. **Bouton** : une patte sur **D3**, l'autre au **GND**.
4. **LCD I2C** : VCC → 5V, GND → GND, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Reed | Patte 1 | **D2** | patte 2 → GND |
| Bouton RAZ | Patte 1 | **D3** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
        pluie ☔☔☔
      ╲         ╱   entonnoir (surface S = π r²)
       ╲       ╱
        ╲_____╱
          │ │
       ┌──┴─┴──┐        godet à bascule (2 mL)
       │ ╲   ╱ │  ⟵ pivot
       │  ╲_╱  │  🧲 aimant → passe devant le REED à chaque bascule
       └───────┘

     Arduino Uno
   ┌─────────────┐
   │ D2  ◄───────┼── REED ── GND
   │ D3  ◄───────┼── BOUTON ── GND
   │ A4/A5 ──────┼──► LCD I2C
   └─────────────┘
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Mesure le **diamètre** de ton entonnoir et le **volume d'une bascule** (étalonnage ci-dessus), puis corrige `DIAMETRE_ENTONNOIR_CM` et `VOLUME_BASCULE_ML`.
3. Place le pluviomètre **dehors, à l'horizontale**, loin des murs et des arbres. Garde l'électronique à l'abri.
4. Relève le total chaque jour à la même heure et compare avec la météo officielle !

### 🧪 Pour l'animateur

```bash
make test-26
```

Les tests simulent des bascules (rebonds, aimant immobile, 400 bascules), la fenêtre glissante de 10 min et 1 h, et vérifient `0,2546 mm` par bascule pour 2 mL / 10 cm. Pas de test avec de la vraie pluie !

## 7. Pour aller plus loin (défis bonus)

1. **Le plus gros orage** : note l'intensité maximale pendant une journée. Quel est le record de votre ville ? Compare avec les valeurs de Météo-France.
2. **Deux entonnoirs** : refais le calcul avec un entonnoir de 20 cm de diamètre. Que devient la valeur d'une bascule ? Que deviendraient les mesures si tu oubliais de changer `DIAMETRE_ENTONNOIR_CM` ?
