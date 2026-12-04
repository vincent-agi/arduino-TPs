# 🍌 TP 14 — Le Piano Banane

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(conductivit%C3%A9%2C%20son)%20%7C%20Maths%20(puissances)%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Joue de la musique en touchant des bananes, des citrons et des tomates !**

---

## 1. Le Concept (l'effet « Waouh »)

Branche des **fruits** sur l'Arduino, prends dans une main un fil relié à la « terre », et **touche un fruit** de l'autre main : **Do ! Ré ! Mi !** Le fruit devient une touche de piano. Ton corps et le fruit forment un circuit : l'électricité passe (très, très peu !) et l'Arduino le sent. Essaie avec des fruits différents : tous ne conduisent pas pareil !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Conducteurs et isolants** : les fruits et les légumes contiennent de l'eau avec des **sels dissous** (ions) : ils **conduisent** un peu l'électricité. Le corps humain aussi ! Un fruit sec ou une pomme de terre cuite ne conduisent pas pareil.
- **Physique — Circuit électrique** : un circuit doit être **fermé** pour que le courant passe : *5 V → résistance 1 MΩ → fruit → toi → GND*.
- **Physique — Loi d'Ohm** : *U = R × I*. Avec 1 MΩ = 1 000 000 Ω, le courant est inférieur à 0,005 mA : **sans danger**.
- **Physique — Le son** : la **fréquence** (en hertz) fait la **hauteur** de la note. Plus c'est aigu, plus la fréquence est grande. Le LA = 440 Hz.
- **Maths — Puissances et suites géométriques** : monter d'un demi-ton = multiplier par 2^(1/12) ≈ 1,0595. Une octave (12 demi-tons) = multiplier par 2.
- **Maths — Arrondis** et rapports.
- **Techno — Capteur tactile, calibration, hystérésis (2 seuils), entrée analogique**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : pendant **1 seconde**, l'Arduino mesure la valeur « normale » de chaque fruit (non touché). Ne touche rien !
2. **Action** : toutes les 20 ms, il lit les 6 entrées analogiques. Fruit non touché : la valeur est proche de **1023** (tirée vers 5 V par la résistance 1 MΩ). Fruit touché (avec la main sur la « terre ») : le courant s'échappe vers le GND et la valeur **chute**.
3. **Traitement** : une chute de plus de 150 = « touché ». On ne relâche qu'après être remonté (2 seuils différents : l'**hystérésis**, pour éviter que la note ne grésille). Si plusieurs fruits sont touchés, la **dernière touche posée** sonne (un buzzer ne joue qu'une note à la fois).
4. **Résultat** : le buzzer joue la note : `fréquence = 440 × 2^(demi-tons ÷ 12)`.

| Fruit | Note | Écart avec le La | Fréquence |
|:--:|:--:|:--:|:--:|
| 1 | Do | −9 demi-tons | 262 Hz |
| 2 | Ré | −7 | 294 Hz |
| 3 | Mi | −5 | 330 Hz |
| 4 | Fa | −4 | 349 Hz |
| 5 | Sol | −2 | 392 Hz |
| 6 | La | 0 | 440 Hz |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 6 | Résistances | **1 MΩ** (marron-noir-vert) |
| 1 | Buzzer **passif** | pour jouer des notes différentes |
| 6 | Fruits ou légumes | bananes, citrons, tomates, kiwis, concombres... |
| 6 | Fils avec **pinces crocodile** (ou fils + clous/punaises métalliques) | pour piquer les fruits |
| 1 | Fil de « terre » (pince crocodile + papier alu à tenir en main) | relié au **GND** |
| 1 | Breadboard + fils dupont | |

**Bibliothèques : aucune** (seulement `math.h`, fournie avec l'IDE).

> 🍌 **Astuce** : planter un **clou en acier galvanisé** (ou une pièce) dans le fruit et pincer le fil dessus donne un meilleur contact qu'une pince seule sur la peau.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Pour chaque fruit** : une résistance **1 MΩ** relie le **5V** à une colonne de la breadboard ; la **même colonne** va d'un côté à l'**entrée analogique** (A0…A5) et de l'autre au **fruit** (via fil crocodile et clou).
3. **Fil de terre** : relie le **GND** à une pince crocodile fixée à un morceau de **papier alu** que tu tiens dans la main.
4. **Buzzer passif** : patte **+** → **D8**, patte **−** → **GND**.
5. **Ne touche jamais** les broches de l'Arduino ou les pattes métalliques en même temps que le fruit : seul le fruit et le papier alu sont dans tes mains.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Fruit 1 (Do) + R 1 MΩ | point commun (fruit / résistance) | **A0** | autre patte de R → 5V |
| Fruit 2 (Ré) + R 1 MΩ | point commun | **A1** | autre patte de R → 5V |
| Fruit 3 (Mi) + R 1 MΩ | point commun | **A2** | autre patte de R → 5V |
| Fruit 4 (Fa) + R 1 MΩ | point commun | **A3** | autre patte de R → 5V |
| Fruit 5 (Sol) + R 1 MΩ | point commun | **A4** | autre patte de R → 5V |
| Fruit 6 (La) + R 1 MΩ | point commun | **A5** | autre patte de R → 5V |
| Buzzer passif | Patte + | **D8** | patte − → GND |
| Fil de terre (papier alu en main) | — | **GND** | |

### Schéma ASCII

```text
   Pour CHAQUE fruit (exemple : fruit 1 sur A0) :

        5V ──[ 1 MΩ ]──┬────────► A0
                       │
                    ╭──┴──╮
                    │ 🍌  │ clou + pince crocodile
                    ╰─────╯
                       ▲
                  tu touches le fruit

   Ta main : tient le papier alu relié au GND

        GND ───[ fil ]─── [papier alu] ← dans l'autre main

   Fruit touché :  5V → 1 MΩ → fruit → ton corps → papier alu → GND
                   le courant s'échappe : la tension en A0 CHUTE !

   Le buzzer :   D8 ──── (+) BUZZER (−) ──── GND
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Ouvre le **Moniteur Série** (9600 bauds). Ne touche rien pendant 1 seconde (« Pret ! »).
3. **Tiens le papier alu** dans une main, touche un fruit avec un doigt de l'autre main : la note sonne.
4. **Si rien ne se passe** : mouille légèrement le bout du doigt, enfonce davantage le clou, vérifie que le papier alu touche bien ta main et le GND.
5. Teste différents fruits et légumes : lequel marche le mieux ? Pourquoi ? (Le jus, l'acidité, la peau…)

### 🧪 Pour l'animateur

```bash
make test-14
```

Les tests simulent des doigts qui touchent les fruits (chute de tension), l'hystérésis, la dérive lente (humidité de l'air) et le calcul des fréquences de la gamme.

## 7. Pour aller plus loin (défis bonus)

1. **Le fruit mystère** : touche chaque fruit et note la **valeur** lue sur le Moniteur Série (ajoute un `Serial.println(dernierBrut[i])`). Classe les fruits du **meilleur au moins bon conducteur**. Corrèle avec leur acidité (le citron !).
2. **Joue une mélodie** : fais-toi un tableau de notes et programme « Au clair de la lune » qui rejoue la mélodie si tu touches tous les fruits dans le bon ordre. Ou passe à **12 touches** (une octave entière) en ajoutant un multiplexeur.
