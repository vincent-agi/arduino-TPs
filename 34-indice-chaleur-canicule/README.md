# 🥵 TP 34 — L'Indice de Chaleur et l'Alerte Canicule

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(corps%2C%20thermor%C3%A9gulation)%20%7C%20Maths%20(formules)%20%7C%20Sant%C3%A9-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Il fait 32 °C… mais on a l'impression de 38 °C ! Pourquoi ? À cause de l'humidité.**

---

## 1. Le Concept (l'effet « Waouh »)

Quand tu as chaud, tu transpires : la sueur s'**évapore** et ça te **rafraîchit**. Mais quand l'air est très **humide**, la sueur s'évapore mal et tu ne te refroidis plus. Ton Arduino mesure la température **et** l'humidité et calcule l'**indice de chaleur** : la température **ressentie** par ton corps. Vert, orange, rouge, et des **conseils** (« Bois de l'eau », « Reste à l'ombre ! ») en cas de canicule. Souffle de l'air humide sur le capteur : le ressenti monte !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Thermorégulation** : le corps garde **37 °C**. Il se refroidit par la **transpiration** (évaporation) et la vasodilatation. Coup de chaleur, **déshydratation**, populations à risque (jeunes enfants, personnes âgées).
- **SVT — Climat** : canicules, vagues de chaleur, plan canicule, **humidité de l'air**.
- **Physique — Évaporation** : un liquide qui s'évapore prend de la chaleur : l'eau qui sèche sur ta peau te refroidit. Elle s'évapore **moins vite** dans l'air humide.
- **Maths — Formules à 2 variables** : l'indice de chaleur est un **polynôme de degré 2** en température et humidité. Conversions **°C ↔ °F** : *F = C × 9/5 + 32*.
- **Maths — Seuils et classes** : 4 niveaux selon le ressenti.
- **Techno — Capteur numérique DHT22, alerte sans blocage, gestion d'erreur du capteur**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : `Mesure en cours`, LED éteintes.
2. **Action** : toutes les 2 s, l'Arduino lit la température et l'humidité du DHT22.
3. **Traitement** : si la mesure est valable, il calcule la **température ressentie** (formule de Rothfusz) puis le **niveau**.
4. **Résultat** : `32C 60% res:38C` à l'écran, la ligne 2 alterne entre le niveau et le conseil. Un **bip** à l'entrée en vigilance, **3 bips** en danger.

| Ressenti | Niveau | LED | Conseil |
|---|---|---|---|
| moins de 27 °C | Normal | 🟢 verte | Rien à signaler |
| 27 – 32 °C | Prudence | 🟠 orange | Bois de l'eau |
| 32 – 41 °C | Vigilance | 🟠 orange + 1 bip | Évite l'effort |
| 41 °C et plus | **DANGER** | 🔴 rouge + 3 bips | Reste à l'ombre ! |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Capteur **DHT22** (module 3 broches, ou 4 broches + 10 kΩ pull-up) | |
| 3 | LED : verte, orange, rouge | |
| 3 | Résistances | **220 Ω** |
| 1 | Buzzer | actif ou passif |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~14 fils dupont | |

**Bibliothèques à installer** : `DHT sensor library` (+ `Adafruit Unified Sensor`) et `LiquidCrystal I2C`.

> ☀️ **Place le capteur à l'ombre**, loin du sol et des murs chauds, pour mesurer la température de l'**air**. Au soleil, il chauffe plus que l'air.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **DHT22** : **VCC → +**, **GND → −**, **DATA → D2** (module 3 broches). Capteur 4 broches nu : ajoute une résistance **10 kΩ** entre DATA et VCC.
3. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche ; **cathode (patte courte, −)** → GND.
4. **Buzzer** : **+ → D8**, **− → GND**. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| DHT22 | VCC / GND | **5V** / **GND** | |
| DHT22 | DATA | **D2** | |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED orange + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |
| Buzzer | Patte + | **D8** | patte − → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
         DHT22                   Arduino Uno
      ┌─────────┐              ┌─────────────┐
      │ VCC ────┼──────────────┤ 5V          │
      │ DATA ───┼──────────────┤ D2          │
      │ GND ────┼──────────────┤ GND         │
      └─────────┘              │ D4 ─[220Ω]─►|─ 🟢
                               │ D5 ─[220Ω]─►|─ 🟠
                               │ D6 ─[220Ω]─►|─ 🔴
                               │ D8 ── (+) BUZZER (−)
                               │ A4 / A5 ──► LCD I2C
                               └─────────────┘
```

## 6. Installation & Lancement

1. Installe les bibliothèques, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. Ouvre le **Moniteur Série** (9600 bauds) pour suivre les mesures.
3. **Test** : souffle (air chaud et humide !) sur le capteur : l'humidité monte, le ressenti aussi. Mets-le près d'un récipient d'eau tiède fermé.
4. En été, relève-le dehors **à l'ombre** à midi et à 18 h. Compare avec la température annoncée par la météo.

### 🧪 Pour l'animateur

```bash
make test-34
```

Les tests utilisent des points du **tableau officiel du NOAA** (90 °F / 50 % → 95 °F ; 100 °F / 40 % → 109 °F), les 4 niveaux, les bips uniques, le capteur en panne et le démarrage en plein danger. En France, le plan canicule repose sur d'autres critères (températures minimales et maximales sur 3 jours) : cet indice est **pédagogique**.

## 7. Pour aller plus loin (défis bonus)

1. **Trace la courbe de ta journée** : relève T, H et le ressenti toutes les heures et trace-les sur un graphique. À quelle heure l'écart (ressenti − température) est-il le plus grand ?
2. **Le coup de chaud de la voiture** : mesure la température d'une voiture garée au soleil (avec un adulte !). Pourquoi ne faut-il **jamais** laisser un enfant ou un animal dedans ?
