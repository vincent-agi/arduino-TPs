# 🌡️ TP 38 — Le Baromètre Prévisionniste

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(pression)%20%7C%20SVT%20(m%C3%A9t%C3%A9o)%20%7C%20Maths%20(proportionnalit%C3%A9)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Prévoir le temps comme un marin : si la pression chute, prépare le ciré !**

---

## 1. Le Concept (l'effet « Waouh »)

L'air **pèse** : au niveau de la mer, une colonne d'air d'1 cm² pèse 1 kg ! Cette **pression** change avec la météo : quand elle **baisse**, la pluie et le vent arrivent souvent ; quand elle **monte**, le ciel se dégage. Ton baromètre enregistre la pression pendant **3 heures** et annonce *« En baisse : Pluie probable »*. Et comme la pression diminue quand on monte, c'est aussi un **altimètre** : monte un escalier de 6 m, la pression baisse de 0,7 hPa !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Pression** : *pression = force ÷ surface*, en **pascals** (Pa) ou **hectopascals** (1 hPa = 100 Pa). La pression atmosphérique moyenne au niveau de la mer vaut **1 013 hPa**. Elle **diminue** avec l'altitude (≈ 1 hPa tous les 8 m).
- **SVT / Géographie — Météo** : **anticyclone** (haute pression, beau temps) et **dépression** (basse pression, nuages et pluie). Cartes météo et isobares. **Tendance barométrique**.
- **Maths — Proportionnalité et variations** : « −3 hPa en 1 h » donne −9 hPa en 3 h ; **moyenne** sur 10 minutes ; fonctions puissances (*altitude = 44 330 × (1 − (P/P₀)^(1/5,255))*).
- **Maths — Conversions d'unités** : Pa ↔ hPa.
- **Techno — Bus I2C, capteur BMP280, historique glissant de 3 h, calibration**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino cherche le BMP280 (message d'erreur sinon). L'historique est vide.
2. **Action** : toutes les 10 s, il lit la pression et la température. Toutes les **10 minutes**, il range la **moyenne** dans un historique de **3 heures** (19 points).
3. **Traitement** : altitude à partir de la pression ; **tendance** = (pression actuelle − pression la plus ancienne) ramenée à 3 h. Il faut **30 minutes** d'historique minimum.
4. **Résultat** : 3 pages en alternance : `1013 hPa 18C` / `Altitude 0m` ; `-3.0 hPa/3h` / `En baisse` ; `Prevision` / `Pluie probable`.

| Tendance (3 h) | Nom | Prévision (selon la pression) |
|---|---|---|
| ≤ −6 hPa | Chute rapide | Coup de vent ? |
| −6 à −1,6 hPa | En baisse | Pluie probable (< 1 010) ou Temps qui change |
| −1,6 à +1,6 hPa | Stable | Beau temps (≥ 1 020), Temps stable, Temps instable (< 1 005) |
| ≥ +1,6 hPa | En hausse | Embellie (< 1 010) ou Beau temps |

**Calibration** : règle ton altitude avec le potentiomètre (0 à 2 000 m) et appuie sur le bouton : l'Arduino recalcule la pression « ramenée au niveau de la mer » (comme les stations météo) et l'altitude devient juste.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Capteur **BMP280** (module I2C 4 broches) | pression + température |
| 1 | **Potentiomètre** | 10 kΩ : altitude connue pour calibrer |
| 1 | Bouton poussoir | calibration (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~12 fils dupont | |

**Bibliothèques à installer** : `Adafruit BMP280 Library` (+ `Adafruit BusIO`) et `LiquidCrystal I2C`.

> ⚠️ Beaucoup de modules BMP280 se branchent en **3,3 V** (certains acceptent 5 V grâce à un régulateur : regarde ta fiche). Mauvaise adresse ? Essaie `0x77` à la place de `0x76`. Ne confonds pas avec le **BME280** (qui mesure aussi l'humidité, même bibliothèque `Adafruit BME280`).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** (ou **3,3 V** selon ton module) → rail rouge (+), **GND** → rail bleu (−).
2. **BMP280** : **VCC → +**, **GND → −**, **SDA → A4**, **SCL → A5**. (Broche **SDO** reliée au GND pour l'adresse **0x76**.)
3. **Potentiomètre** : patte gauche → **GND**, patte droite → **5V**, **curseur → A0**.
4. **Bouton** : une patte sur **D2**, l'autre au **GND**.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5** (même bus que le BMP280).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| BMP280 | VCC / GND | **5V ou 3,3 V** / **GND** | selon le module |
| BMP280 | SDA / SCL | **A4** / **A5** | bus partagé avec le LCD |
| Potentiomètre | Curseur | **A0** | altitude connue (0-2000 m) |
| Bouton | Patte 1 | **D2** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
   pression (hPa)
   1020 ┤                    ☀ anticyclone : beau temps
   1013 ┤──────────────────── moyenne
   1005 ┤      ╲
   1000 ┤        ╲___       ☂ dépression : pluie
        └──────────────────────► temps (3 h)
              BAISSE de 3 hPa → « Pluie probable »

        Arduino Uno           BMP280
      ┌─────────────┐       ┌────────┐
      │ A4 (SDA) ───┼───────┤ SDA    │
      │ A5 (SCL) ───┼───────┤ SCL    │      (LCD I2C sur le même bus)
      │ 5V / GND ───┼───────┤ VCC/GND│
      │ A0 ◄─ potentiomètre │        │
      │ D2 ◄─ bouton        └────────┘
      └─────────────┘
```

## 6. Installation & Lancement

1. Installe les bibliothèques, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. Ouvre le **Moniteur Série** (9600 bauds). Après quelques secondes tu lis la pression, la température, l'altitude.
3. **Calibre** : connais ton altitude (carte, GPS du téléphone) → règle-la au potentiomètre → bouton.
4. **Laisse le baromètre tourner** à la même place pendant 3 heures (idéalement toute la journée) et compare avec la météo officielle de la ville.
5. **Escalier** : lis la pression en bas et en haut de l'escalier du collège !

### 🧪 Pour l'animateur

```bash
make test-38
```

Les tests simulent des journées de pression (baisse de 3 hPa, hausse de 4, chute de 15, stable), la fenêtre glissante de 3 h, la calibration d'altitude, le capteur absent et un escalier de 6 m. Le sketch a été **compilé avec la vraie bibliothèque Adafruit BMP280**.

## 7. Pour aller plus loin (défis bonus)

1. **Altitude du collège** : relève la pression à 3 endroits (cave, rez-de-chaussée, toit). Combien de mètres séparent les étages ? Vérifie avec un mètre.
2. **Ton bulletin météo** : note ta prévision du baromètre à 8 h, puis compare avec le temps réel de l'après-midi. Quel pourcentage de bonnes prévisions sur une semaine ?
