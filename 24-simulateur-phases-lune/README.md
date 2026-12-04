# 🌙 TP 24 — Le Simulateur de Phases de la Lune

![Niveau](https://img.shields.io/badge/Niveau-Primaire%20(CM2)%20%2F%206e-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Astronomie%20%7C%20Maths%20(angles%2C%20proportionnalit%C3%A9)%20%7C%20SVT%20(mar%C3%A9es)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Pourquoi la Lune change-t-elle de forme ? Fais-la tourner autour de la Terre avec un bouton !**

---

## 1. Le Concept (l'effet « Waouh »)

Place une **lampe** (le Soleil), une **boule de polystyrène** (la Lune) et ta **tête** (la Terre) dans une pièce sombre : en faisant tourner la boule, tu vois toutes les phases ! Ton simulateur fait la même chose avec un **potentiomètre** : tourne le bouton, la Lune avance **jour après jour** dans son cycle de 29,5 jours. L'écran affiche le **jour**, l'**angle**, le **pourcentage de la face éclairée** et le **nom de la phase**. Mieux : il t'explique les **marées** (vives-eaux à la pleine lune, mortes-eaux aux quartiers) !

## 2. Ce que l'on révise (le lien avec les cours)

- **Astronomie — La Lune** : elle **ne produit pas de lumière**, elle **reflète** celle du Soleil. Elle tourne autour de la Terre en **27,3 jours** (révolution), mais ses phases reviennent tous les **29,53 jours** (mois lunaire) car la Terre avance aussi autour du Soleil.
- **Astronomie — Les 8 phases** : nouvelle lune, premier croissant, premier quartier, gibbeuse croissante, **pleine lune**, gibbeuse décroissante, dernier quartier, dernier croissant.
- **Maths — Angles et proportionnalité** : un tour = **360°** en **29,53 jours** → environ **12,2° par jour** (produit en croix). Le cercle est découpé en **8 parts de 45°**.
- **Maths — Pourcentages et fonction cosinus** : la partie éclairée vaut *(1 − cos α) ÷ 2* (0 % → 50 % → 100 % → 50 % → 0 %).
- **Maths — Radians** : l'Arduino calcule avec des radians (*rad = degrés × π ÷ 180*).
- **SVT / Géographie — Les marées** : l'attraction de la **Lune et du Soleil** déforme les océans. Alignés (nouvelle et pleine lune) : **marées de vive-eau** (fortes). À angle droit (quartiers) : **marées de morte-eau** (faibles).
- **Techno — Capteur analogique, conversion de grandeurs, affichage alterné**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'écran affiche le jour 0 (nouvelle lune). Toutes les 50 ms, l'Arduino lit le potentiomètre.
2. **Action** : tu tournes le bouton de la butée gauche (jour 0) à la butée droite (jour 29,5).
3. **Traitement** : `jour = brut × 29,53 ÷ 1023` → `angle = jour ÷ 29,53 × 360` → `éclairé = (1 − cos α) ÷ 2 × 100` → numéro de phase `(angle + 22,5) ÷ 45`.
4. **Résultat** : ligne 1 : `J14.8 180d 100%` (jour, angle, éclairé). Ligne 2 : le **nom de la phase** puis, 3 s plus tard, le **type de marée**, en alternance. Le Moniteur Série annonce chaque changement de phase.

| Angle | Phase | Éclairé | Marée |
|:--:|---|:--:|---|
| 0° | Nouvelle lune | 0 % | vive-eau |
| 45° | Premier croissant | 15 % | vive-eau |
| 90° | Premier quartier | 50 % | morte-eau |
| 135° | Gibbeuse croissante | 85 % | vive-eau |
| 180° | **Pleine lune** | 100 % | vive-eau |
| 270° | Dernier quartier | 50 % | morte-eau |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Potentiomètre** | 10 kΩ, linéaire (rotation ~270°) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~8 fils dupont | |
| 1 | **Maquette** : planche carton, grosse boule de polystyrène (Terre), petite boule (Lune), lampe de bureau (Soleil) | à construire |
| 1 | Un **disque de carton gradué** de 0 à 360° collé sur le bouton du potentiomètre (facultatif) | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Potentiomètre** : patte de gauche → **GND**, patte de droite → **5V**, **patte du milieu (curseur) → A0**.
3. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
4. **Maquette** : fixe l'Arduino sur le côté de la planche. Marque sur le carton les 8 positions de la Lune autour de la Terre (tous les 45°).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Potentiomètre | Patte 1 | **GND** | |
| Potentiomètre | Patte 2 (curseur) | **A0** | tension 0 – 5 V |
| Potentiomètre | Patte 3 | **5V** | |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
          ☀ Soleil (lampe)  ──────────────────►  rayons parallèles

                        Lune (nouvelle, 0°)
                              ●
                         ╱         ╲
        Lune (3e quartier,270°)  Terre 🌍   Lune (1er quartier, 90°)
                 ●         ╲         ╱           ●
                              ●
                        Lune (pleine, 180°)

   Potentiomètre :  butée gauche = jour 0   ───►   butée droite = jour 29,5
                       (0°)                              (360°)

        Arduino Uno                    angle α entre Soleil et Lune vue de la Terre
      ┌─────────────┐
      │ A0 ◄────────┼── curseur du potentiomètre
      │ 5V / GND ───┼── extrémités du potentiomètre
      │ A4 / A5 ────┼──► LCD I2C
      └─────────────┘
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. **Calibre la maquette** : bouton à gauche → place la Lune **entre** le Soleil et la Terre (nouvelle lune). Bouton au milieu → Lune **derrière** la Terre (pleine lune).
3. Tourne le bouton et fais correspondre la position de la Lune sur la maquette avec la phase annoncée. **Observe** la partie éclairée de la boule (d'où tu regardes, côté Terre).
4. Le Moniteur Série (9600 bauds) annonce chaque nouvelle phase.

### 🧪 Pour l'animateur

```bash
make test-24
```

Les tests vérifient les formules (angle, éclairement, 8 phases, marées), l'affichage de l'écran sur toute la course du potentiomètre et l'alternance phase/marée. Pour un **vrai** calendrier lunaire, la nouvelle lune est un jour précis (environ tous les 29,5 jours) : on peut chercher la prochaine !

## 7. Pour aller plus loin (défis bonus)

1. **La Lune aujourd'hui** : cherche la date de la dernière nouvelle lune. Calcule le **nombre de jours écoulés** depuis, règle le potentiomètre sur ce jour et compare à la Lune du soir dans le ciel !
2. **Éclipses** : à quel moment (quelle phase) peut-il y avoir une **éclipse de Soleil** ? Une éclipse de **Lune** ? Pourquoi n'y en a-t-il pas à chaque cycle (la Lune tourne sur une orbite **inclinée de 5°**) ? Dessine-le.
