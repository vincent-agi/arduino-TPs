# 🌬️ TP 29 — L'Anémomètre à Coupelles

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(vitesse)%20%7C%20Maths%20(p%C3%A9rim%C3%A8tre%2C%20conversions)%20%7C%20SVT%20(m%C3%A9t%C3%A9o)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Fabrique ton propre anémomètre avec 3 gobelets, un aimant et un Arduino : c'est le vent qui joue !**

---

## 1. Le Concept (l'effet « Waouh »)

Trois gobelets collés au bout de baguettes forment une petite éolienne. Au moindre souffle, elle tourne ! À chaque tour, un **aimant** passe devant un capteur : l'Arduino compte les tours en **3 secondes** et en déduit la **vitesse du vent en km/h**. L'écran affiche aussi le **niveau de Beaufort** (de 0 à 12) : *« B4 Jolie brise »*. Souffle dessus avec un ventilateur : à quelle vitesse tourne-t-il ?

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Vitesse** : *v = distance ÷ temps*. Une coupelle parcourt le **périmètre du cercle** 2πr à chaque tour : *v = 2πr × (tours par seconde)*.
- **Maths — Périmètre d'un cercle, fréquence, conversions** : tours par seconde (**Hz**), m/s → km/h (× 3,6), proportionnalité (2× plus de tours = 2× plus de vent).
- **SVT / Géographie — Météo** : l'**échelle de Beaufort** (0 : calme → 12 : ouragan), tempêtes, éoliennes et énergies renouvelables.
- **Physique — Magnétisme** : l'aimant et le capteur à **effet Hall** (un champ magnétique le fait basculer).
- **Techno — Capteur de proximité, comptage d'impulsions, fenêtre de mesure**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'écran affiche `0km/h max 0` et `B0 Calme`.
2. **Action** : à chaque tour, l'aimant passe devant le capteur de Hall : la broche D2 passe à LOW. L'Arduino compte (en ignorant les rebonds de moins de 5 ms).
3. **Traitement** : toutes les 3 s : `tours/s = nombre ÷ 3`, `v coupelles = 2π × rayon × tours/s`, `vent = v × 2,5 × 3,6` (km/h). Le coefficient 2,5 corrige le fait que les coupelles tournent **moins vite que le vent**.
4. **Résultat** : `23km/h max 41` et `B4 Jolie brise`. Le bouton remet la rafale maximale à zéro. Le Moniteur Série détaille chaque mesure.

| Beaufort | Vent (km/h) | Nom |
|:--:|:--:|---|
| 0 | < 1 | Calme |
| 2 | 6 – 11 | Légère brise |
| 4 | 20 – 28 | Jolie brise |
| 6 | 39 – 49 | Vent frais |
| 8 | 62 – 74 | Coup de vent |
| 12 | ≥ 118 | Ouragan |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Capteur à effet Hall **A3144** (3 broches) | ou module « Hall » |
| 1 | Petit aimant | collé sous une branche de la croix |
| 3 | Gobelets en plastique (ou demi-balles de ping-pong) | les « coupelles » |
| 2 | Baguettes croisées (ou pailles + bouchon) | axe qui tourne sur une vis ou un roulement |
| 1 | Bouton poussoir | RAZ du maximum (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

> 📏 **Mesure le rayon** (de l'axe au CENTRE d'une coupelle) et mets-le dans `RAYON_COUPELLES_M`. Pour étalonner `FACTEUR_COUPELLES`, compare avec une appli météo ou un anémomètre de référence.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **A3144** (face plate vers toi) : broche 1 **VCC → +**, broche 2 **GND → −**, broche 3 **OUT → D2** (sortie à collecteur ouvert : la résistance de rappel est interne avec `INPUT_PULLUP`).
3. Place le capteur **à 3-5 mm** de la trajectoire de l'aimant. Le côté de l'aimant (pôle) compte : s'il ne déclenche pas, retourne-le.
4. **Bouton** : une patte sur **D3**, l'autre au **GND**. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| A3144 Hall | VCC (1) | **5V** | |
| A3144 Hall | GND (2) | **GND** | |
| A3144 Hall | OUT (3) | **D2** | LOW quand l'aimant est devant |
| Bouton RAZ | Patte 1 | **D3** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
          vue de dessus
            ◯ coupelle
            │
   ◯ ───────┼─────── ◯          r = rayon (axe → centre d'une coupelle)
            │
            ◯
        🧲 aimant sous une branche → passe devant le capteur Hall à chaque tour

   Capteur Hall A3144 :  VCC → 5V    GND → GND    OUT → D2
   v coupelles = 2 π r × (tours par seconde)         vent = v × 2,5 × 3,6  (km/h)
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Fais tourner les coupelles **à la main** : l'écran doit afficher une vitesse.
3. Place l'anémomètre **dehors**, dégagé, à 1,5 m du sol, ou devant un **ventilateur** à 3 vitesses.
4. Relève la vitesse et le niveau de Beaufort à différents moments de la journée.

### 🧪 Pour l'animateur

```bash
make test-29
```

Les tests simulent des tours de 0 à 20 par seconde (jusqu'à Beaufort 9), l'aimant immobile devant le capteur, les rebonds, la rafale maximale et le retour au calme. Le facteur 2,5 est une **approximation** à étalonner.

## 7. Pour aller plus loin (défis bonus)

1. **Étalonne ton anémomètre** : avec un vrai anémomètre (ou la météo locale), compare 5 mesures. Calcule le facteur moyen à mettre dans `FACTEUR_COUPELLES`.
2. **Station météo vent** : combine-le avec la **girouette** (TP 30) pour afficher « Nord-Ouest, 23 km/h, Beaufort 4 » sur le même écran.
