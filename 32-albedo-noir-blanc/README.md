# ⬛⬜ TP 32 — Noir contre Blanc : l'Albédo

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(lumi%C3%A8re%2C%20chaleur)%20%7C%20SVT%20(climat)%20%7C%20Maths-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Pourquoi porte-t-on du blanc en été ? Pourquoi la banquise fond de plus en plus vite ? Mesure l'albédo !**

---

## 1. Le Concept (l'effet « Waouh »)

Mets une feuille **noire** et une feuille **blanche** au soleil, avec une sonde de température sous chacune. En 10 minutes, le noir a gagné **10 °C** et le blanc seulement **3 °C** ! L'Arduino calcule l'**albédo** de la feuille blanche (la part de lumière qu'elle renvoie) : environ **70 %**. Il te dit même à quelle surface naturelle elle ressemble (neige, nuage, sable, herbe…). Tu viens de comprendre pourquoi la **fonte de la banquise** accélère le réchauffement !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Lumière et chaleur** : une surface **absorbe** (elle chauffe) ou **réfléchit** (elle renvoie la lumière). Le **noir** absorbe presque tout, le **blanc** réfléchit beaucoup.
- **SVT — Climat et albédo** : albédo de la **neige** ≈ 80 %, des **nuages** ≈ 50-70 %, du **sable** ≈ 35 %, de l'**herbe** ≈ 20 %, de l'**océan** et de l'**asphalte** ≈ 5-10 %. Quand la glace fond, la surface sombre absorbe plus : **boucle de rétroaction**.
- **SVT — Adaptation** : couleurs des animaux et des vêtements (ours polaire, vêtements d'été), toits blancs pour rafraîchir les villes.
- **Maths — Proportionnalité et pourcentages** : *chaleur reçue ∝ (1 − albédo)* ; **albédo = (1 − montée du blanc ÷ montée du noir) × 100**.
- **Maths — Statistiques** : température en fonction du temps, courbes et vitesses de chauffe.
- **Techno — Plusieurs capteurs sur un seul fil (bus 1-Wire), mesure non bloquante**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino cherche **2 sondes** sur le bus (message d'erreur sinon). Les températures de départ des deux sondes sont notées.
2. **Action** : toutes les 5 secondes, il demande une mesure aux deux sondes (elles mettent 750 ms, sans bloquer le programme).
3. **Traitement** : `montée = température − température de départ` pour chaque feuille. Dès que le noir a gagné **2 °C**, `albédo = (1 − montée blanc ÷ montée noir) × 100`.
4. **Résultat** : l'écran alterne entre `N:31.2  B:24.5` / `Albedo ~70 %` et `Noir  +12.0 C` / `Blanc +3.6 C`. Le Moniteur Série ajoute la surface la plus proche de ton albédo.

Deux boutons : **Recommencer** (nouveaux départs) et **Intervertir** (si le noir et le blanc sont échangés).

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 2 | Sondes **DS18B20** étanches (3 fils) | sur le **même** bus |
| 1 | Résistance **4,7 kΩ** | pull-up entre DATA et 5 V (une seule pour les 2 sondes) |
| 2 | Boutons poussoirs | `INPUT_PULLUP` |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 2 | Feuilles de papier **noir mat** et **blanc mat** de même taille (10 × 10 cm) | collées sur un carton |
| 1 | Ruban adhésif ou pince | sonde plaquée **sous** chaque feuille |
| 1 | Breadboard + ~14 fils dupont | |

**Bibliothèques à installer** : `OneWire`, `DallasTemperature`, `LiquidCrystal I2C`.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **2 sondes DS18B20** : fils **rouges → 5V**, **noirs → GND**, **jaunes (DATA) ensemble → D2**.
3. **Résistance 4,7 kΩ** entre **D2** et **5V** (une seule, commune aux 2 sondes).
4. **Boutons** : « Recommencer » sur **D3** et « Intervertir » sur **D4**, l'autre patte au GND.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
6. Place les deux sondes **à plat, au même endroit** (même ensoleillement), recouvertes chacune d'un carré de papier **collé** (noir / blanc).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| DS18B20 n° 0 et n° 1 | VCC (rouge) | **5V** | |
| DS18B20 n° 0 et n° 1 | DATA (jaune) | **D2** | + résistance 4,7 kΩ vers 5V |
| DS18B20 n° 0 et n° 1 | GND (noir) | **GND** | |
| Bouton « Recommencer » | Patte 1 | **D3** | patte 2 → GND |
| Bouton « Intervertir » | Patte 1 | **D4** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
               ☀  ☀  ☀   lumière
           ┌──────────┐  ┌──────────┐
           │ ⬛ NOIR   │  │ ⬜ BLANC  │      ← papier collé sur chaque sonde
           └───[sonde 0]┘  └[sonde 1]──┘

   5V ──[ 4,7 kΩ ]──┬──── D2     (les 2 sondes partagent D2, 5V et GND)
   sonde 0 DATA ────┤
   sonde 1 DATA ────┘
```

## 6. Installation & Lancement

1. Installe les bibliothèques, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. Fais l'expérience **à l'ombre** pendant 2 minutes : les deux températures doivent être égales (± 0,3 °C). Appuie sur **Recommencer**.
3. Place le montage **au soleil** (ou sous une lampe de bureau puissante, à 20 cm). Reste dans la même position !
4. Attends 10 à 15 minutes : les montées de température et l'**albédo** apparaissent.
5. Si **N** (noir) est plus froid que **B** (blanc), appuie sur **Intervertir**.

### 🧪 Pour l'animateur

```bash
make test-32
```

Les tests simulent une heure d'ensoleillement (noir +12 °C, blanc +3,6 °C → albédo 70 %), les 2 boutons, la sonde absente et les températures négatives. Un papier blanc a plutôt un albédo de 70-80 % pour la lumière visible : le calcul donne une **estimation**, pas une mesure de laboratoire.

## 7. Pour aller plus loin (défis bonus)

1. **Toute la palette** : essaie rouge, vert, jaune, gris, papier alu. Classe-les par albédo. Quelle couleur chauffe le plus après le noir ?
2. **La neige et la glace** : refais l'expérience dehors avec une feuille posée **sur de la neige**, puis sur de l'herbe. Que conclus-tu sur la fonte des glaces et le réchauffement ?
