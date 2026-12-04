# 🍞 TP 13 — L'Alcootest à Levures

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(fermentation)%20%7C%20Chimie%20(gaz)%20%7C%20Maths-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Des êtres vivants microscopiques qui « respirent » du gaz… et un Arduino pour les écouter !**

---

## 1. Le Concept (l'effet « Waouh »)

Mélange de l'eau tiède, du sucre et de la levure de boulanger dans une bouteille : ça mousse, ça gonfle, ça sent le pain ! Les **levures** sont des champignons microscopiques qui mangent le sucre et rejettent du **gaz carbonique (CO₂)** et de l'**alcool**. Ton capteur de gaz le détecte et allume une **barre de 4 LED** : plus la fermentation s'emballe, plus il y a de LED. Tu peux même tracer la **courbe de fermentation** sur plusieurs minutes !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Fermentation et respiration cellulaire** : les levures (êtres vivants unicellulaires) transforment le sucre en l'absence d'oxygène : *sucre → alcool + dioxyde de carbone + énergie*. C'est ce qui fait **lever le pain** et fabrique le **cidre** ou la **bière**.
- **SVT — Facteurs de la vie** : l'activité des levures dépend de la **température**, du **sucre**, de l'eau. À tester !
- **Chimie — Gaz et transformations chimiques** : le CO₂ (dioxyde de carbone) est un gaz incolore et inodore, plus lourd que l'air. Réactifs → produits.
- **Physique — Capteur de gaz (MQ)** : la résistance du capteur **baisse** en présence de gaz. Pont diviseur de tension : *Rs = RL × (1023 − valeur) ÷ valeur*.
- **Maths — Rapports et pourcentages** : rapport *Rs ÷ R0* (1 = air propre), indice en %, seuils.
- **Maths — Graphiques** : tracer une courbe *indice de gaz = f(temps)*, trouver le maximum.
- **Techno — Calibration, temps de chauffe, filtrage (moyenne de 10 lectures)**.

> 💡 **À savoir** : le MQ-135 réagit à plusieurs gaz (CO₂, ammoniac, fumées…). Il donne un indicateur **relatif** de fermentation, pas une mesure précise en ppm. Le MQ-3 réagit surtout à l'**alcool**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : le capteur **chauffe pendant 30 s** (la LED 1 clignote). Garde-le dans l'**air propre**, loin des levures. Pendant les 5 dernières secondes, l'Arduino mesure la résistance **R0** de l'air propre.
2. **Action** : toutes les 100 ms, il lit la valeur du capteur (moyenne de 10 lectures).
3. **Traitement** : valeur → résistance **Rs** → rapport **Rs ÷ R0** → niveau de 0 à 4 et **indice de gaz** (en %).
4. **Résultat** : la barre de LED s'allume, et toutes les 2 s une ligne `temps_s,indice_gaz_pourcent` est envoyée au Moniteur Série (copie-la dans un tableur pour tracer ta courbe).

| Rapport Rs/R0 | Niveau | LED allumées |
|---|---|---|
| ≥ 0,85 | air propre | aucune |
| 0,65 – 0,85 | faible | 1 |
| 0,45 – 0,65 | moyen | 2 |
| 0,25 – 0,45 | fort | 3 |
| < 0,25 | très fort | 4 |

Si le capteur est débranché : les 4 LED clignotent ensemble et un message d'erreur s'affiche. Le bouton relance la calibration.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Module capteur de gaz **MQ-135** (CO₂) ou **MQ-3** (alcool) | 4 broches : VCC, GND, DO, AO |
| 4 | LED (2 vertes, 1 orange, 1 rouge, par exemple) | |
| 4 | Résistances | **220 Ω** |
| 1 | Bouton poussoir | calibration (`INPUT_PULLUP`) |
| 1 | Breadboard + ~14 fils dupont | |
| — | **Expérience** : 1 bouteille en plastique (50 cl), 1 sachet de levure de boulanger, 2 c. à soupe de sucre, eau tiède (~35 °C), 1 ballon | |

**Bibliothèques : aucune.**

> ⚠️ Le capteur MQ **chauffe** (≈ 50 °C) : ne le touche pas ! Ne le branche jamais au 12 V. Ne respire pas de gaz fort près du capteur. L'expérience est **inoffensive** (levure + sucre + eau), mais n'avale pas le liquide.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Capteur MQ** : **VCC → +**, **GND → −**, **AO (sortie analogique) → A0**. On n'utilise pas la sortie numérique **DO**.
3. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche Arduino ; **cathode (patte courte, −)** → rail GND. Place-les en ligne : la LED 1 (la plus à gauche) s'allume en premier.
4. **Bouton** : une patte sur **D2**, l'autre au **GND**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Module MQ-135 / MQ-3 | VCC | **5V** | |
| Module MQ-135 / MQ-3 | GND | **GND** | |
| Module MQ-135 / MQ-3 | AO | **A0** | sortie analogique |
| LED 1 + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED 2 + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED 3 + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |
| LED 4 + 220 Ω | Anode (via résistance) | **D7** | cathode → GND |
| Bouton | Patte 1 | **D2** | patte 2 → GND |

### Schéma ASCII

```text
        Arduino Uno                         Module MQ
      ┌──────────────┐                    ┌──────────┐
      │         5V   ├────────────────────┤ VCC      │
      │        GND   ├────────┬───────────┤ GND      │
      │         A0   ├◄───────┼───────────┤ AO       │
      │              │        │           └──────────┘
      │         D4   ├─[220Ω]─►|─┐   LED 1 (faible)
      │         D5   ├─[220Ω]─►|─┤   LED 2
      │         D6   ├─[220Ω]─►|─┤   LED 3
      │         D7   ├─[220Ω]─►|─┤   LED 4 (fort)
      │         D2   ├─[ BOUTON ]┤
      └──────────────┘           └── rail GND (−)
   ►| = LED : anode (+, longue) côté résistance, cathode (−, courte) vers GND
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Ouvre le **Moniteur Série** (9600 bauds). Attends **30 s** : « Pret ! ». *Astuce : un MQ neuf donne de meilleurs résultats après quelques heures de chauffe ; branche-le en avance !*
3. **Expérience** : dans la bouteille, mélange 150 mL d'eau tiède, 2 c. à soupe de sucre, 1 c. à café de levure. Enfile un ballon sur le goulot. Place le capteur **à l'entrée du goulot** (ou sous le ballon qui gonfle, en le laissant dans l'air).
4. Observe la barre de LED monter pendant 10 à 30 minutes. **Note la courbe** avec les valeurs du Moniteur Série.
5. **Comparaison** : refais l'expérience **sans sucre**, avec de l'eau **froide**, ou avec de l'eau **très chaude** (> 60 °C). Que se passe-t-il ?

### 🧪 Pour l'animateur

```bash
make test-13
```

Les tests simulent le capteur (résistance calculée pour des niveaux de gaz connus). Les seuils sont des **réglages indicatifs** : selon le module, adaptez `RESISTANCE_CHARGE_KOHMS` et les `RAPPORT_NIVEAU_*`.

## 7. Pour aller plus loin (défis bonus)

1. **Le facteur température** : réalise 3 bouteilles identiques à 5 °C (frigo), 20 °C et 35 °C. Laquelle déclenche la 4ᵉ LED en premier ? Trace les 3 courbes sur le même graphique. Quelle est la température idéale pour les levures ?
2. **Alarme de fermentation** : ajoute un buzzer qui sonne quand l'indice dépasse 80 %, pour être prévenu quand la pâte à pain a bien levé.
