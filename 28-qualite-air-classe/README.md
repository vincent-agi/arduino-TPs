# 🚦 TP 28 — La Qualité de l'Air de la Classe

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(sant%C3%A9%2C%20respiration)%20%7C%20EMC%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **30 élèves dans une salle fermée : l'air devient-il vraiment irrespirable ? Mets un feu tricolore sur la classe !**

---

## 1. Le Concept (l'effet « Waouh »)

À chaque expiration, tu rejettes du **gaz carbonique (CO₂)**. Dans une classe fermée, il s'accumule : on se sent fatigué, la tête lourde, on a du mal à se concentrer. Ton **feu tricolore** surveille l'air : 🟢 **vert** = l'air est bon, 🟠 **orange** = il va falloir aérer, 🔴 **rouge** = **OUVRE LA FENÊTRE !** (avec deux bips). L'écran affiche aussi **depuis combien de minutes** on n'a pas aéré. Ouvre la fenêtre 5 minutes : le feu repasse au vert !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Respiration** : on inspire du dioxygène (O₂), on expire du dioxyde de carbone (CO₂). L'air extérieur contient ≈ 0,04 % de CO₂ (**420 ppm**) ; dans une classe pleine, ça peut dépasser **1 500 ppm**.
- **SVT — Santé et environnement** : renouvellement de l'air, **aération** (5 à 10 min par heure), concentration, qualité de l'air intérieur.
- **EMC / Développement durable** : gestes simples pour la santé de tous (ouvrir les fenêtres), pollution de l'air.
- **Physique — Capteur de gaz (MQ)** : la **résistance** du capteur baisse en présence de gaz. **Pont diviseur** : *Rs = RL × (1023 − valeur) ÷ valeur*. Rapport *Rs ÷ R0* (R0 = air propre).
- **Maths — Pourcentages et seuils** : indice = *(1 − Rs/R0) × 100*, minutes écoulées, hystérésis (marge de 4 points).
- **Techno — Calibration, chauffe du capteur, feu tricolore, alertes sans blocage**.

> ℹ️ Le MQ-135 est un **indicateur relatif** : il ne donne pas de ppm précis (il réagit aussi à d'autres gaz). Pour un vrai CO₂, il faut un capteur NDIR (SCD40, MH-Z19).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : le capteur **chauffe 20 s** (LED verte clignotante). Garde-le à l'air frais : pendant les 5 dernières secondes, l'Arduino apprend **R0**, la valeur de l'air propre.
2. **Action** : toutes les 200 ms, il lit le capteur (moyenne de 10 lectures).
3. **Traitement** : valeur → Rs → rapport Rs/R0 → **indice de confinement** (0 % = air propre) → couleur, avec une marge de 4 points pour éviter que le feu ne clignote.
4. **Résultat** :

| Indice | Feu | Écran | Buzzer |
|---|---|---|---|
| < 25 % | 🟢 vert | `Air  12% OK` / `Aere il y a 8m` | — |
| 25 – 50 % | 🟠 orange | `Air  33% MOYEN` | — |
| ≥ 50 % | 🔴 rouge | `Air  67% MAUVAIS` / `OUVRE LA FENETRE` | 2 bips (une seule fois) |

Plus d'1 h sans aérer et pas de vert : « Aere maintenant! ». Le bouton relance la calibration (à faire fenêtre ouverte).

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Module capteur de gaz **MQ-135** | 4 broches : VCC, GND, DO, AO |
| 3 | LED : verte, orange, rouge | |
| 3 | Résistances | **220 Ω** |
| 1 | Buzzer | actif ou passif |
| 1 | Bouton poussoir | calibration (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~18 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

> 🔥 Le MQ-135 **chauffe** (≈ 50 °C) : ne le touche pas. Un MQ neuf donne de meilleurs résultats après quelques heures de chauffe : branche-le en avance.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **MQ-135** : **VCC → +**, **GND → −**, **AO → A0**. Place-le au **milieu de la classe**, pas dans un coin ni près de la porte.
3. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche ; **cathode (patte courte, −)** → GND.
4. **Buzzer** : **+ → D8**, **− → GND**. **Bouton** : D2 et GND. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| MQ-135 | VCC / GND | **5V** / **GND** | |
| MQ-135 | AO | **A0** | sortie analogique |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED orange + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |
| Buzzer | Patte + | **D8** | patte − → GND |
| Bouton | Patte 1 | **D2** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
          Arduino Uno                    MQ-135
        ┌──────────────┐               ┌────────┐
        │        5V    ├───────────────┤ VCC    │
        │       GND    ├───────┬───────┤ GND    │
        │        A0    ├◄──────┼───────┤ AO     │
        │              │       │       └────────┘
        │        D4    ├─[220Ω]─►|─ 🟢
        │        D5    ├─[220Ω]─►|─ 🟠
        │        D6    ├─[220Ω]─►|─ 🔴
        │        D8    ├── (+) BUZZER (−)
        │        D2    ├─[BOUTON]─ GND
        │      A4/A5   ├──► LCD I2C
        └──────────────┘
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Fenêtre ouverte**, attends 20 s : « Pret ! ».
3. Ferme la fenêtre et la porte. Faites un exercice calme pendant 20 à 30 minutes : le feu devient orange, puis rouge. Note le temps.
4. Ouvre la fenêtre 5 minutes. Combien de temps faut-il pour revenir au vert ?

### 🧪 Pour l'animateur

```bash
make test-28
```

Les tests simulent un MQ-135 (résistance pour des niveaux croissants de gaz), les trois couleurs, le bip unique, les minutes depuis la dernière aération et le capteur absent. Les seuils (25 % et 50 %) sont **indicatifs** : à ajuster avec votre capteur.

## 7. Pour aller plus loin (défis bonus)

1. **Aération minute** : chronomètre combien de minutes d'ouverture sont nécessaires pour repasser au vert. Une aération de **5 min** suffit-elle ? Traversante (2 fenêtres) ou une seule ?
2. **Courbe de la journée** : envoie l'indice toutes les minutes dans le Moniteur Série (ajoute un `Serial.println`). Trace la courbe dans un tableur : quand l'air est-il le plus chargé ? À la fin d'un cours ? Pendant la récré ?
