# 📐 TP 08 — Le Sonar de Thalès et Pythagore

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Maths%20(Pythagore%2C%20Thal%C3%A8s%2C%20trigo)%20%7C%20Physique-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Mesure la hauteur d'un mur sans monter dessus : les maths font le travail !**

---

## 1. Le Concept (l'effet « Waouh »)

Ton capteur à ultrasons est posé sur une **cale inclinée à 45°** et vise un mur en biais. Il mesure la distance « en diagonale ». L'Arduino en déduit instantanément **à quelle distance est le mur** et **à quelle hauteur le faisceau le touche**. Puis, avec **Thalès**, il mesure une hauteur inconnue grâce à un repère connu (un trait à 50 cm sur le mur). Les théorèmes de maths prennent vie !

## 2. Ce que l'on révise (le lien avec les cours)

- **Maths — Théorème de Pythagore** : dans un triangle rectangle, *hypoténuse² = côté₁² + côté₂²*. L'Arduino calcule les côtés puis **vérifie** que √(H² + V²) redonne la distance mesurée.
- **Maths — Trigonométrie (4ᵉ/3ᵉ)** : *cos(angle) = côté adjacent ÷ hypoténuse* et *sin(angle) = côté opposé ÷ hypoténuse*.
- **Maths — Théorème de Thalès** : deux triangles qui ont le même sommet et des côtés parallèles ont des rapports égaux → **produit en croix**.
- **Maths — Statistiques** : la **médiane** (valeur du milieu) pour éliminer les mesures aberrantes.
- **Maths — Unités d'angle** : degrés ↔ radians (*radians = degrés × π ÷ 180*).
- **Physique — Ondes** : distance = vitesse du son × temps ÷ 2 (aller-retour).
- **Techno — Capteur, angle fixe, modes d'affichage, boutons**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'écran affiche le mode actuel. 10 fois par seconde l'Arduino se prépare à mesurer.
2. **Action** : le HC-SR04 envoie un ultrason, l'Arduino chronomètre l'écho (`pulseIn`) et calcule `d = 0,0343 × durée ÷ 2` (en cm).
3. **Traitement** : on garde les 5 dernières mesures valables (2 à 400 cm) et on prend la **médiane**. Selon le mode :
   - **Mode 0 – Distance** : `d` brute.
   - **Mode 1 – Pythagore** : `H = d × cos(α)` (distance au mur), `V = d × sin(α)` (hauteur sur le mur), puis `Hyp = √(H² + V²)` qui doit valoir `d`.
   - **Mode 2 – Thalès** : un appui sur le bouton **Repère** mémorise la distance `dref` d'un point dont on connaît la hauteur (50 cm). Pour tout autre point visé dans la **même direction** : `hauteur = 50 × d ÷ dref`.
4. **Résultat** : affichage sur l'écran LCD, mis à jour 4 fois par seconde. Le bouton **Mode** (D2) change de mode, le bouton **Repère** (D3) enregistre le repère.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Capteur à ultrasons **HC-SR04** | 5 V |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 2 | Boutons poussoirs | mode et repère (pas de résistance : `INPUT_PULLUP`) |
| 1 | Cale à **45°** (carton plié, rapporteur) | le capteur doit être **immobile** |
| 1 | Mètre ruban + feutre | pour marquer le repère sur le mur |
| 1 | Breadboard + ~14 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander). `Wire` et `math.h` sont fournies d'office.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **HC-SR04** : VCC → +, GND → −, **TRIG → D9**, **ECHO → D10**. Fixe-le sur la cale à **45° exactement** (vérifie avec un rapporteur : si tu changes l'angle, modifie `ANGLE_DEGRES` dans le code !).
3. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
4. **Boutons** : une patte sur la broche (**D2** / **D3**), l'autre patte au **GND** (la résistance de rappel est intégrée à l'Arduino avec `INPUT_PULLUP` : appuyé = LOW).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| HC-SR04 | VCC | **5V** | |
| HC-SR04 | TRIG | **D9** | |
| HC-SR04 | ECHO | **D10** | |
| HC-SR04 | GND | **GND** | |
| LCD I2C | VCC | **5V** | |
| LCD I2C | GND | **GND** | |
| LCD I2C | SDA | **A4** | |
| LCD I2C | SCL | **A5** | |
| Bouton Mode | Patte 1 | **D2** | patte 2 → GND |
| Bouton Repère | Patte 1 | **D3** | patte 2 → GND |

### Schéma ASCII

```text
                              mur
                               │
                               │  ▲ V = d × sin(α)   (hauteur sur le mur)
                               │  │
       cale à 45°            d ╱│  │
      ┌─────────┐    hypoténuse│  │
      │ HC-SR04 │ ═══════════► ┤  │
      └─────────┘   α          │  │
   ─────────────────────────────┴──┘
   sol  ◄──── H = d × cos(α) ────►

     Arduino Uno
   ┌─────────────┐
   │    5V / GND ├──► HC-SR04 (VCC, GND), LCD (VCC, GND)
   │      D9     ├──► TRIG
   │      D10    ├◄── ECHO
   │      A4/A5  ├──► LCD SDA / SCL
   │      D2     ├──[ BOUTON MODE ]───── GND
   │      D3     ├──[ BOUTON REPÈRE ]─── GND
   └─────────────┘
```

## 6. Installation & Lancement

1. Installe la bibliothèque **LiquidCrystal I2C**.
2. Ouvre `src/main.ino` dans l'**IDE Arduino**, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
3. **Mode Pythagore** : appuie une fois sur **Mode**. Vise un mur plat. Mesure avec un mètre la vraie distance horizontale : correspond-elle à `H` ?
4. **Mode Thalès** : appuie encore sur **Mode**. Trace un trait à **50 cm** de hauteur sur le mur, vise-le (même angle), appuie sur **Repère**. Vise ensuite un point plus haut : la hauteur s'affiche !
5. Si l'écran reste vide : vis de contraste au dos, ou adresse `0x3F`.

### 🧪 Pour l'animateur

```bash
make test-08
```

## 7. Pour aller plus loin (défis bonus)

1. **Change d'angle** : passe à 30° puis 60° (modifie `ANGLE_DEGRES`). Vérifie que *sin 30° = 0,5* : la hauteur doit être la moitié de la distance mesurée !
2. **Taille de la classe** : place le capteur à `HAUTEUR_CAPTEUR_CM` du sol (par exemple sur une table de 75 cm, rentre cette valeur dans le code), fais mesurer la hauteur du plafond et compare avec le mètre.
