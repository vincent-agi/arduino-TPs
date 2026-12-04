# ⏱️ TP 15 — Le Chronomètre de Galilée

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(3e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(chute%20libre)%20%7C%20Maths%20(formules)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Galilée aurait adoré : mesure toi-même l'accélération de la pesanteur, au dixième de milliseconde !**

---

## 1. Le Concept (l'effet « Waouh »)

Pose une bille sur un petit bouton, lâche-la : elle tombe sur un disque qui capte le choc. L'Arduino a chronométré la chute, à **0,1 milliseconde** près. Il calcule alors *g* — l'accélération de la pesanteur — et te dit de combien tu t'es trompé par rapport aux 9,81 m/s² du cours. Une bille lâchée de 1 mètre touche le sol en seulement **0,45 seconde**, impossible à chronométrer à la main : c'est tout l'intérêt de l'Arduino !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Chute libre** : tous les corps lourds tombent avec la **même accélération** *g* ≈ 9,81 m/s² (si on néglige les frottements de l'air). Une bille de plomb et une bille de verre arrivent en même temps.
- **Physique — Vitesse et accélération** : la vitesse augmente régulièrement : *v = g × t*. Après 0,45 s, la bille va à 4,4 m/s, soit 16 km/h !
- **Maths — Formules et équations** : *d = ½ × g × t²* donc *g = 2d ÷ t²* (isoler une inconnue) et *t = √(2d ÷ g)* (racine carrée).
- **Maths — Pourcentages et incertitudes** : l'écart relatif *(mesuré − théorique) ÷ théorique × 100*.
- **Maths — Unités** : millisecondes, microsecondes, secondes (× 1 000 000).
- **Techno — Capteurs et mesure du temps** : `micros()`, capteur **piézoélectrique** (le choc crée une petite tension), **contact** qui se relâche, moyenne de plusieurs essais.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'écran affiche « Pose la bille ». Quand la bille repose sur le bouton (stable 20 ms) : « Pret ! Lache... ».
2. **Action** : tu retires la bille (ou tu coupes l'électro-aimant) : le **bouton se relâche** et le chrono démarre (`micros()`).
3. **Traitement** : le disque piézo capte le choc au sol (on ignore les 50 premières ms de vibrations du lâcher). Le chrono s'arrête. L'Arduino calcule `g = 2 × d ÷ t²` et vérifie que le résultat est plausible (entre 5 et 15).
4. **Résultat** : `t = 451.2 ms` et `g = 9.81 m/s2` à l'écran. Le Moniteur Série donne l'écart en %, la vitesse au sol, le temps théorique et la **moyenne** de tous les essais.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Bouton poussoir (ou 2 lames métalliques « contact ») | la bille repose dessus et l'enfonce |
| 1 | **Disque piézoélectrique** (buzzer piézo nu) | collé sur une planche rigide au sol |
| 1 | Résistance **1 MΩ** | en parallèle du disque piézo (le « décharge ») |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Bille en acier (ou balle de ping-pong lestée) | plus dense = moins de frottements |
| 1 | Règle graduée ou mètre ruban + support / potence | hauteur de chute **1,00 m** |
| 1 | Breadboard + fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Bouton de lâcher** : une patte sur **D2**, l'autre au **GND** (`INPUT_PULLUP` : LOW = bille posée). Place-le **en haut** du dispositif, la bille posée dessus l'enfonce.
3. **Piézo** : fil **rouge** (+) → **A0** ; fil **noir** (−) → **GND**. La résistance **1 MΩ** est branchée **entre A0 et GND**, en parallèle du piézo. Colle le disque sur une planche **en bas** : c'est le sol.
4. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
5. **Mesure la hauteur** entre la **base de la bille posée** et le **disque piézo**, et recopie-la dans `HAUTEUR_CHUTE_M`.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Bouton de lâcher | Patte 1 | **D2** | patte 2 → GND (INPUT_PULLUP) |
| Piézo | Fil rouge (+) | **A0** | + résistance 1 MΩ vers GND |
| Piézo | Fil noir (−) | **GND** | |
| Résistance 1 MΩ | Patte 1 / patte 2 | **A0** / **GND** | décharge le piézo |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
      [ potence ]
        │   ●  ← bille posée sur le bouton (D2 = LOW)
      [BOUTON]──────────── D2 (et patte 2 → GND)
        │
        │  hauteur d (1,00 m)      d = ½ g t²
        ▼
      ───────────────
      [ PIÉZO collé ]──── A0 ──┬── [ 1 MΩ ] ── GND
       sur planche             └── (fil noir du piézo → GND)

          Arduino Uno
        ┌──────────────┐
        │  D2   ◄──────┼── bouton de lâcher
        │  A0   ◄──────┼── piézo
        │  A4/A5 ──────┼──► LCD I2C
        │  5V / GND    │
        └──────────────┘
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Modifie `HAUTEUR_CHUTE_M` avec **ta** mesure (au millimètre près !).
3. Pose la bille sur le bouton, attends « Pret ! », puis **retire la bille d'un geste net** (ou lâche-la avec un petit tube / une pince).
4. Fais **au moins 5 essais** et regarde la moyenne dans le Moniteur Série (9600 bauds).
5. **Si le choc n'est pas détecté** : baisse `SEUIL_IMPACT` ou colle mieux le piézo sur une surface rigide.

### 🧪 Pour l'animateur

```bash
make test-15
```

Les tests simulent des chutes (451 ms, 150 ms…) et vérifient le calcul de *g*, le rejet des vibrations parasites et des mesures non plausibles. Pas de test de la précision mécanique : la dispersion vient surtout du lâcher et de la hauteur.

## 7. Pour aller plus loin (défis bonus)

1. **Fais varier la hauteur** : 0,25 m, 0,50 m, 1,00 m, 2,00 m. Trace *d = f(t²)* : tu dois obtenir une **droite** de pente *g ÷ 2* (proportionnalité !).
2. **Le défi de Galilée** : compare une bille d'acier et une balle de ping-pong de même taille. Laquelle tombe le plus vite ? Pourquoi (frottements de l'air) ? Que se passerait-il dans le vide, sur la Lune (*g* = 1,62) ?
