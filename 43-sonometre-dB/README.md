# 🔊 TP 43 — Le Sonomètre (mesurer le bruit en décibels)

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(son)%20%7C%20SVT%20(audition)%20%7C%20Maths%20(logarithme)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **La cour de récré, la cantine, la forêt… où fait-il le plus de bruit ? Et quand devient-il dangereux ?**

---

## 1. Le Concept (l'effet « Waouh »)

Ton sonomètre mesure le **niveau sonore en décibels (dB)** et le classe : *Calme, Normal, Bruyant, Très fort, DANGER*. Il affiche le **niveau actuel**, le **maximum** et le **niveau moyen sur une minute** (le **Leq**). Les 3 LED (verte, orange, rouge) servent de **feu tricolore du bruit**. Visite la bibliothèque, la cantine, la cour : où l'oreille souffre-t-elle ? Et surprise : **deux sources de 60 dB font 63 dB, pas 120 !**

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Le son** : le son est une **vibration**. Son **intensité** (amplitude de la vibration) se mesure en **décibels** ; son aigu ou grave se mesure en hertz (voir TP 22).
- **SVT — Audition et santé** : l'oreille et la **cochlée** (cellules ciliées). Au-dessus de **85 dB** (musique forte au casque, concert, moto), l'exposition prolongée **détruit des cellules auditives pour toujours**. Repères : chuchotement 30 dB, conversation 60 dB, circulation 80 dB, concert 110 dB, seuil de douleur 120 dB.
- **Maths — Logarithme** : l'échelle des décibels est **logarithmique** : **× 10 en amplitude = + 20 dB**, **× 2 = + 6 dB**. *dB = 20 × log₁₀(amplitude) + décalage*.
- **Maths — Statistiques** : **valeur efficace (RMS)** = racine de la moyenne des carrés (écart-type) ; **niveau moyen Leq** calculé par les **énergies** (*énergie = 10^(dB/10)*), pas en additionnant les dB.
- **Techno — Capteur analogique, calibration avec une référence, fenêtre glissante de 60 s**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : écran `35 dB Calme`, LED verte. L'Arduino échantillonne le micro des milliers de fois par seconde.
2. **Action** : à chaque tour de `loop()`, il lit une valeur (autour de **512** au silence) et accumule les écarts et leurs **carrés**.
3. **Traitement** : toutes les 100 ms : **valeur efficace** (RMS) → décibels. Chaque seconde, il range la moyenne d'énergie ; le **Leq** couvre les 60 dernières secondes.
4. **Résultat** : `67 dB Bruyant` / `Leq48 Max82`. LED : 🟢 < 70 dB, 🟠 70-85 dB, 🔴 ≥ 85 dB. **Appui court** : calibration ; **appui long (1,5 s)** : remise à zéro du maximum et du Leq.

| Niveau | Nom | LED | Exemple |
|---|---|---|---|
| < 40 dB | Calme | 🟢 | bibliothèque |
| 40 – 60 dB | Normal | 🟢 | conversation calme |
| 60 – 70 dB | Bruyant | 🟢 | cantine |
| 70 – 85 dB | Très fort | 🟠 | rue passante |
| ≥ 85 dB | **DANGER** | 🔴 | concert, tondeuse |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Module micro **MAX4466** (amplificateur électret, 3 broches) | sortie **OUT** analogique, centrée à ~ 2,5 V |
| 3 | LED : verte, orange, rouge | |
| 3 | Résistances | **220 Ω** |
| 1 | Bouton poussoir | calibration (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Téléphone avec une **appli de sonomètre** | référence pour calibrer |
| 1 | Breadboard + ~14 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

> 🎧 **Calibration** : les chiffres du sonomètre n'ont de sens qu'après **calibration**. Avec ton téléphone, génère (ou trouve) un son régulier qui affiche 60 dB, place le micro à côté, puis **appuie brièvement** sur le bouton. Le montage ne remplace pas un sonomètre professionnel.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **MAX4466** : **VCC → +**, **GND → −**, **OUT → A0**. Tourne la petite vis du module pour régler le **gain** : au silence la valeur doit rester autour de 512, et sans saturer (1023 ou 0) avec un son fort.
3. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche ; **cathode (patte courte, −)** → GND. Verte : **D4**, orange : **D5**, rouge : **D6**.
4. **Bouton** : une patte sur **D2**, l'autre au GND.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| MAX4466 | VCC / GND | **5V** / **GND** | |
| MAX4466 | OUT | **A0** | signal autour de 512 |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED orange + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |
| Bouton | Patte 1 | **D2** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
   valeur lue (0-1023)
      700 ┤   ╱╲    ╱╲        ╱╲      ← son fort : grande oscillation
      512 ┤──╱──╲──╱──╲──────╱──╲──── silence : valeur ~ 512
      300 ┤        ╲╱    ╲╱
          └──────────────────────────► temps
      amplitude efficace (RMS) → niveau en dB = 20 × log₁₀(RMS) + décalage

   +10 dB = énergie ×10        +20 dB = amplitude ×10        +6 dB = amplitude ×2
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Silence** : l'écran doit afficher ≈ 35 dB et la LED verte. Sinon, règle le gain du MAX4466 (vis).
3. **Calibre** avec le téléphone (60 dB) comme décrit plus haut.
4. Mesure : la salle de classe, le couloir, la cour, la cantine, une chanson à plusieurs volumes. Note le **Leq** et le **maximum**.
5. **Appui long** pour tout remettre à zéro avant une nouvelle série.

### 🧪 Pour l'animateur

```bash
make test-43
```

Les tests utilisent un **micro simulé** (sinusoïde d'amplitude réglable autour de 512) : + 20 dB quand l'amplitude × 10, + 6 dB quand elle × 2, Leq de 50 et 70 dB = 67 dB, décalage constant ignoré, calibration, appui long. Les valeurs réelles dépendent du micro et du **gain** : la calibration est indispensable.

## 7. Pour aller plus loin (défis bonus)

1. **Carte du bruit du collège** : mesure 10 endroits (classe, couloir, cour, cantine, gymnase…), trace un **diagramme en barres**, et propose 3 actions pour réduire le bruit là où il dépasse 70 dB.
2. **Casque et musique** : mesure le bruit **à l'extérieur** d'un casque pendant que quelqu'un écoute sa musique à 50 %, 75 %, 100 %. À partir de quel volume dépasse-t-on 85 dB ? Combien de minutes par jour est-ce supportable ?
