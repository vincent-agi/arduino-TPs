# ⏲️ TP 42 — Le Pendule de Galilée

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(pendule%2C%20pesanteur)%20%7C%20Maths%20(racine%20carr%C3%A9e%2C%20formules)%20%7C%20Histoire-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **En 1583, Galilée regardait un lustre osciller dans la cathédrale de Pise et chronométrait avec son pouls. Toi, tu as un Arduino !**

---

## 1. Le Concept (l'effet « Waouh »)

Fabrique un **pendule** (un fil et un écrou lourd). Une **barrière infrarouge** placée tout en bas de la trajectoire détecte chaque passage de la boule. L'Arduino mesure la **période** *T* (le temps d'un aller-retour) au millième de seconde et en déduit **g**, l'accélération de la pesanteur : **9,81 m/s²** ! Et quand tu changes la **longueur du fil** (potentiomètre), la période change… mais pas la masse de la boule, ni l'amplitude du balancement.

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Le pendule simple** : la **période** *T* ne dépend que de la **longueur** *L* et de la **pesanteur** *g* : **T = 2π √(L ÷ g)**. Elle ne dépend **ni de la masse**, **ni de l'amplitude** (pour des angles de moins de 15°) : c'est l'**isochronisme** découvert par Galilée.
- **Physique — Pesanteur** : sur Terre *g* ≈ 9,81 m/s², sur la **Lune** 1,62 m/s² (le même pendule oscille 2,5 fois plus lentement !).
- **Maths — Formules, racines carrées et équations** : isoler g : **g = 4π² L ÷ T²**. Si on **multiplie L par 4**, **T est multiplié par 2**.
- **Maths — Moyenne** : on moyenne les 5 dernières périodes pour gagner en précision.
- **Histoire des sciences** : Galilée (1564-1642), invention de l'**horloge à pendule** par Huygens (1656).
- **Techno — Chronométrage au microsecond, front descendant, anti-rebond, barrière infrarouge**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : `L=1.00 m` / `Lache le pendule`. Tu règles la **longueur** avec le potentiomètre (20 cm à 2 m).
2. **Action** : la boule coupe la barrière : l'Arduino note l'instant (`micros()`). La boule passe **deux fois par période** (aller et retour).
3. **Traitement** : la période est le temps entre un passage et celui d'**il y a 2 passages**. On moyenne les 5 dernières périodes, puis `g = 4π² × L ÷ T²`.
4. **Résultat** : `L=1.00m T=2.007s` / `g=9.80 m/s2 n=5`. Le Moniteur Série affiche aussi la période **théorique** pour comparer.

| Longueur L | Période T théorique |
|:--:|:--:|
| 25 cm | 1,00 s |
| 50 cm | 1,42 s |
| 1 m | 2,01 s |
| 2 m | 2,84 s |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Barrière infrarouge** (module d'évitement d'obstacle IR) | sortie numérique, LOW quand la boule passe |
| 1 | **Potentiomètre** | 10 kΩ : longueur du pendule |
| 1 | Bouton poussoir | remise à zéro (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | **Pendule** : fil fin (couture), boule lourde (écrou, bille de plomb, 20-100 g), potence | mesure **L** du **point d'attache au centre de la boule** |
| 1 | Mètre ruban, rapporteur | amplitude de lâcher inférieure à 15° |
| 1 | Breadboard + ~12 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Barrière IR** : **VCC → +**, **GND → −**, **OUT → D2**. Place-la **tout en bas** de la trajectoire, la boule la coupe en passant (ajuste la **vis du module** pour que OUT passe à LOW au passage de la boule, un réflecteur en papier alu peut aider).
3. **Potentiomètre** : patte gauche → **GND**, droite → **5V**, **curseur → A0**.
4. **Bouton** : une patte sur **D3**, l'autre au GND. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
5. **Règle L** avec le potentiomètre pour que l'écran affiche la **vraie longueur** du fil (mesurée au mètre).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Barrière IR | OUT | **D2** | LOW quand la boule passe |
| Barrière IR | VCC / GND | **5V** / **GND** | |
| Potentiomètre | Curseur | **A0** | longueur du fil (20 cm – 2 m) |
| Bouton RAZ | Patte 1 | **D3** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
            ╲ potence  ╱
              ╲  │  ╱
                 │ ← fil de longueur L (jusqu'au centre de la boule)
                ╱│╲
              ╱  │  ╲        amplitude < 15°
            ╱    │    ╲
           ●─────┼─────●
                 │
                 ●   ←── la boule passe ici : barrière IR (D2)
              ┌──┴──┐        2 passages par période T
              │ IR  │
              └─────┘

         T = 2π √(L / g)        g = 4π² L / T²
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Mesure L** : du point d'attache au **centre** de la boule. Règle le potentiomètre jusqu'à ce que l'écran affiche cette valeur.
3. Écarte la boule de **10°** seulement, lâche-la **sans la pousser**. Attends 5 périodes : `g` apparaît.
4. Change la longueur : le potentiomètre efface les mesures ; refais. Trace *T² = f(L)* : une **droite** de pente *4π² ÷ g* !

### 🧪 Pour l'animateur

```bash
make test-42
```

Les tests simulent un pendule de 25 cm à 1,50 m (la période théorique est calculée par la formule), les doubles déclenchements du faisceau, un changement de longueur en cours de mesure, un pendule qui s'arrête et même le **même pendule sur la Lune**. En vrai, les frottements amortissent le balancement et un grand angle allonge un peu la période : **plus l'amplitude est petite, mieux c'est**.

## 7. Pour aller plus loin (défis bonus)

1. **Isochronisme** : lâche le pendule à 5°, 10°, 20°, 40°. La période change-t-elle ? À partir de quel angle remarques-tu une différence ?
2. **La balançoire de la cour** : mesure le temps de 10 allers-retours (T = temps ÷ 10) sur une vraie balançoire. En déduis sa longueur *L = g T² ÷ 4π²*. Vérifie avec un mètre !
