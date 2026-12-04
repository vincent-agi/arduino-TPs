# arduino-TPs

TP scientifiques sur base d'Arduino : des montages ludiques pour réviser les **Maths**, la **Physique-Chimie**, les **SVT** et la **Technologie** (CM1-CM2 et collège).

Chaque TP contient une fiche pédagogique (`README.md`) et un programme commenté (`src/main.ino`).

| N° | TP | Carte | Matières |
|:--:|---|---|---|
| 01 | [Dé électronique](01-de-electronique/) | Uno | Maths (probabilités) |
| 02 | [Radar de recul](02-radar-de-recul/) | Uno | Physique (ondes) |
| 03 | [Station météo connectée](03-station-meteo-connectee/) | MKR WiFi 1010 | SVT (climat) |
| 04 | [Gardien de plante intelligent](04-gardien-plante-intelligent/) | MKR WiFi 1010 | SVT (végétaux) |
| 05 | [Compteur de visites](05-compteur-visites/) | Uno / MKR | Maths (statistiques) |
| 06 | [Jeu de réflexe rapide](06-jeu-reflexe-rapide/) | Uno | SVT (système nerveux) |
| 07 | [Détecteur de mensonges](07-detecteur-mensonges/) | Uno | SVT (stress) / Physique (conductivité) |
| 08 | [Sonar de Thalès](08-thales-sonar/) | Uno | Maths (Thalès, Pythagore) |
| 09 | [Potion de l'alchimiste](09-potion-alchimiste/) | Uno | Chimie (pH) / Physique (optique) |
| 10 | [Sismographe de table](10-sismographe-table/) | Uno / MKR | SVT (séismes) / Maths (3D) |
| 11 | [Chasseur de foudre](11-chasseur-foudre/) | Uno | Physique (son / lumière) |
| 12 | [Coffre-fort à équations](12-coffre-fort-equations/) | Uno | Maths (équations) / Techno |
| 13 | [Alcootest à levures](13-alcootest-levures/) | Uno | SVT (fermentation) / Chimie (gaz) |
| 14 | [Piano banane](14-piano-banane/) | Uno | Physique (conductivité, son) |
| 15 | [Chronomètre de Galilée](15-chronometre-gravite-galilee/) | Uno | Physique (chute libre) / Maths |
| 16 | [Testeur de crème solaire UV](16-testeur-creme-solaire-uv/) | Uno / MKR | SVT (peau, œil) / Physique (UV) |
| 17 | [Salinomètre de la mer Morte](17-salinometre-mer-morte/) | Uno | Chimie (ions, concentration) / Géo |
| 18 | [Radar chauve-souris](18-radar-chauve-souris/) | Uno | SVT (écholocation) / Physique (ultrasons) |
| 19 | [Tournesol robotique](19-tournesol-robotique/) | Uno | SVT (phototropisme) / Techno |
| 20 | [Quiz du fil conducteur](20-quiz-fil-conducteur/) | Uno | Électricité / Culture générale |
| 21 | [Inspecteur de la chaîne du froid](21-inspecteur-chaine-froid/) | Uno / MKR | SVT (bactéries) / Physique (inertie thermique) |
| 22 | [Testeur d'oreille acoustique](22-testeur-oreille-acoustique/) | Uno | Physique (fréquence, période) / SVT |
| 23 | [Cardio-fréquencemètre](23-cardio-frequencemetre/) | Uno / MKR | SVT (cœur, effort) / Maths |
| 24 | [Simulateur de phases de la Lune](24-simulateur-phases-lune/) | Uno | Astronomie / Maths (angles) / marées |
| 25 | [Machine à chiffrer de Jules César](25-machine-chiffrement-cesar/) | Uno | Maths (calcul littéral) / Techno (ASCII) / Histoire |

## Tests automatiques

Les croquis sont testés **sur ordinateur** avec un faux `Arduino.h` (dossier `tests/mock/`), sans carte :

```bash
make test        # tous les TP
make test-05     # un seul TP (par son numéro)
```

Ces tests vérifient la logique (calculs, états, seuils, écran, capteurs simulés). Ils ne remplacent pas un essai sur le vrai matériel (câblage, calibration, bibliothèques).

## Compilation

Chaque `src/main.ino` se compile avec `arduino-cli` (carte `arduino:avr:uno`). Bibliothèques utilisées selon les TP : `LiquidCrystal I2C`, `Servo`, `DHT sensor library` (+ `Adafruit Unified Sensor`), `OneWire`, `DallasTemperature`. Le TP 03 vise la **MKR WiFi 1010** (`arduino:samd` + `ArduinoIoTCloud`).

```bash
arduino-cli lib install "LiquidCrystal I2C" Servo OneWire DallasTemperature "DHT sensor library"
```
