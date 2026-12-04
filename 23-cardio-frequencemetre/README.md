# ❤️ TP 23 — Le Cardio-Fréquencemètre

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%204e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(c%C5%93ur%2C%20effort)%20%7C%20Maths%20(moyenne%2C%20pourcentage)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno%20%2F%20MKR-00979D)

> **Pose un doigt sur le capteur : ton cœur s'allume en LED ! Fais 20 sauts et regarde le BPM exploser.**

---

## 1. Le Concept (l'effet « Waouh »)

Un petit capteur, plaqué sur ton doigt, **voit** le sang qui pulse. À chaque battement de ton cœur, la **LED rouge clignote** ! L'écran affiche tes **BPM** (battements par minute) et ta zone d'effort. Mesure-toi **au repos**, puis après **20 sauts à la corde** : l'Arduino compare tes deux moyennes. Impressionnant de voir son propre cœur s'emballer !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Le système cardiovasculaire** : le **cœur** est une pompe musculaire qui envoie le sang dans tout le corps. **Un battement = une contraction.** Le pouls est l'onde de pression qui se propage dans les artères.
- **SVT — Effort et besoins des muscles** : à l'effort, les muscles consomment plus de **dioxygène** et de **glucose** → le cœur et la respiration **accélèrent**. Au repos, un adolescent a environ **60 à 90 BPM** ; à l'effort, jusqu'à ~200.
- **SVT — Santé** : activité physique, fréquence cardiaque maximale, récupération.
- **Maths — Moyenne et fréquence** : *BPM = 60 000 ÷ IBI (ms)* ; moyenne des 5 derniers intervalles ; **fréquence** (battements par minute) et **période** (durée d'un battement).
- **Maths — Pourcentages** : % de ta fréquence maximale (*FCmax = 220 − âge*), comparaison avant / après.
- **Physique — Lumière** : le capteur envoie de la lumière **verte** dans ton doigt ; le sang (rouge) **absorbe le vert** : moins de lumière revient quand il y a plus de sang (**photopléthysmographie**).
- **Techno — Capteur optique, traitement du signal, seuil adaptatif, bruit**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'écran affiche `BPM: -- Repos` et « Pose le doigt ».
2. **Action** : 500 fois par seconde, l'Arduino lit le signal du Pulse Sensor : une vague qui monte et descend au rythme du cœur.
3. **Traitement** : il suit le **pic** et le **creux** de la vague et place un **seuil au milieu**. Quand le signal dépasse le seuil : **battement détecté** (au moins 250 ms après le précédent, avec une marge pour ignorer le bruit). Il mesure l'**IBI** (temps entre 2 battements), garde la **moyenne des 5 derniers** et calcule `BPM = 60 000 ÷ IBI`.
4. **Résultat** : la LED clignote 80 ms à chaque battement ; l'écran affiche `BPM: 72  Repos` et `34% Repos` (pourcentage de ta FCmax et zone). Le bouton bascule **Repos / Effort** et affiche la **différence** des moyennes dans le Moniteur Série.

| % de FCmax | Zone |
|---|---|
| moins de 50 % | Repos |
| 50 – 70 % | Modérée |
| 70 – 85 % | Intense |
| 85 % et plus | Maximale |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** (ou MKR WiFi 1010) + câble USB | |
| 1 | **Pulse Sensor** (capteur de pouls optique, 3 fils) | rouge : +, noir : −, violet : signal |
| 1 | LED rouge | 5 mm |
| 1 | Résistance | **220 Ω** |
| 1 | Bouton poussoir | mode Repos / Effort (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Bande élastique ou pince | pour tenir le capteur sur le doigt |
| 1 | Breadboard + ~12 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander). Le Pulse Sensor n'a besoin d'aucune bibliothèque ici.

> ⚠️ **Santé** : ce montage est un **jouet pédagogique**, pas un appareil médical. Ne l'utilise pas pour te soigner ou décider d'un effort. Arrête l'effort si tu te sens mal. Garde le capteur au sec.
> 🔌 **MKR WiFi 1010** : alimente le capteur en **3,3 V** (le signal reste lisible).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** (Uno) ou **3,3 V** (MKR) → rail rouge (+), **GND** → rail bleu (−).
2. **Pulse Sensor** : fil **rouge → +**, fil **noir → GND**, fil **violet (signal) → A0**. Pose le côté lisse du capteur sur la **pulpe du doigt**, **sans serrer** (pas d'ischémie !) et à l'abri de la lumière directe (cache-le avec ton autre main ou un morceau de tissu noir).
3. **LED** : **anode (patte longue, +)** → résistance 220 Ω → **D5** ; **cathode (patte courte, −)** → **GND**.
4. **Bouton** : une patte sur **D2**, l'autre au **GND**.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Pulse Sensor | Rouge (+) | **5V** | (3,3 V sur MKR) |
| Pulse Sensor | Noir (−) | **GND** | |
| Pulse Sensor | Violet (signal) | **A0** | |
| LED rouge + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| Bouton Repos / Effort | Patte 1 | **D2** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
        ┌─────────────────┐
        │   PULSE SENSOR  │   ← pulpe du doigt
        │  (LED verte +   │
        │   photodiode)   │
        └──┬───┬───┬──────┘
          rouge noir violet
           │    │    │
          5V   GND   A0

   Signal du capteur (valeur de 0 à 1023) :
        pic ─┐       ┌──┐       ┌──┐
   seuil ────┼───────┼──┼───────┼──┼────  ← battement quand le signal dépasse le seuil
        creux┘       └  └       └  └
             ←─ IBI ─→            BPM = 60 000 / IBI

   D5 ──[220Ω]──►|── GND    LED : un flash par battement
   D2 ──[BOUTON]── GND      mode Repos / Effort
   A4 / A5 ───────► LCD I2C
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, mets ton âge dans `AGE_ANS`, choisis la carte et le **Port**, puis **Téléverser**.
2. Fixe le capteur sur un doigt (index ou majeur), reste **immobile et détendu**. Il faut ~5 battements (5 à 10 s) pour afficher le BPM.
3. **Repos** : mesure-toi 30 s en restant assis (mode *Repos* par défaut). Appuie sur le bouton → mode **Effort**.
4. Fais 20 sauts ou 1 minute de corde à sauter, repose le doigt sur le capteur : le BPM s'affiche. Appuie à nouveau sur le bouton : le Moniteur Série (9600 bauds) donne la **moyenne de chaque mode** et la **différence**.

### 🧪 Pour l'animateur

```bash
make test-23
```

Les tests créent un **faux signal de pouls** (de 50 à 160 BPM, avec du bruit) et vérifient la détection à ±3 BPM, le doigt retiré, le changement de rythme et les moyennes Repos/Effort. Le vrai capteur est plus capricieux (mouvement, lumière) : demander aux élèves de **rester immobiles**.

## 7. Pour aller plus loin (défis bonus)

1. **Temps de récupération** : après un effort, mesure ton BPM toutes les 30 s jusqu'à retrouver ton BPM de repos. Trace la courbe *BPM = f(temps)*. Qui récupère le plus vite : un sportif ou un sédentaire ?
2. **Deux zones à surveiller** : ajoute une 2ᵉ LED qui s'allume en jaune quand tu dépasses 70 % de ta FCmax et un buzzer quand tu dépasses 85 %.
