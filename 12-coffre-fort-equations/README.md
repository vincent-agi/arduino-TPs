# 🔐 TP 12 — Le Coffre-Fort à Équations

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Maths%20(%C3%A9quations)%20%7C%20Technologie%20(servomoteur)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Pour ouvrir le coffre, résous 3 équations à la suite. Une erreur de calcul et tu es bloqué !**

---

## 1. Le Concept (l'effet « Waouh »)

Une boîte secrète (une vraie, en carton ou en bois !) est verrouillée par un servomoteur. L'écran affiche une énigme : `3x+5=20`. Tu tournes le **bouton rotatif** pour afficher la valeur de **x**, tu appuies sur **Valider**… et si c'est bon, passe à l'équation suivante. Trois bonnes réponses : le verrou **s'ouvre en tournant**. Trois erreurs : le coffre se **bloque pendant 10 secondes**. Les équations sont différentes à chaque partie !

## 2. Ce que l'on révise (le lien avec les cours)

- **Maths — Équations du 1er degré** : *x + b = c*, *a·x = c*, *a·x + b = c*. Isoler l'inconnue, opérations inverses, **vérifier** une solution en remplaçant x.
- **Maths — Programmation de la vérification** : l'Arduino ne « résout » pas, il **teste** : `a × x + b == c ?` — c'est exactement la vérification qu'on fait sur un cahier !
- **Maths — Proportionnalité** : transformer la position du potentiomètre (0 à 1023) en une valeur de 0 à 20 (produit en croix).
- **Physique — Électricité** : le **potentiomètre** est un **pont diviseur de tension** réglable : la tension en sortie varie de 0 V à 5 V.
- **Technologie — Servomoteur** : un moteur qui tourne à un **angle précis** (0° à 180°) grâce à un signal PWM. Utilisé dans les robots, les volets d'avion, les antivols…
- **Technologie — États et sécurité** : jeu, bravo, faux, ouvert, **bloqué** : une machine à états ; anti-rebond ; zone morte.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : le verrou est fermé (servo à 0°). L'écran affiche l'équation 1/3, par exemple `1/3  x+5=13`. Tourne le potentiomètre : `x = 8`, `x = 9`…
2. **Action** : tu appuies sur le bouton pour valider ta valeur de x.
3. **Traitement** : l'Arduino vérifie si `a × x + b` est égal à `c`.
4. **Résultat** :
   - **Bonne réponse** → « Bravo ! », puis l'équation suivante. Après la 3ᵉ : le servo tourne à **90°** (coffre ouvert) pendant 6 s, puis se referme et une nouvelle partie commence.
   - **Mauvaise réponse** → « Faux! Erreur 1/3 ». À la **3ᵉ erreur** : « COFFRE BLOQUE », compte à rebours de 10 s, puis tout recommence.

Les 3 équations sont de plus en plus difficiles : `x + b = c`, puis `a·x = c`, puis `a·x + b = c`.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Potentiomètre** | 10 kΩ, linéaire |
| 1 | Bouton poussoir | validation (`INPUT_PULLUP`, pas de résistance) |
| 1 | **Servomoteur SG90** | 3 fils : marron (GND), rouge (5 V), orange (signal) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~16 fils dupont | |
| 1 | Petite boîte en carton + bras de servo (le « verrou ») | à construire ! |

**Bibliothèques** : `LiquidCrystal I2C` (à installer) et `Servo` (déjà incluse dans l'IDE).

> ⚠️ **Alimentation du servo** : le SG90 consomme jusqu'à ~500 mA quand il force. Branché sur l'USB d'un ordinateur, ça passe en général. S'il y a des redémarrages, alimente-le par une pile 4×AA **dont le GND est relié au GND de l'Arduino**.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Potentiomètre** : patte de gauche → **GND**, patte de droite → **5V**, **patte du milieu (curseur) → A0**. (Inverser gauche et droite inverse juste le sens de rotation.)
3. **Bouton** : une patte sur **D2**, l'autre au **GND**.
4. **Servo SG90** : fil **marron → GND**, fil **rouge → 5V**, fil **orange → D9**.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
6. Ne branche **rien** sur **A1** : l'Arduino s'en sert pour tirer des nombres vraiment au hasard.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Potentiomètre | Patte 1 | **GND** | |
| Potentiomètre | Patte 2 (curseur) | **A0** | tension variable 0-5 V |
| Potentiomètre | Patte 3 | **5V** | |
| Bouton | Patte 1 | **D2** | patte 2 → GND (INPUT_PULLUP) |
| Servo SG90 | Fil orange (signal) | **D9** (PWM) | |
| Servo SG90 | Fil rouge | **5V** | |
| Servo SG90 | Fil marron | **GND** | |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
                   Arduino Uno
                ┌───────────────┐
   POTENTIOMÈTRE│          5V   ├──────────┬────────────┬──────── servo (rouge)
     ┌──────┐   │         GND   ├────┬─────┼────────────┼──────── servo (marron)
 GND─┤1     │   │               │    │     │            │
 A0 ◄┤2  ◄──┼───┤ A0            │    │     │         ┌──┴──┐
 5V ─┤3     │   │               │    │     │         │ LCD │
     └──────┘   │          D2   ├────┼─[BOUTON]──┐    │ I2C │
                │          D9~  ├────┼─────────────────── servo (orange)
                │        A4/A5  ├────┼────────────┴──── SDA/SCL
                └───────────────┘    │
                                     └── GND commun (rail −)
```

## 6. Installation & Lancement

1. Installe la bibliothèque **LiquidCrystal I2C** ; `Servo` est déjà là.
2. Ouvre `src/main.ino` dans l'**IDE Arduino**, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
3. Fixe le bras du servo sur l'axe, **à 0°** (verrou fermé), puis à 90° le verrou doit libérer le couvercle. Ajuste `ANGLE_FERME` / `ANGLE_OUVERT` si besoin.
4. Résous les équations avec le potentiomètre et le bouton. Le **Moniteur Série** (9600 bauds) affiche les équations pour l'animateur.

### 🧪 Pour l'animateur

```bash
make test-12
```

Les tests simulent le potentiomètre et le bouton, vérifient que **toutes** les équations tirées ont exactement une solution entière entre 0 et 20, le blocage après 3 erreurs, et l'ouverture du servo à 90°.

## 7. Pour aller plus loin (défis bonus)

1. **Équation plus difficile** : ajoute un niveau 4 du type `a·x + b = c·x + d` (x des deux côtés). Quelle condition sur a, c, b, d garantit une solution entière ?
2. **Code secret changeant** : ajoute un 4ᵉ « mot de passe » : au lieu de 3 équations, le coffre demande de résoudre une équation dont la solution est le **code d'un cadenas** que tu as choisi. Ou ajoute un chronomètre de 20 s par équation !
