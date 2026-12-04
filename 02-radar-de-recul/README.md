# 🚗 TP 02 — Le Radar de Recul

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(ondes)%20%7C%20Maths%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Fais comme les chauve-souris et les dauphins : mesure une distance avec du son !**

---

## 1. Le Concept (l'effet « Waouh »)

Ton Arduino « crie » un son que personne n'entend (un **ultrason**), puis écoute l'écho. Plus l'écho revient vite, plus l'obstacle est proche. Approche ta main : la LED passe du vert à l'orange puis au rouge, et le buzzer bipe de plus en plus vite, exactement comme le radar de recul d'une voiture. Au contact : bip continu, stop !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Ondes sonores** : le son se propage dans l'air à environ **343 m/s** (à 20 °C), se **réfléchit** sur un obstacle (écho). Les ultrasons (≈ 40 kHz) sont trop aigus pour l'oreille humaine.
- **Physique — Vitesse** : *v = d ÷ t*, donc **d = v × t**.
- **Maths — Conversions d'unités** : 343 m/s = 34 300 cm/s = **0,0343 cm/µs**.
- **Maths — Proportionnalité et seuils** : *distance = durée × 0,0343 ÷ 2*. Pourquoi ÷ 2 ? Le son fait l'**aller-retour** !
- **SVT — Biodiversité / sens** : l'écholocalisation des chauves-souris et des dauphins.
- **Technologie — Algorithmique** : comparaisons en cascade (`if`), capteur → traitement → actionneur, programmation **sans `delay()`**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : toutes les LED sont éteintes, l'Arduino attend la prochaine mesure (toutes les 60 ms).
2. **Action** : il met la broche TRIG à HIGH pendant 10 µs : le capteur émet un « bip » ultrasonore.
3. **Traitement** : il mesure la durée de l'écho avec `pulseIn()` puis calcule `distance = durée × 0,0343 ÷ 2`.
4. **Résultat** : selon la distance :

| Distance | Alerte | LED | Buzzer |
|---|---|---|---|
| ≥ 50 cm | Tranquille | 🟢 verte | silence |
| 20 à 50 cm | Attention | 🟠 orange | bip lent (600 ms) |
| 8 à 20 cm | Danger | 🔴 rouge | bip rapide (200 ms) |
| < 8 cm | Stop ! | 🔴 rouge | bip continu |
| pas d'écho | — | tout éteint | silence |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Capteur à ultrasons **HC-SR04** | 4 broches : VCC, TRIG, ECHO, GND |
| 1 | LED verte, 1 LED orange (ou jaune), 1 LED rouge | 5 mm |
| 3 | Résistances | **220 Ω** |
| 1 | Buzzer **piézo passif** (ou actif) | sans résistance nécessaire |
| 1 | Breadboard + ~12 fils dupont | |

**Bibliothèques : aucune.**

> ⚠️ Le HC-SR04 fonctionne en **5 V**. Ne le branche pas sur 3,3 V.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **Alimentation** : 5V Arduino → rail rouge (+), GND Arduino → rail bleu (−).
2. **HC-SR04** : VCC au rail +, GND au rail −, **TRIG → D9**, **ECHO → D10**. Oriente les deux « yeux » du capteur vers l'avant, sans rien devant.
3. **LED** : **anode (patte longue, +)** vers la résistance 220 Ω puis la broche Arduino ; **cathode (patte courte, −)** vers le rail GND.
4. **Buzzer** : patte **+** (marquée) sur **D7**, autre patte au **GND**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| HC-SR04 | VCC | **5V** | alimentation |
| HC-SR04 | TRIG | **D9** | envoie l'impulsion |
| HC-SR04 | ECHO | **D10** | reçoit la durée de l'écho |
| HC-SR04 | GND | **GND** | |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED orange + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |
| Buzzer | Patte + | **D7** | patte − → GND |

### Schéma ASCII

```text
            Arduino Uno                        HC-SR04
         ┌───────────────┐                  ┌────────────┐
         │            5V ├─────────────────►│ VCC        │
         │           GND ├─────────────────►│ GND        │
         │           D9  ├─────────────────►│ TRIG   ((•))  émet
         │           D10 ├◄────────────────┤ ECHO   ((•))  écoute
         │               │                  └────────────┘
         │           D4  ├──[220Ω]──►|──┐   LED verte
         │           D5  ├──[220Ω]──►|──┤   LED orange
         │           D6  ├──[220Ω]──►|──┤   LED rouge
         │           D7  ├──── (+) BUZZER (−) ──┤
         │           GND ├──────────────┴───── rail GND
         └───────────────┘

   ►|  = LED : anode (+, longue) côté résistance, cathode (−, courte) vers GND
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**.
2. **Outils → Type de carte → Arduino Uno**, puis choisis le **Port**.
3. Clique sur **Téléverser**.
4. Ouvre le **Moniteur Série** (9600 bauds) pour lire la distance en cm.
5. Approche ta main ou un livre du capteur !

### 🧪 Pour l'animateur

```bash
make test-02     # tests automatiques depuis la racine du dépôt
```

Astuce : demande aux élèves de vérifier avec une règle graduée que la distance affichée est correcte !

## 7. Pour aller plus loin (défis bonus)

1. **Température et vitesse du son** : la vitesse du son vaut environ *331 + 0,6 × T* m/s (T en °C). Corrige la constante `VITESSE_SON_CM_PAR_US` pour une salle à 30 °C. Que change-t-il pour une mesure à 1 m ?
2. **Radar de stationnement personnalisé** : change les seuils `DISTANCE_*_CM`, ou fais varier la **fréquence** du buzzer (`tone`) en fonction de la distance (plus c'est près, plus c'est aigu).
