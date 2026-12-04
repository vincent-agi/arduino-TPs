# 🌳 TP 33 — La Hauteur d'un Arbre (clinomètre)

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Maths%20(trigonom%C3%A9trie)%20%7C%20Physique%20(pesanteur)%20%7C%20SVT-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Comment mesurer un arbre de 12 mètres sans y grimper ? Avec un angle, une distance et la trigonométrie !**

---

## 1. Le Concept (l'effet « Waouh »)

Tu tiens ton appareil à hauteur des yeux. **Étape 1** : tu vises le **tronc** bien à l'horizontale : le capteur à ultrasons mesure la **distance** (par exemple 3,8 m). **Étape 2** : tu **vises le sommet** de l'arbre : l'accéléromètre mesure l'**angle** (70°). L'Arduino calcule *hauteur = d × tan(angle) + hauteur des yeux*… **11,9 m** ! Vérifie avec un décamètre sur un arbre bas, tu seras bluffé.

## 2. Ce que l'on révise (le lien avec les cours)

- **Maths — Trigonométrie (4ᵉ-3ᵉ)** : dans un triangle rectangle, **tan(α) = côté opposé ÷ côté adjacent**. Ici : *côté opposé = hauteur au-dessus des yeux*, *côté adjacent = distance à l'arbre*.
- **Maths — Théorème de Pythagore en 3D** : la norme de l'accélération *√(x² + y² + z²)* sert à normaliser (voir TP 10).
- **Physique — Pesanteur** : au repos, l'accéléromètre mesure **g**, orienté vers le bas. En inclinant l'appareil, la composante sur l'axe de visée vaut **sin(α)** : *α = arcsin(a ÷ norme)* — un **clinomètre** !
- **Physique — Ultrasons** : *d = vitesse du son × temps ÷ 2*.
- **SVT — Écologie, forêt** : mesurer la croissance d'un arbre au fil des années, comparer des espèces (chêne, hêtre, pin…).
- **Techno — Capteurs combinés, moyenne de 10 mesures, validation des étapes**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : écran `1) Vise le tronc` avec l'angle et la distance **en direct**.
2. **Action** : à l'horizontale (± 5°), tu appuies : l'Arduino moyenne 10 mesures de distance (de 30 cm à 4 m). Sinon : message « Vise l'horizont. » ou « Hors de portée ».
3. **Traitement** : `2) Vise le haut` : tu inclines l'appareil vers le sommet (entre 5° et 85°) et tu appuies : angle moyenné sur 10 mesures. `hauteur = d × tan(α) + hauteur des yeux`.
4. **Résultat** : `Hauteur:11.9 m` / `d=3.8m a=70deg`. Le Moniteur Série détaille le calcul. Un appui recommence.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **MPU-6050** (module GY-521) | accéléromètre : angle de visée |
| 1 | Capteur à ultrasons **HC-SR04** | distance à l'arbre |
| 1 | Bouton poussoir | validation (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Planche / carton rigide + élastiques | **fixe MPU et HC-SR04 ensemble**, face avant dans le même sens |
| 1 | Pile 9 V + clip (facultatif) | pour travailler sans ordinateur, dehors |
| 1 | Décamètre | mesurer la **hauteur des yeux** et valider |

**Bibliothèque à installer** : `LiquidCrystal I2C`. Le MPU-6050 se lit avec `Wire` seul.

> ⚠️ **Sécurité** : en forêt, n'avance pas en regardant l'écran. Ne vise jamais une personne avec l'appareil sans l'avertir. Un arbre trop haut ou dans un fourré sera difficile à viser.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **MPU-6050** : **VCC → +**, **GND → −**, **SDA → A4**, **SCL → A5**. Fixe-le sur la planche avec l'axe **X du module dirigé vers l'avant** (flèche « X » sur la carte). Si l'angle monte quand tu baisses l'appareil, retourne le module de 180°.
3. **HC-SR04** : VCC → +, GND → −, **TRIG → D9**, **ECHO → D10**. Les deux « yeux » regardent **dans la même direction que l'axe X du MPU**.
4. **Bouton** : une patte sur **D2**, l'autre au **GND**.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5** (en parallèle avec le MPU : c'est le même bus I2C).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| MPU-6050 | VCC / GND | **5V** / **GND** | |
| MPU-6050 | SDA / SCL | **A4** / **A5** | partagés avec le LCD (adresses différentes) |
| HC-SR04 | VCC / GND | **5V** / **GND** | |
| HC-SR04 | TRIG | **D9** | |
| HC-SR04 | ECHO | **D10** | |
| Bouton | Patte 1 | **D2** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
                          ● sommet
                         ╱│
                        ╱ │
                       ╱  │  h = d × tan(α)
                      ╱ α │
           yeux ─────────────  ← vise le tronc à l'horizontale (distance d)
           1,5 m ┃          ┃ tronc
         ────────┸──────────┸────  sol
                  ◄── d ───►

       Appareil :   [MPU-6050]──[HC-SR04]  (même direction : l'axe X vers l'avant)
       hauteur de l'arbre = d × tan(α) + hauteur des yeux
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. Mesure ta **hauteur des yeux** (ou celle de l'appareil tenu à la main) et modifie `HAUTEUR_YEUX_M`.
3. Place-toi à **2 à 4 m** de l'arbre. Vise le **tronc**, appareil horizontal (l'écran affiche un angle proche de 0°), appuie.
4. Lève l'appareil vers le **sommet**, appuie. Lis la hauteur.
5. **Vérifie** : mesure un petit arbre ou un poteau (3 m) avec un décamètre pour juger la précision.

### 🧪 Pour l'animateur

```bash
make test-33
```

Les tests simulent le MPU-6050 (angles de 0° à 88°) et le HC-SR04 : validation de la visée horizontale, distance hors portée, sommet mal visé, calcul de la hauteur de 3 arbres et MPU débranché. En vrai, une erreur d'angle de 1° sur un arbre de 10 m fait **~ 25 cm** d'écart.

## 7. Pour aller plus loin (défis bonus)

1. **Plus loin, plus précis ?** Si l'arbre est à 10 m (trop loin pour le HC-SR04), mesure la distance au décamètre et saisis-la en dur dans le code. Compare avec la mesure à 3 m : l'angle est-il plus facile à viser ?
2. **La hauteur du collège** : mesure le bâtiment, le gymnase, le mât du drapeau. Établis un **classement** et vérifie avec le plan du collège.
