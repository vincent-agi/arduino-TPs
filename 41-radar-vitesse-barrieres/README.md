# 🏃 TP 41 — Le Radar de Vitesse à 2 Barrières

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(vitesse)%20%7C%20Maths%20(conversions%2C%20moyenne)%20%7C%20EPS-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Qui court le plus vite de la classe ? Un vrai radar, avec un chronomètre au millionième de seconde !**

---

## 1. Le Concept (l'effet « Waouh »)

Place **deux barrières infrarouges** à 2 mètres l'une de l'autre dans la cour ou le gymnase. Quand un élève traverse la première, le chronomètre démarre. Quand il traverse la deuxième, il s'arrête. L'Arduino affiche : **« 17.3 km/h >> »**, le **record** et le **nombre de passages**. Un seul passage, des dizaines de comparaisons : marche, course, vélo, trottinette, balle qui roule…

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Vitesse** : *v = d ÷ t*. Une distance de 2 m parcourue en 0,5 s : *v = 4 m/s*. Vitesse **moyenne** entre deux points.
- **Maths — Conversions d'unités** : **m/s → km/h : × 3,6**. 4 m/s = 14,4 km/h. 1 s = 1 000 000 µs.
- **Maths — Moyenne, maximum et statistiques** : vitesse moyenne de la classe, record, nombre de mesures ; diagrammes et histogrammes.
- **EPS — Course et performance** : vitesse de marche (5 km/h), de course (10 à 25 km/h), record du monde du 100 m (≈ 37 km/h).
- **Techno — Capteurs infrarouges à barrière, chronométrage précis (`micros()`), anti-rebond, filtrage des mesures impossibles**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : `Radar pret` / `Distance 2.0 m`. L'Arduino surveille les deux barrières.
2. **Action** : quelqu'un **coupe un faisceau** : le chronomètre démarre (on retient `micros()`).
3. **Traitement** : l'autre faisceau est coupé : `vitesse = 2 m ÷ temps`, puis `× 3,6` pour avoir des km/h. Si le temps est trop court (< 10 ms), trop long (> 5 s) ou la vitesse irréaliste (> 150 km/h) : mesure ignorée.
4. **Résultat** : `17.3 km/h >>` (le sens : `>>` de A vers B, `<<` de B vers A) et `Max 21.8 N=12`. Une pause de 0,8 s évite de compter deux fois la même personne.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 2 | **Capteurs de barrière infrarouge** (type « module d'évitement d'obstacle IR », sortie numérique) | un émetteur et un récepteur sur le même module : place un **réflecteur** (papier alu) en face |
| 1 | Bouton poussoir | remise à zéro (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Mètre ruban + 2 réflecteurs en papier alu | **mesure la distance entre les barrières** |
| 1 | Breadboard + ~14 fils dupont (longs) | |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

> 📏 **Précision** : plus les barrières sont éloignées, plus la mesure est précise (2 à 3 m). Mets les barrières **à la hauteur de la taille** et de **chaque côté** du couloir. Évite la lumière directe du soleil (elle aveugle le capteur infrarouge).
> ⚠️ **Sécurité** : zone dégagée, **pas de course vers un mur** : prévoir 5 m d'élan et 5 m de freinage.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Barrière A** : module IR **VCC → +**, **GND → −**, **OUT → D2** (OUT = LOW quand un obstacle réfléchit la lumière ou coupe le faisceau selon le module : ajuste avec la **vis de réglage** pour qu'il passe à LOW **quand quelqu'un passe**).
3. **Barrière B** : même câblage, **OUT → D3**.
4. **Bouton** : une patte sur **D4**, l'autre au GND.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.
6. Mesure la distance A ↔ B et modifie `DISTANCE_BARRIERES_M` dans le code.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Barrière IR A | OUT | **D2** | LOW quand le faisceau est coupé |
| Barrière IR B | OUT | **D3** | |
| Barrière IR A et B | VCC / GND | **5V** / **GND** | |
| Bouton RAZ | Patte 1 | **D4** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
      barrière A                        barrière B
          │                                 │
   ───────┤◄──────── 2,00 m ───────────────►┤───────  couloir
          │   🏃  →  →  →  →  →  →  →      │
   coupe A : START (t = 0)         coupe B : STOP (t = Δt)

        vitesse = 2,00 m / Δt           × 3,6  →  km/h
          Δt = 0,50 s  →  4 m/s  →  14,4 km/h
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. Teste d'abord **avec la main** : coupe A puis B : l'écran doit afficher une vitesse.
3. Règle la **distance** (`DISTANCE_BARRIERES_M`) avec ton mètre.
4. Fais passer tout le monde : marche, trot, course. Note les vitesses dans un tableau (le Moniteur Série détaille chaque passage).
5. Calcule la **moyenne** de la classe et compare avec la valeur affichée.

### 🧪 Pour l'animateur

```bash
make test-41
```

Les tests simulent des passages de 3 à 35 km/h dans les deux sens, les rebonds du faisceau, un faisceau maintenu coupé, la 2ᵉ barrière jamais coupée, les mesures impossibles (> 150 km/h ou < 10 ms) et la remise à zéro.

## 7. Pour aller plus loin (défis bonus)

1. **Le sprint et la marche** : mesure la même personne en marchant, en trottant, en sprintant. Trace *vitesse = f(type d'effort)*. Compare à la vitesse d'une bille lancée sur le sol.
2. **Le radar routier** : combien de temps met-on à franchir 2 m à 50 km/h ? À 130 km/h ? Calcule le temps de passage pour chaque vitesse et vérifie que l'Arduino de ce TP pourrait mesurer un vélo, mais pas une voiture (pourquoi ? précision du `micros()` et taille du véhicule).
