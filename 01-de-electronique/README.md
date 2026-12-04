# 🎲 TP 01 — Le Dé Électronique

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Maths%20%7C%20Probabilit%C3%A9s%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Fini les dés qui roulent sous le canapé !** Tu construis ton propre dé… et il tient les comptes tout seul.

---

## 1. Le Concept (l'effet « Waouh »)

Tu appuies sur un bouton : les LED s'agitent comme un vrai dé qui roule, ralentissent… puis s'arrêtent sur un résultat de 1 à 6 (**3 LED allumées = tu as fait 3**).
Mais ce dé a un super-pouvoir : il **note chaque lancer** et te dit, sur l'ordinateur, combien de fois chaque face est sortie. Après 100 lancers, est-ce que le 6 sort vraiment 1 fois sur 6 ? À toi de vérifier !

## 2. Ce que l'on révise (le lien avec les cours)

- **Maths — Probabilités** : équiprobabilité (chaque face a 1 chance sur 6, soit ≈ 16,67 %), probabilité d'un événement, expérience aléatoire.
- **Maths — Statistiques** : effectif, **fréquence** = effectif ÷ total × 100, et **loi des grands nombres** (plus on lance, plus la fréquence se rapproche de la probabilité).
- **Physique-Chimie — Électricité** : un circuit en série, le sens du courant dans une LED, la **loi d'Ohm** *U = R × I* pour choisir la résistance (voir plus bas).
- **Technologie — Algorithmique** : variables, tableau, boucle `for`, condition `if / else`, **états** du système (attente / roulement), entrée (bouton) et sortie (LED).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : toutes les LED sont éteintes. L'Arduino surveille le bouton sans jamais s'endormir (pas de `delay()`).
2. **Action** : tu appuies → pendant **1,5 seconde**, un nombre au hasard s'affiche toutes les 0,1 s : le dé « roule ».
3. **Traitement** : l'Arduino tire le **vrai** résultat avec `random(1, 7)` (de 1 à 6), l'ajoute à ses statistiques et calcule les fréquences.
4. **Résultat** : N LED restent allumées. Le Moniteur Série affiche le numéro du tirage et le tableau des fréquences. Le dé est prêt pour un nouveau lancer.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Breadboard (plaque d'essai) | |
| 6 | LED (rouges, ou 3 rouges + 3 vertes) | 5 mm |
| 6 | Résistances | **220 Ω** (rouge-rouge-marron) |
| 1 | Bouton poussoir | 4 pattes |
| 1 | Résistance **pull-down** | **10 kΩ** (marron-noir-orange) |
| ~12 | Fils de connexion (dupont mâle-mâle) | |

**Bibliothèques : aucune.** Le code utilise uniquement les fonctions de base d'Arduino.

> 💡 **Pourquoi 220 Ω ?** Une LED rouge « consomme » environ 2 V. Il reste donc 5 − 2 = 3 V aux bornes de la résistance.
> Loi d'Ohm : *I = U ÷ R = 3 ÷ 220 ≈ 0,014 A = 14 mA* → assez pour bien briller, assez peu pour ne pas griller la LED (max ≈ 20 mA). Sans résistance : la LED claque ! 💥

## 5. Schéma de Câblage (le circuit)

### Règles de placement sur la breadboard

1. **Alimentation** : relie le **GND** de l'Arduino au rail bleu (−) de la breadboard. On n'utilise pas le 5 V pour les LED : c'est la broche numérique qui les alimente.
2. **LED** : chaque LED a un sens ! La **patte longue = anode (+)** va vers la résistance puis la broche Arduino. La **patte courte = cathode (−)** va vers le rail GND.
3. **Résistance de la LED** : en série entre la broche Arduino et l'anode.
4. **Bouton + pull-down** : une patte du bouton va au **5 V**, l'autre patte va à la **broche 8**. La résistance **10 kΩ** relie cette même patte (côté broche 8) au **GND**. Ainsi, bouton relâché, la broche lit 0 V (LOW) ; bouton appuyé, elle lit 5 V (HIGH). Sans cette résistance, la broche « flotterait » et capterait n'importe quoi.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| LED 1 + R 220 Ω | Anode (via résistance) | **D2** | Cathode → GND |
| LED 2 + R 220 Ω | Anode (via résistance) | **D3** | Cathode → GND |
| LED 3 + R 220 Ω | Anode (via résistance) | **D4** | Cathode → GND |
| LED 4 + R 220 Ω | Anode (via résistance) | **D5** | Cathode → GND |
| LED 5 + R 220 Ω | Anode (via résistance) | **D6** | Cathode → GND |
| LED 6 + R 220 Ω | Anode (via résistance) | **D7** | Cathode → GND |
| Bouton | Patte 1 | **5V** | Alimentation |
| Bouton | Patte 2 | **D8** | Lecture de l'état |
| Résistance 10 kΩ | Une patte sur la patte 2 du bouton | **GND** | Pull-down |
| Rail (−) breadboard | — | **GND** | Commun à toutes les cathodes |

### Schéma ASCII

```text
                    Arduino Uno
                 ┌────────────────┐
   D2 ───────────┤ D2          5V ├────────────┐
   D3 ───────────┤ D3             │            │
   D4 ───────────┤ D4             │         ┌──┴──┐
   D5 ───────────┤ D5             │         │ BTN │  (bouton)
   D6 ───────────┤ D6             │         └──┬──┘
   D7 ───────────┤ D7             │            │
   D8 ───────────┤ D8            ─┼────────────┤
                 │               GND├──┐       │
                 └────────────────┘   │      ┌┴┐
                                      │      │ │ 10 kΩ (pull-down)
                                      │      └┬┘
                                      │       │
   ═══════════ Rail GND (−) ══════════╧═══════╧════════════

   Pour CHAQUE LED (exemple LED 1 sur D2) :

   D2 ──[ 220 Ω ]──►|── GND
                    ▲  ▲
               anode   cathode
             (+, longue) (−, courte)

   Le bouton : 5V ──[BTN]──┬── D8
                           └──[10 kΩ]── GND
```

## 6. Installation & Lancement

1. Installe l'**IDE Arduino** (https://www.arduino.cc/en/software) et branche l'Uno en USB.
2. Ouvre `src/main.ino` (l'IDE te propose de le placer dans un dossier `main` : accepte).
3. Menu **Outils → Type de carte → Arduino Uno**, puis **Outils → Port** : choisis le port de l'Arduino.
4. Clique sur **Téléverser** (flèche →).
5. Ouvre le **Moniteur Série** (`Ctrl+Maj+M`, vitesse **9600 bauds**) pour voir les statistiques.
6. Appuie sur le bouton : lance le dé !

### 🧪 Pour l'animateur : tester le code sans carte

Le code est vérifié par des tests automatiques (faux Arduino sur ordinateur) :

```bash
make test-01     # depuis la racine du dépôt
```

## 7. Pour aller plus loin (défis bonus)

1. **Le dé truqué !** 😈 Modifie `tirerFace()` pour que le 6 sorte deux fois plus souvent. Compare tes fréquences avec celles d'un dé honnête : peux-tu t'en apercevoir après 20 lancers ? Après 200 ?
2. **Deux dés** : ajoute un 2ᵉ jeu de LED (ou affiche la somme dans le Moniteur Série). Quelle somme sort le plus souvent ? Calcule la probabilité de faire 7 (6 cas sur 36) et vérifie avec ton Arduino.
