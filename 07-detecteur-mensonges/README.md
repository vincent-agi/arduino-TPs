# 🕵️ TP 07 — Le Détecteur de Mensonges (ou presque !)

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(stress)%20%7C%20Physique%20(conductivit%C3%A9)%20%7C%20Maths-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Mesure le stress… avec la sueur de tes doigts !**

---

## 1. Le Concept (l'effet « Waouh »)

Pose deux doigts sur les électrodes, respire, **reste calme 5 secondes**. Puis un camarade te pose une question gênante (« As-tu mangé ton goûter avant la récré ? »). Si ton stress monte, tes doigts transpirent un peu plus, et la LED passe du vert à l'orange puis au **rouge avec un buzzer** ! 🚨

> ⚠️ **Honnêteté scientifique** : un vrai détecteur de mensonges n'existe pas ! Ce montage détecte une **émotion** (stress, surprise, fou rire, chaleur…), pas la vérité. On peut très bien stresser en disant la vérité, ou rester calme en mentant. À toi d'expliquer pourquoi les « détecteurs de mensonges » sont très contestés scientifiquement !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Stress et système nerveux** : face au stress, le système nerveux déclenche la **transpiration** (surtout les paumes et le bout des doigts), le cœur s'accélère.
- **Physique-Chimie — Conductivité** : l'eau pure conduit mal, mais la **sueur contient des sels** (ions) : elle conduit bien mieux. Plus de sueur = **résistance plus basse**.
- **Physique-Chimie — Électricité** : **loi d'Ohm** (*U = R × I*), **pont diviseur de tension** (*Vmesurée = V × Rpeau ÷ (Rréf + Rpeau)*).
- **Maths — Fonctions inverses et proportionnalité** : la **conductance** *G = 1 ÷ R* (en microsiemens). Un **rapport** de 1,4 = « +40 % ».
- **Maths — Statistiques** : la moyenne (calibration), la moyenne glissante sur 10 mesures (lissage).
- **Techno — Capteurs, étalonnage, seuils, gestion d'erreurs** (pas de doigts, court-circuit).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino attend que tu poses les doigts. Pendant **5 s**, il mesure ton état « calme » (la calibration). Aucune LED : pas de verdict !
2. **Action** : 10 fois par seconde, il lit la tension du pont diviseur (5 lectures moyennées).
3. **Traitement** : tension → résistance de la peau → **conductance** (µS) → moyenne des 10 dernières mesures → comparaison avec ton état calme.
4. **Résultat** :

| Conductance par rapport au calme | Niveau | LED | Buzzer |
|---|---|---|---|
| moins de +15 % | Calme | 🟢 verte | silence |
| +15 % à +40 % | Un peu stressé | 🟠 orange | silence |
| +40 % et plus | Très stressé | 🔴 rouge | bips |
| pas de doigts | — | tout éteint | silence |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | Résistance **100 kΩ** (marron-noir-jaune) | résistance de référence du pont diviseur |
| 2 | Électrodes | 2 bandes de papier alu collées sur du carton, ou 2 pinces crocodile sur des pièces métalliques |
| 1 | LED verte, 1 LED orange (ou jaune), 1 LED rouge | |
| 3 | Résistances | **220 Ω** |
| 1 | Buzzer | actif ou passif |
| 1 | Breadboard + ~12 fils | |

**Bibliothèques : aucune.**

> 🔒 **Sécurité** : le montage ne travaille qu'avec le 5 V de l'Arduino (courant inférieur à 0,1 mA dans les doigts, imperceptible). **N'utilise jamais** de pile 9 V, de prise secteur ou d'autre source avec ce capteur.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+). **GND** → rail bleu (−).
2. **Pont diviseur** : la résistance **100 kΩ** relie le **5V** à un point commun (colonne X de la breadboard). Ce point X est relié à la broche **A0** **et** à l'électrode 1. L'électrode 2 est reliée au **GND**. Tes doigts, posés sur les deux électrodes, forment la 2ᵉ résistance du pont.
3. **LED** : **anode (patte longue)** → résistance 220 Ω → broche Arduino ; **cathode (patte courte)** → rail GND.
4. **Buzzer** : patte **+** → **D8** ; autre patte → GND.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Résistance 100 kΩ | Patte 1 | **5V** | haut du pont |
| Résistance 100 kΩ | Patte 2 (point X) | **A0** | + électrode 1 |
| Électrode 1 | — | **A0** (point X) | |
| Électrode 2 | — | **GND** | |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED orange + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |
| Buzzer | Patte + | **D8** | patte − → GND |

### Schéma ASCII

```text
   5V ──[ 100 kΩ ]──┬───────── A0 (Arduino)
                    │
               ┌────┴────┐        PONT DIVISEUR
               │Électrode│        Vmesurée = 5 V x Rpeau / (100 kΩ + Rpeau)
               │    1    │
               └────┬────┘
                    │  ← tes deux doigts = Rpeau
               ┌────┴────┐
               │Électrode│
               │    2    │
               └────┬────┘
                    │
   GND ─────────────┘

   D4 ──[220Ω]──►|── GND   (verte)
   D5 ──[220Ω]──►|── GND   (orange)
   D6 ──[220Ω]──►|── GND   (rouge)
   D8 ──── (+) BUZZER (−) ── GND
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Ouvre le **Moniteur Série** (9600 bauds) : tu y vois la résistance de ta peau et la conductance.
3. Pose **deux doigts d'une même main** (index + majeur) sur les électrodes, sans trop appuyer, et reste détendu pendant 5 s.
4. Pose une question surprenante ou fais un calcul mental difficile… et regarde les LED !

### 🧪 Pour l'animateur

```bash
make test-07
```

Si la LED reste verte quoi qu'il arrive : essaie de mouiller légèrement les doigts, ou change la résistance de référence (`RESISTANCE_REFERENCE_OHMS`) pour mieux coller à la peau de la personne.

## 7. Pour aller plus loin (défis bonus)

1. **Courbe de stress** : ouvre *Outils → Traceur Série* et affiche seulement `derniereConductance` (retire les autres textes). Compare ta courbe pendant : un calcul mental, un fou rire, un silence. Quand ça monte le plus ?
2. **Test de « vérité »** : fais un test à l'aveugle avec 10 questions (5 vraies, 5 fausses). L'Arduino devine-t-il mieux qu'un tirage à pile ou face ? Compte les bonnes réponses et calcule le pourcentage.
