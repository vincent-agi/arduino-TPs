# 🧊 TP 37 — Le Détecteur de Gel et de Verglas

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(m%C3%A9t%C3%A9o)%20%7C%20Physique%20(condensation)%20%7C%20S%C3%A9curit%C3%A9%20routi%C3%A8re-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **« Attention verglas ! » : l'Arduino prévient avant que la route ne se transforme en patinoire.**

---

## 1. Le Concept (l'effet « Waouh »)

Quand l'air est **froid et humide**, une fine couche de glace transparente se forme sur la route : le **verglas**. Presque invisible, c'est un danger pour les vélos et les voitures. Ton détecteur mesure la température et l'humidité, calcule le **point de rosée** et allume la **LED bleue** (pas de gel), **orange** (risque), ou **rouge** (gel ou verglas) avec des bips d'alerte. Dans la nuit, quand l'air passe sous 1 °C et que l'humidité dépasse 85 %, c'est l'alerte maximale !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Condensation et point de rosée** : l'air contient de la vapeur d'eau, de moins en moins quand il refroidit. À la **température de rosée**, la vapeur se **condense** (rosée, buée) ; si elle est négative, elle se dépose en **givre** (gelée blanche).
- **Physique — Changements d'état** : liquide → solide à 0 °C. L'eau de pluie ou de brouillard qui touche une surface froide gèle sur place : le **verglas**.
- **SVT — Météo** : refroidissement nocturne par rayonnement, **ciel dégagé = nuit plus froide**, brouillard givrant.
- **Maths — Formule de Magnus** (point de rosée) avec logarithme, seuils (≤ 1 °C, ≥ 85 %), comparaison de nombres.
- **EMC / Sécurité routière** : adapter sa conduite (vélo, voiture), saler les routes, distances de freinage.
- **Techno — Capteur DHT22, alertes qui ne se répètent pas, gestion d'erreur**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : « Mesure en cours », toutes les LED éteintes.
2. **Action** : toutes les 2 s, lecture de la température et de l'humidité du DHT22.
3. **Traitement** : si la mesure est valable, calcul du **point de rosée** puis du **niveau** :

| Condition | Niveau | LED | Bips |
|---|---|---|---|
| T > 4 °C | Pas de gel | 🔵 bleue | — |
| T ≤ 4 °C | Risque de gel | 🟠 orange | — |
| T ≤ 1 °C, air sec (< 85 %) | Gel probable | 🔴 rouge | 1 |
| T ≤ 1 °C **et** humidité ≥ 85 % | **VERGLAS !** | 🔴 rouge | 3 |

4. **Résultat** : `-2C 95% Td-3` à l'écran, la ligne 2 alterne entre le niveau et le conseil (« Roule doucement »). Les bips ne sonnent qu'**une fois** à l'arrivée du danger.

> 🚗 **Pourquoi 4 °C ?** La route se refroidit plus que l'air (elle rayonne sa chaleur vers le ciel la nuit) : elle peut être à 0 °C quand l'air est encore à 3-4 °C.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Capteur **DHT22** | température + humidité |
| 1 | LED bleue, 1 LED orange, 1 LED rouge | |
| 3 | Résistances | **220 Ω** |
| 1 | Buzzer | actif ou passif |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~14 fils dupont | |
| 1 | Boîte étanche ventilée + pile 9 V (ou alimentation 5 V) | pour l'extérieur la nuit |

**Bibliothèques à installer** : `DHT sensor library` (+ `Adafruit Unified Sensor`) et `LiquidCrystal I2C`.

> 🌙 **Sécurité** : les relevés de nuit se font **avec un adulte**. Ne mets jamais d'électronique branchée sur le secteur dehors. Les bips sont un jouet pédagogique : l'état réel de la route peut différer.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **DHT22** : **VCC → +**, **GND → −**, **DATA → D2** (module 3 broches ; sinon ajoute 10 kΩ entre DATA et VCC).
3. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche ; **cathode (patte courte, −)** → GND. Bleue : **D4**, orange : **D5**, rouge : **D6**.
4. **Buzzer** : **+ → D8**, **− → GND**. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
5. Place le capteur **à l'air libre, à l'abri de la pluie**, à 1,5 m du sol.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| DHT22 | VCC / GND | **5V** / **GND** | |
| DHT22 | DATA | **D2** | |
| LED bleue + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED orange + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |
| Buzzer | Patte + | **D8** | patte − → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
      ❄ nuit claire              Arduino Uno
      ┌─────────┐              ┌─────────────┐
      │  DHT22  ├──── D2 ──────┤ D2          │
      └─────────┘              │ D4 ─[220Ω]─►|─ 🔵
                               │ D5 ─[220Ω]─►|─ 🟠
                               │ D6 ─[220Ω]─►|─ 🔴
                               │ D8 ── (+) BUZZER (−)
                               │ A4/A5 ──► LCD I2C
                               └─────────────┘

     T ≤ 1 °C  ET  humidité ≥ 85 %   →   🔴 VERGLAS ! (3 bips)
```

## 6. Installation & Lancement

1. Installe les bibliothèques, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Test dans le congélateur** (porte entrouverte) : place le capteur dans un sac de congélation avec un chiffon humide : T ≤ 1 °C et humidité élevée → alerte verglas !
3. En hiver, place le montage dehors la nuit et compare avec l'état de la route le matin.

### 🧪 Pour l'animateur

```bash
make test-37
```

Les tests simulent toutes les conditions (de 12 °C à −12 °C, de 30 % à 96 % d'humidité), les bips uniques, les températures négatives affichées sans déborder de l'écran et le capteur en panne.

## 7. Pour aller plus loin (défis bonus)

1. **Qui gèle en premier ?** Place un 2ᵉ capteur au **ras du sol** et un à **1,5 m**. Lequel descend en dessous de 0 °C le plus tôt ? Pourquoi l'air froid reste-t-il près du sol ?
2. **Prévision du gel** : calcule combien d'heures il faut à la température pour passer de 4 °C à 0 °C (pente en °C par heure), et affiche « Gel dans ~2 h ». Compare avec la pression du **baromètre** (TP 38).
