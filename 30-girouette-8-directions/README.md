# 🧭 TP 30 — La Girouette à 8 Directions

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(6e%20--%204e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-G%C3%A9ographie%20(points%20cardinaux)%20%7C%20Maths%20(angles)%20%7C%20%C3%89lectricit%C3%A9-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **D'où vient le vent ? Ta girouette l'annonce : « Vent d'Ouest ! »**

---

## 1. Le Concept (l'effet « Waouh »)

Une girouette tourne pour pointer vers l'endroit **d'où vient le vent**. La tienne cache un petit secret : sous la flèche, un **aimant** ferme l'un des **8 interrupteurs magnétiques** (reeds) placés en cercle. Chacun est relié à une **résistance différente**, et l'Arduino devine lequel est fermé en mesurant une tension sur **une seule broche**. Il affiche *« Vent: Nord-Ouest »* et vers où le vent souffle. Un seul fil pour 8 directions : malin !

## 2. Ce que l'on révise (le lien avec les cours)

- **Géographie — Orientation** : les 4 points cardinaux (N, E, S, O) et les 4 intermédiaires (NE, SE, SO, NO) forment la **rose des vents**. Un vent **d'Ouest** vient de l'Ouest et souffle **vers l'Est**.
- **Maths — Angles** : un tour = 360°, 8 directions → **45° chacune**. L'opposé d'une direction est à **180°** (4 directions plus loin).
- **Électricité — Pont diviseur de tension** : une résistance fixe de 10 kΩ et une résistance variable (selon le reed fermé) se partagent la tension : *brut = 1023 × Rx ÷ (10 000 + Rx)*. Chaque *Rx* donne une valeur **unique**.
- **Électricité — Interrupteur magnétique** : un reed se ferme sous l'effet d'un aimant.
- **Techno — Une entrée, plusieurs informations** : économiser des broches ; filtrage (la direction doit rester la même 300 ms) ; tolérance des résistances (±5 %).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : « Direction ? » tant qu'aucun reed n'est fermé.
2. **Action** : toutes les 50 ms, l'Arduino lit la tension de A0.
3. **Traitement** : il cherche, parmi les 8 valeurs possibles, **la plus proche** de la mesure. La direction doit rester **identique 300 ms** (l'aimant passe entre deux reeds en tournant).
4. **Résultat** : `Vent: Nord-Ouest` / `315 deg > SE` (le vent souffle vers le Sud-Est). Le Moniteur Série détaille la phrase.

| Direction | Angle | Résistance du reed | Valeur lue |
|---|:--:|:--:|:--:|
| Nord | 0° | 1 kΩ | ≈ 93 |
| Nord-Est | 45° | 2,2 kΩ | ≈ 184 |
| Est | 90° | 3,3 kΩ | ≈ 253 |
| Sud-Est | 135° | 4,7 kΩ | ≈ 326 |
| Sud | 180° | 6,8 kΩ | ≈ 415 |
| Sud-Ouest | 225° | 10 kΩ | ≈ 512 |
| Ouest | 270° | 22 kΩ | ≈ 703 |
| Nord-Ouest | 315° | 47 kΩ | ≈ 843 |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 8 | Capteurs **reed** (ampoule à lames souples) | disposés en cercle à 45° les uns des autres |
| 8 | Résistances de 8 valeurs différentes | **1 kΩ, 2,2 kΩ, 3,3 kΩ, 4,7 kΩ, 6,8 kΩ, 10 kΩ, 22 kΩ, 47 kΩ** |
| 1 | Résistance fixe | **10 kΩ** |
| 1 | Aimant | collé sous la flèche de la girouette, pôle vers le bas |
| 1 | Girouette (flèche en carton + axe + roulement ou vis) | à construire, **le cercle de reeds doit être horizontal** |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Résistance fixe 10 kΩ** : une patte au **5V**, l'autre patte au **point X**. **X → A0**.
3. **Chaque reed** est branché **en série avec SA résistance** (reed + résistance), entre **X** et **GND**. Les 8 branches sont en parallèle entre X et GND.
4. Dispose les reeds en cercle, **Nord en haut** (là où pointe le zéro de ta rose des vents). Respecte l'ordre : N, NE, E, SE, S, SO, O, NO dans le sens des aiguilles d'une montre.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Résistance fixe 10 kΩ | Patte 1 | **5V** | haut du pont |
| Résistance fixe 10 kΩ | Patte 2 (point X) | **A0** | + une patte de chaque reed |
| 8 branches « reed + résistance » | autre extrémité | **GND** | en parallèle |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
                 N (1 kΩ)
        NO (47k)  │   NE (2,2k)
              ╲   │   ╱
       O (22k) ── ✱ ── E (3,3k)        ✱ = aimant sous la flèche
              ╱   │   ╲
        SO (10k)  │   SE (4,7k)
                 S (6,8k)

   5V ──[ 10 kΩ ]──┬────────► A0
                   ├── reed N + 1 kΩ ─────── GND
                   ├── reed NE + 2,2 kΩ ──── GND
                   ├── ... (8 branches) ──── GND
                   └── reed NO + 47 kΩ ───── GND
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. Teste avec l'aimant dans la main : approche-le d'un reed après l'autre, l'écran doit afficher les 8 directions.
3. Oriente le **Nord** de la girouette vers le vrai Nord (boussole !). Le montage dehors : électronique à l'abri, **aimant et reeds** à l'extérieur uniquement s'ils sont bien étanches (colle chaude / gaine).
4. Compare avec une appli météo : le vent vient-il bien du même secteur ?

### 🧪 Pour l'animateur

```bash
make test-30
```

Les tests simulent les 8 reeds avec des résistances à ±5 % et ±10 %, l'aimant entre deux reeds, les lectures parasites et un tour complet de girouette.

## 7. Pour aller plus loin (défis bonus)

1. **16 directions** : un aimant assez large ferme parfois **2 reeds voisins** en même temps (résistances en parallèle) : tu obtiens 8 valeurs de plus ! Calcule-les avec la formule du pont diviseur et ajoute-les : NNE, ENE, ESE…
2. **Station vent complète** : relie la girouette et l'anémomètre (TP 29) dans le même programme pour afficher *« Ouest, 23 km/h, Beaufort 4 »*.
