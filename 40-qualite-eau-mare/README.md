# 🐸 TP 40 — La Qualité de l'Eau d'une Mare ou d'une Rivière

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(%C3%A9cosyst%C3%A8mes)%20%7C%20Chimie%20(ions%2C%20conductivit%C3%A9)%20%7C%20Maths-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Cette mare est-elle en bonne santé ? Trois capteurs, une note sur 100, et un verdict !**

---

## 1. Le Concept (l'effet « Waouh »)

Sur une sortie nature, tu plonges les trois sondes dans la mare : **température**, **turbidité** (l'eau est-elle claire ou trouble ?) et **conductivité** (combien de sels sont dissous ?). Chaque mesure reçoit une note sur 100. L'Arduino fait la **moyenne pondérée** et rend son verdict : **Bonne**, **Moyenne** ou **Mauvaise**. Compare la mare, la rivière, l'eau du robinet et le bassin de la cour : lequel est le plus sain ?

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Écosystèmes aquatiques** : les poissons et insectes ont besoin de **dioxygène dissous**. Une eau **chaude** en contient moins (**> 25 °C : danger**). Une eau très **trouble** laisse passer moins de lumière : les plantes aquatiques font moins de photosynthèse.
- **SVT — Pollution et biodiversité** : une eau chargée en **sels** (engrais, rejets, route salée) a une conductivité élevée. Indicateurs biologiques (larves de libellule, gammares…).
- **Chimie — Ions et conductivité** : plus il y a d'**ions** dissous, plus l'eau conduit (voir TP 17). Une eau douce naturelle : 50 à 800 µS/cm.
- **Chimie — Turbidité (NTU)** : particules en suspension (argile, algues) qui diffusent la lumière.
- **Maths — Notes et moyenne pondérée** : *note = 100 × (limite mauvaise − valeur) ÷ (limite mauvaise − limite bonne)* entre deux seuils ; *moyenne = 0,4 × turbidité + 0,3 × température + 0,3 × conductivité*.
- **Techno — Trois capteurs, mesures non bloquantes, courant coupé entre les mesures** (anti-électrolyse).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino cherche la sonde de température (message d'erreur sinon).
2. **Action** : toutes les 2 s, il lance la mesure de température (750 ms, sans bloquer), alimente **20 ms** le pont de conductivité puis coupe, et lit la turbidité.
3. **Traitement** : tension → **NTU** (formule du fabricant) ; résistance → **µS/cm** (avec compensation de température) ; trois **notes** ; **note globale** pondérée.
4. **Résultat** : l'écran alterne : `Temp: 14.2 C` / `Turbidite:3 NTU` ; `Conductivite:` / `450 uS/cm` ; `Qualite: 86/100` / `Bonne`.

| Mesure | Bonne (100) | Mauvaise (0) |
|---|---|---|
| Turbidité | ≤ 5 NTU | ≥ 100 NTU |
| Température | ≤ 16 °C | ≥ 28 °C |
| Conductivité | 50 – 800 µS/cm | ≥ 2 000 µS/cm |

| Note globale | Verdict |
|:--:|---|
| ≥ 70 | Bonne |
| 40 – 70 | Moyenne |
| < 40 | Mauvaise |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Capteur de turbidité** (sonde + module analogique) | AO → A0 |
| 1 | Sonde **DS18B20** étanche + résistance **4,7 kΩ** | température |
| 2 | **Vis inox** + résistance **1 kΩ** | conductivité (voir TP 17) |
| 1 | Bouton poussoir | calibration conductivité (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Pile 9 V + clip (ou batterie USB) | pour la sortie |
| 1 | Perche / bâton + boîte étanche pour l'électronique | **l'électronique ne touche jamais l'eau** |
| — | Solution de calibration : 0,5 g de sel dans 1 L d'eau (≈ 1 000 µS/cm) | |

**Bibliothèques à installer** : `OneWire`, `DallasTemperature`, `LiquidCrystal I2C`.

> 🔒 **Sécurité** : **toujours accompagné d'un adulte** près de l'eau. Reste au bord, ne descends pas dans la mare. Lave-toi les mains après la sortie. Sondes, câbles et électrodes plongent dans l'eau ; l'**Arduino, la breadboard et l'écran restent au sec**.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Turbidité** : module **VCC → +**, **GND → −**, **AO → A0** (la sonde est reliée au module par son fil).
3. **DS18B20** : **rouge → 5V**, **noir → GND**, **jaune → D2** + **4,7 kΩ entre D2 et 5V**.
4. **Conductivité** : **D7 → résistance 1 kΩ → point X**. **X → A1** et vis n° 1. **Vis n° 2 → GND**. (D7 n'est à HIGH que pendant la mesure.)
5. **Bouton** : une patte sur **D3**, l'autre au GND. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Turbidité | AO | **A0** | + VCC → 5V, GND → GND |
| DS18B20 | DATA (jaune) | **D2** | + 4,7 kΩ vers 5V |
| Résistance 1 kΩ (conductivité) | Patte 1 | **D7** | alimentation pendant la mesure |
| Résistance 1 kΩ / vis n° 1 | Patte 2 / point X | **A1** | |
| Vis n° 2 | — | **GND** | |
| Bouton calibration | Patte 1 | **D3** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
          ┌────────────────────┐
          │ boîte étanche : Arduino, LCD │
          └──────────┬─────────┘
               câbles (1,5 m)
   ──────────────────┼───────────────────────────  surface de la mare
        sonde T°   turbidité   vis 1 ═ vis 2 (conductivité)
          🌡         ◐ ──────◑        ⎓⎓⎓⎓

   Notes :  turbidité × 0,4  +  température × 0,3  +  conductivité × 0,3   =  note /100
```

## 6. Installation & Lancement

1. Installe les bibliothèques, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Calibre la conductivité** : plonge les vis dans la solution à ≈ 1 000 µS/cm (0,5 g de sel par litre), appuie sur le bouton.
3. **Turbidité** : plonge la sonde dans l'eau du robinet (très claire) : tu dois lire 0-10 NTU. Dans un verre où tu as mélangé un peu de terre : tu dois voir la valeur monter.
4. Sur le terrain, plonge les sondes **sans toucher le fond** (la vase fausse la turbidité), attends 20 secondes, note la note globale.
5. Compare plusieurs points d'eau le même jour.

### 🧪 Pour l'animateur

```bash
make test-40
```

Les tests simulent une rivière claire, une mare boueuse et chaude, une eau moyenne, la calibration, la sonde absente et vérifient que **le courant n'est dans l'eau que 1 à 3 % du temps**. Les seuils (5/100 NTU, 16/28 °C, 800/2000 µS/cm) sont **pédagogiques** : une vraie évaluation (indice biologique) étudie aussi les êtres vivants. La formule du capteur de turbidité est celle du fabricant, valable de 2,5 à 4,2 V.

## 7. Pour aller plus loin (défis bonus)

1. **L'indice biologique** : récolte avec une épuisette quelques animaux (avec l'adulte !), identifie-les (larve de libellule, gammare, ver rouge…) et compare avec la note de ton Arduino. Les deux méthodes donnent-elles le même verdict ?
2. **Un tableau de bord de classe** : mesure 5 points d'eau (mare, rivière, fontaine, robinet, eau de pluie) et trace un graphique à barres des notes. Lequel est le plus **sain** ? Le plus **conducteur** ? Pourquoi ?
