# ⚡ TP 06 — Le Jeu de Réflexe Rapide

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(syst%C3%A8me%20nerveux)%20%7C%20Maths%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Qui a les réflexes les plus rapides de la classe ? Duel au feu vert !**

---

## 1. Le Concept (l'effet « Waouh »)

Deux joueurs, chacun son bouton. **Jaune** : prêts. **Rouge** : ne bougez plus, le suspense dure entre 2 et 5 secondes (c'est l'Arduino qui décide au hasard !). **Vert : GO !** Le plus rapide gagne… mais attention, appuyer trop tôt, c'est le **faux départ**. L'Arduino chronomètre ton temps de réaction à la milliseconde près et garde le record.

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Système nerveux** : le trajet **œil → nerf → cerveau → nerf → muscle**. Voir le vert, décider, bouger le doigt : c'est le **temps de réaction** (≈ 200 à 250 ms). Ce n'est pas un *réflexe* (qui court-circuite le cerveau, ≈ 30 ms) mais une **réaction volontaire**.
- **SVT — Influx nerveux** : il voyage à ~100 m/s dans les nerfs rapides. Calcule : pour 1,5 m de nerf, combien de temps ? (réponse : ~15 ms, donc le reste du temps, c'est le cerveau qui « réfléchit »).
- **Maths — Statistiques** : moyenne, **minimum** (le record), comparaison de séries, aléatoire.
- **Maths — Unités** : millisecondes ↔ secondes.
- **Technologie — Machine à états** : un programme qui passe de « prêt » à « attente », « GO » puis « résultat ». Anti-rebond, **INPUT_PULLUP**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : LED **jaune** allumée. N'importe quel joueur appuie pour lancer la manche.
2. **Action** : LED **rouge**. L'Arduino tire au hasard un délai entre 2 et 5 s. Si un joueur appuie avant la fin → **faux départ**, son adversaire gagne.
3. **Traitement** : LED **verte** : le chrono démarre. Le premier bouton enfoncé arrête le chrono (`temps = maintenant − début du vert`). Si personne n'appuie en 3 s, la manche est annulée.
4. **Résultat** : la LED verte clignote **1 fois si le joueur 1 gagne, 2 fois si c'est le joueur 2** (3 clignotements rouges = faux départ). Le Moniteur Série affiche le temps, l'appréciation (« Excellent réflexe »…), les scores et le record.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | LED rouge, 1 LED jaune, 1 LED verte | 5 mm |
| 3 | Résistances | **220 Ω** |
| 2 | Boutons poussoirs | un par joueur (gros boutons = plus fun !) |
| 1 | Breadboard + ~10 fils dupont | |

**Bibliothèques : aucune.** Pas de résistance pull-down : on utilise la résistance **interne** de l'Arduino (`INPUT_PULLUP`).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **GND** Arduino → rail bleu (−) de la breadboard.
2. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche Arduino ; **cathode (patte courte, −)** → rail GND.
3. **Boutons** : une patte sur la broche Arduino (**D2** ou **D3**), l'autre patte sur le **GND**. Pas de 5 V ici ! Au repos la broche lit HIGH (tirée par la résistance interne), quand on appuie elle est reliée au GND et lit **LOW**. Le logiciel gère cette inversion.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Bouton joueur 1 | Patte 1 | **D2** | Patte 2 → GND (INPUT_PULLUP) |
| Bouton joueur 2 | Patte 1 | **D3** | Patte 2 → GND (INPUT_PULLUP) |
| LED rouge + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED jaune + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |
| LED verte + 220 Ω | Anode (via résistance) | **D7** | cathode → GND |

### Schéma ASCII

```text
          Arduino Uno
       ┌───────────────┐
       │           D2  ├──────[ BOUTON J1 ]────┐
       │           D3  ├──────[ BOUTON J2 ]────┤
       │               │                       │
       │           D5  ├──[220Ω]──►|── rouge ──┤
       │           D6  ├──[220Ω]──►|── jaune ──┤
       │           D7  ├──[220Ω]──►|── verte ──┤
       │          GND  ├───────────────────────┴── rail GND (−)
       └───────────────┘

   ►| = LED : anode (+, longue) côté résistance, cathode (−, courte) côté GND
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**.
2. **Outils → Type de carte → Arduino Uno**, choisis le **Port**, puis **Téléverser**.
3. Ouvre le **Moniteur Série** (9600 bauds) pour suivre les temps et les scores.
4. Un joueur appuie sur son bouton : la manche commence !

### 🧪 Pour l'animateur

```bash
make test-06
```

Idée d'atelier : chaque élève joue 5 manches et note ses temps. On calcule la **moyenne** et on trace un petit histogramme de la classe.

## 7. Pour aller plus loin (défis bonus)

1. **Le test de la fatigue** : joue 10 manches d'affilée. Ton temps moyen augmente-t-il ? Compare avec un camarade qui a bu un verre d'eau / fait 10 sauts avant.
2. **Réflexe et distraction** : ajoute un buzzer qui sonne en même temps que le vert. Réagit-on plus vite à un **son** ou à une **lumière** ? Fais des statistiques sur 20 essais.
