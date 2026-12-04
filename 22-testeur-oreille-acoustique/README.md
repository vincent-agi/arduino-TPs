# 👂 TP 22 — Le Testeur d'Oreille Acoustique

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(son%2C%20fr%C3%A9quence)%20%7C%20SVT%20(audition)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Jusqu'à quelle fréquence entends-tu ? Compare avec tes camarades… et avec ton prof !**

---

## 1. Le Concept (l'effet « Waouh »)

Tourne un bouton : le son monte du grave vers l'**aigu**, de 31 Hz à **20 000 Hz**. À un moment, **tu n'entends plus rien**… mais ton voisin, lui, entend encore ! Appuie sur le bouton pour enregistrer ta **limite d'audition**. Plus on vieillit, plus les aigus disparaissent (c'est la **presbyacousie**). L'écran affiche aussi la **période** du son : *T = 1 ÷ f*. À 1 000 Hz, la vibration se répète 1 000 fois par seconde, toutes les 1 milliseconde !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Le son** : le son est une **vibration** de l'air. La **fréquence** *f* (en **hertz**, Hz) est le nombre de vibrations par seconde. Grave = basse fréquence, aigu = haute fréquence.
- **Physique — Fréquence et période** : *T = 1 ÷ f*. T s'exprime en secondes (ou ms, µs). **Exemple** : 440 Hz (le La) → T = 2,27 ms.
- **Physique — Domaine audible** : l'humain entend de **20 Hz à 20 000 Hz**. Au-dessous : **infrasons** (éléphants, séismes). Au-dessus : **ultrasons** (chauves-souris, chiens, sonars).
- **SVT — L'oreille et l'audition** : tympan, osselets, cochlée, **cellules ciliées**. Les aigus s'usent en premier avec l'**âge** et le **bruit**. Prévention : casque à volume modéré, bouchons de protection en concert.
- **Maths — Fonctions inverses et puissances** : *T = 1/f* ; **échelle logarithmique** *f = fmin × (fmax/fmin)^position* : chaque octave (× 2) occupe la même place sur le bouton.
- **Techno — Buzzer passif vs actif**, conversion analogique/numérique, zone morte, `tone()`.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'écran affiche la fréquence et sa catégorie (*Grave*, *Medium*, *Aigu*). Le buzzer joue la fréquence du potentiomètre.
2. **Action** : tu tournes le potentiomètre. L'Arduino lit sa position toutes les 20 ms (moyenne de 8 lectures, zone morte pour éviter les tremblements).
3. **Traitement** : position → **fréquence en échelle logarithmique** ; fréquence → **période** `T = 1 000 000 ÷ f` (en µs).
4. **Résultat** : `tone()` joue la fréquence ; l'écran affiche `f` et `T`. Un appui sur le bouton enregistre ta **limite** (« Limite : 16 000 Hz ») et donne une appréciation dans le Moniteur Série. Si tu ne touches plus à rien pendant **10 secondes**, le son s'arrête pour **ménager tes oreilles** ; il reprend quand tu tournes le bouton.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Potentiomètre** | 10 kΩ, linéaire |
| 1 | Buzzer **PASSIF** (sans électronique interne) | ⚠️ **pas un buzzer actif** : il ne ferait qu'un seul son |
| 1 | Bouton poussoir | enregistrement de la limite (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~12 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

> 🔎 **Comment reconnaître un buzzer passif ?** Il est vendu « nu » (on voit un disque ou une carte verte à l'arrière) ; branché sur 5 V directement, il fait seulement « clic ». Un buzzer **actif** fait un « bip » dès qu'on le branche.
> ⚠️ **Limites techniques** : `tone()` ne descend pas sous **31 Hz** sur l'Uno (limite du matériel), et un buzzer piézo est très faible sous 300 Hz et au-dessus de 10 kHz : le volume diminue, ce n'est pas ton oreille ! Compare plusieurs élèves **avec le même buzzer**.
> 🔒 **Sécurité** : ne colle jamais le buzzer à l'oreille. Volume faible, séances courtes.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Potentiomètre** : patte de gauche → **GND**, patte de droite → **5V**, **patte du milieu (curseur) → A0**.
3. **Buzzer passif** : patte **+** (marquée) → **D8**, autre patte → **GND**.
4. **Bouton** : une patte sur **D2**, l'autre au **GND**.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Potentiomètre | Patte 1 | **GND** | |
| Potentiomètre | Patte 2 (curseur) | **A0** | tension 0 – 5 V |
| Potentiomètre | Patte 3 | **5V** | |
| Buzzer passif | Patte + | **D8** | patte − → GND |
| Bouton | Patte 1 | **D2** | patte 2 → GND (INPUT_PULLUP) |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
        Arduino Uno
      ┌─────────────┐
      │ 5V  ────────┼── potentiomètre (patte droite)
      │ GND ────────┼── potentiomètre (patte gauche), buzzer −, bouton
      │ A0  ◄───────┼── potentiomètre (curseur)
      │ D8  ────────┼── buzzer passif (+)
      │ D2  ◄───────┼── bouton (autre patte → GND)
      │ A4 / A5 ────┼──► LCD I2C
      └─────────────┘

   f = 31 × (20000 / 31) ^ position        position : 0 (gauche) → 1 (droite)
      position 0    → 31 Hz       (T = 32 ms)
      position 0,5  → 787 Hz      (T = 1,27 ms)
      position 1    → 20 000 Hz   (T = 50 µs)
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Tourne le potentiomètre **doucement** vers la droite. Dès que tu n'entends plus rien, **appuie sur le bouton**.
3. Note ta limite. Fais passer **toute la classe** (et le professeur !). Qui entend le plus haut ?
4. **Moniteur Série** (9600 bauds) : l'Arduino affiche la limite, la période et un commentaire.

### 🧪 Pour l'animateur

```bash
make test-22
```

Les tests simulent le potentiomètre sur toute sa course (fréquences de 31 à 20 000 Hz), le format de l'écran, la zone morte, le repos des oreilles et l'enregistrement de la limite. Ils ne vérifient pas le son réel : un buzzer piézo ne reproduit pas fidèlement toutes les fréquences.

## 7. Pour aller plus loin (défis bonus)

1. **Statistiques de classe** : note la limite de chaque élève (et son âge). Calcule la **moyenne** et trace un graphique *limite = f(âge)*. Y a-t-il une tendance ?
2. **Le son qu'on ne peut pas entendre** : affiche sur l'écran « Infrason » sous 20 Hz et « Ultrason » au-dessus de 20 kHz (en modifiant `FREQUENCE_MAX_HZ`, `tone()` accepte jusqu'à 65 535 Hz). Quels animaux les entendent ?
