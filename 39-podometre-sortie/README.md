# 👟 TP 39 — Le Podomètre de la Sortie

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(6e%20--%204e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Maths%20(proportionnalit%C3%A9%2C%20vitesse)%20%7C%20SVT%20(effort%2C%20%C3%A9nergie)%20%7C%20EPS-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Combien de pas pour aller au collège ? Combien de kilomètres à la sortie nature ? Ton Arduino compte tout !**

---

## 1. Le Concept (l'effet « Waouh »)

À chaque pas, ton corps reçoit un petit « choc » vers le haut. Le capteur de mouvement (accéléromètre) le **sent** : l'Arduino compte les pics et en déduit tes **pas**, la **distance** (pas × longueur de ta foulée), ta **vitesse** et les **calories** dépensées. Mets-le à la ceinture, lance-toi dans la cour : les chiffres grimpent ! Il marche **même si tu le retournes ou le mets en poche**, car il ne dépend pas de l'orientation.

## 2. Ce que l'on révise (le lien avec les cours)

- **Maths — Proportionnalité** : *distance = pas × longueur d'un pas*. 1 000 pas de 65 cm = 650 m. **Vitesse** = *cadence × foulée*.
- **Maths — Conversions et unités** : cm → m → km ; pas/min → km/h (*× 60 ÷ 1000*) ; ms → minutes.
- **Maths — Moyenne** : la cadence est la moyenne des 5 derniers intervalles entre pas.
- **Physique — Accélération et Pythagore 3D** : *norme = √(x² + y² + z²)* (1 g au repos).
- **SVT / EPS — Effort et énergie** : marche, course, **dépense calorique** (≈ 0,9 kcal par kg et par km), **cadence** de marche (100-120 pas/min), activité physique recommandée (10 000 pas par jour !).
- **Techno — Capteur d'accélération, détection de pics, hystérésis anti-double comptage**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : écran `Pas: 0` / `Dist: 0.00 km`. L'Arduino calibre sa valeur « calme » (≈ 1 g).
2. **Action** : 50 fois par seconde, il lit l'accélération sur les 3 axes.
3. **Traitement** : norme 3D ; si elle s'écarte de la valeur calme de **plus de 0,20 g**, c'est un **pas** (un seul compté par pic, au moins 280 ms entre deux pas). La cadence est la moyenne des 5 derniers intervalles.
4. **Résultat** : l'écran alterne `Pas: 1234` / `Dist: 0.80 km` et `Temps 15 min` / `5.3km/h 32kcal`. Le potentiomètre règle ta **foulée** (40 à 100 cm). Le bouton remet à zéro.

| Activité | Cadence typique | Vitesse (foulée 65 cm) |
|---|:--:|:--:|
| Marche lente | 80 pas/min | 3,1 km/h |
| Marche normale | 110 pas/min | 4,3 km/h |
| Marche rapide | 130 pas/min | 5,1 km/h |
| Course | 160 pas/min | 6,2 km/h (foulée plus longue en vrai) |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **MPU-6050** (module GY-521) | accéléromètre |
| 1 | **Potentiomètre** 10 kΩ | longueur de la foulée |
| 1 | Bouton poussoir | remise à zéro (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Pile 9 V + clip jack (ou batterie USB) | pour marcher sans ordinateur |
| 1 | Boîte / ceinture / sac banane | boîtier **bien fixé** (sinon les chocs sont faux) |

**Bibliothèque à installer** : `LiquidCrystal I2C`. Le MPU-6050 se lit avec `Wire`.

> 🎒 **Sécurité** : fixe bien les fils. Ne marche pas en regardant l'écran. Débranche la pile 9 V après usage.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−). En balade : alimente par la **prise jack** de l'Uno avec la pile 9 V.
2. **MPU-6050** : **VCC → +**, **GND → −**, **SDA → A4**, **SCL → A5**.
3. **Potentiomètre** : patte gauche → **GND**, droite → **5V**, **curseur → A0**.
4. **Bouton** : une patte sur **D2**, l'autre au **GND**.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5** (même bus I2C que le MPU).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| MPU-6050 | VCC / GND | **5V** / **GND** | |
| MPU-6050 | SDA / SCL | **A4** / **A5** | partagés avec le LCD |
| Potentiomètre | Curseur | **A0** | foulée 40-100 cm |
| Bouton RAZ | Patte 1 | **D2** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
   Accélération (g)
     1,6 ┤      ╱╲        ╱╲        ╱╲      ← un pic = un pas
     1,2 ┤     ╱  ╲      ╱  ╲      ╱  ╲
     1,0 ┤────╱────╲────╱────╲────╱────╲──── valeur "calme"
         └──────────────────────────────► temps
                ▲          ▲          ▲
              pas 1       pas 2      pas 3     (≥ 0,20 g au-dessus de 1 g)

   Arduino Uno : A4/A5 ─ MPU-6050 + LCD    A0 ◄ potentiomètre    D2 ◄ bouton
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Mesure ta foulée** : marche 10 pas, mesure la distance, divise par 10. Règle le potentiomètre sur cette valeur.
3. Fixe le boîtier à la ceinture ou dans un sac banane, **sans qu'il bouge**.
4. Marche 100 pas en les comptant : le compteur affiche-t-il 100 ± 3 ?
5. Parcours une distance connue (100 m) : compare la distance affichée.

### 🧪 Pour l'animateur

```bash
make test-39
```

Les tests simulent marche (109 pas/min), course, boîtier posé sur la tranche, petites vibrations (non comptées), arrêts et reprises, remise à zéro et MPU absent. Le **capteur** de la vraie vie est plus bruité : il peut falloir ajuster `SEUIL_PAS_G` (0,15 à 0,35 g) selon l'endroit où tu portes le boîtier.

## 7. Pour aller plus loin (défis bonus)

1. **Objectif 10 000 pas** : ajoute un message « Bravo ! » à 10 000 pas et fais clignoter une LED. Combien de kilomètres et de calories cela représente-t-il ?
2. **Marche contre course** : fais le même trajet en marchant puis en courant. Compare la **cadence** et la **durée**. Pour une même distance, qui dépense le plus de calories ?
