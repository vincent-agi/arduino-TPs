# 🚪 TP 05 — Le Compteur de Visites

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Maths%20(statistiques)%20%7C%20Physique%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno%20%2F%20MKR%201010-00979D)

> **Combien de personnes entrent dans ta classe ? L'Arduino compte pour toi !**

---

## 1. Le Concept (l'effet « Waouh »)

Place le capteur face à une porte ou dans un couloir. Chaque fois que quelqu'un passe, **le compteur augmente** sur l'écran et l'Arduino calcule le **nombre moyen de visiteurs par minute**. Idéal pour une expo, une porte ouverte ou un défi : « Combien de personnes passent à la récré ? »

## 2. Ce que l'on révise (le lien avec les cours)

- **Maths — Statistiques** : effectif total, **moyenne** (nombre de visiteurs ÷ durée), taux par minute, recueil et organisation de données.
- **Maths — Proportionnalité** : convertir des millisecondes en minutes (× 60 000).
- **Physique — Ultrasons et distance** : d = v × t ÷ 2 (le son fait l'aller-retour), v = 343 m/s.
- **Techno — Capteurs et calibration** : régler un capteur sur son environnement, détecter un **changement** plutôt qu'une valeur fixe, éviter les **doublons**.
- **Techno — Affichage** : écran LCD sur bus I2C (2 fils seulement !).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : pendant 1,5 s (« Calibration… Ne bougez pas »), l'Arduino mesure la distance du mur vide d'en face : la **distance de référence**.
2. **Action** : 20 fois par seconde, il mesure la distance avec le HC-SR04.
3. **Traitement** : quelqu'un est détecté si la distance est **30 cm plus courte** que la référence. On compte un visiteur quand la personne **arrive** (pas pendant qu'elle reste), et on ignore les doublons pendant 0,5 s.
4. **Résultat** : l'écran affiche `Visiteurs: N` et `Moy: x.x/min`. Le bouton remet tout à zéro.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** (ou MKR WiFi 1010, voir ⚠️) + câble USB | |
| 1 | Capteur à ultrasons **HC-SR04** | 5 V |
| 1 | Écran **LCD 16×2 avec module I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Bouton poussoir | remise à zéro |
| 1 | Résistance **10 kΩ** (pull-down du bouton) | |
| 1 | Breadboard + ~12 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (de Frank de Brabander) via *Outils → Gérer les bibliothèques*. `Wire` est déjà fournie avec l'IDE.

> ⚠️ Sur la **MKR WiFi 1010** (3,3 V), le HC-SR04 et l'écran LCD ont besoin du **5 V** (broche *VIN* de la MKR quand elle est alimentée en USB). Les broches I2C de la MKR sont **D11 (SDA)** et **D12 (SCL)**. Avec une **Uno**, tout est plus simple : c'est ce qu'on recommande.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **HC-SR04** : VCC → +, GND → −, TRIG → **D9**, ECHO → **D10**. Oriente-le vers le mur d'en face (ou le passage).
3. **LCD I2C** : GND → −, VCC → +, **SDA → A4**, **SCL → A5** (Uno).
4. **Bouton + pull-down** : une patte au **5V**, l'autre à la **broche D2**. La résistance **10 kΩ** relie cette patte (côté D2) au **GND** : le bouton relâché lit 0 V (LOW), appuyé il lit 5 V (HIGH).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino (Uno) | Remarque |
|---|---|---|---|
| HC-SR04 | VCC | **5V** | |
| HC-SR04 | TRIG | **D9** | |
| HC-SR04 | ECHO | **D10** | |
| HC-SR04 | GND | **GND** | |
| LCD I2C | VCC | **5V** | |
| LCD I2C | GND | **GND** | |
| LCD I2C | SDA | **A4** | données I2C |
| LCD I2C | SCL | **A5** | horloge I2C |
| Bouton | Patte 1 | **5V** | |
| Bouton | Patte 2 | **D2** | + 10 kΩ vers GND (pull-down) |

### Schéma ASCII

```text
       Arduino Uno                 HC-SR04              LCD 16x2 I2C
     ┌─────────────┐             ┌─────────┐          ┌──────────────┐
     │          5V ├─────┬───────┤ VCC     │    ┌─────┤ VCC          │
     │         GND ├──┬──┼───────┤ GND     │    │  ┌──┤ GND          │
     │          D9 ├──┼──┼───────┤ TRIG    │    │  │  │              │
     │         D10 ├◄─┼──┼───────┤ ECHO    │    │  │  │              │
     │          A4 ├──┼──┼───────┼─────────┼────┼──┼──┤ SDA          │
     │          A5 ├──┼──┼───────┼─────────┼────┼──┼──┤ SCL          │
     │             │  │  │       └─────────┘    │  │  └──────────────┘
     │          D2 ├◄─┼──┼──┬── [BOUTON] ── 5V  │  │
     └─────────────┘  │  │  └──[10 kΩ]── GND    │  │
                      └──┴──── rails GND / 5V ───┴──┘
```

## 6. Installation & Lancement

1. Installe la bibliothèque **LiquidCrystal I2C** (voir plus haut).
2. Ouvre `src/main.ino`, choisis **Arduino Uno** et le bon **Port**, puis **Téléverser**.
3. Si l'écran reste vide : règle le contraste avec la **vis bleue** au dos du module, ou essaie l'adresse `0x3F` dans `ADRESSE_LCD`.
4. **Ne bouge pas** pendant la calibration (1,5 s), puis passe devant le capteur !

### 🧪 Pour l'animateur

```bash
make test-05
```

## 7. Pour aller plus loin (défis bonus)

1. **Heure de pointe** : compte les visiteurs pendant 5 minutes puis affiche le **record par minute**. À quel moment de la récré y a-t-il le plus de passage ?
2. **Sens du passage** : ajoute un 2ᵉ capteur HC-SR04. Si le capteur A détecte avant le B, la personne entre ; sinon elle sort. Affiche le nombre de personnes **présentes** dans la salle.
