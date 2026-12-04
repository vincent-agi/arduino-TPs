# 📏 TP 31 — L'Expérience d'Ératosthène

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Maths%20(trigonom%C3%A9trie%2C%20proportionnalit%C3%A9)%20%7C%20Histoire%20%7C%20Astronomie-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Il y a 2 300 ans, avec un bâton et de la géométrie, Ératosthène a mesuré la Terre à 1 % près. Refais son expérience !**

---

## 1. Le Concept (l'effet « Waouh »)

À midi, le jour du solstice d'été, le Soleil éclaire le fond d'un puits à **Syène** : il est pile à la verticale. À **Alexandrie**, 800 km plus au nord, un bâton vertical fait **une petite ombre**. Ératosthène en déduit que la Terre est **ronde** et mesure **~40 000 km** de tour ! Avec **ton** bâton d'un mètre, deux villes (ou deux collèges !) et ton Arduino, tu refais le calcul : tu règles les ombres avec un potentiomètre, ton Arduino calcule les angles (**arctan**), l'angle au centre de la Terre et la **circonférence** et te dit l'écart avec la vraie valeur !

## 2. Ce que l'on révise (le lien avec les cours)

- **Maths — Trigonométrie (4ᵉ / 3ᵉ)** : dans le triangle rectangle « bâton – ombre – rayon de soleil », **tan(angle) = ombre ÷ hauteur**, donc **angle = arctan(ombre ÷ hauteur)**.
- **Maths — Proportionnalité et produit en croix** : si **D** km correspondent à **Δα** degrés, alors **360°** correspondent à **C = 360 × D ÷ Δα**.
- **Maths — Géométrie** : rayons du Soleil **parallèles**, angles correspondants, circonférence *C = 2πR* et rayon *R = C ÷ 2π*.
- **Histoire / Antiquité** : Ératosthène, directeur de la **bibliothèque d'Alexandrie** (~ -240). Les Grecs savaient déjà que la Terre est ronde.
- **Astronomie / Géographie** : midi solaire, solstice, latitude, ombre minimale de la journée.
- **Techno — Saisie de nombres avec un potentiomètre et un bouton**, étapes d'un programme.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : à l'écran : `Ombre ville A :`. Tu règles la valeur lue sur le terrain avec le potentiomètre (de 0 à 200 cm, au demi-centimètre) et tu valides avec le bouton.
2. **Action** : pareil pour l'ombre de la ville B (mesurée à **midi solaire**, c'est-à-dire quand l'ombre est la plus courte de la journée), puis la **distance** entre A et B en km (de 0 à 1 500 km, par pas de 10).
3. **Traitement** : `angle = arctan(ombre ÷ 100 cm)` pour chaque ville, puis `Δα = |angle A − angle B|`, puis `C = 360 × D ÷ Δα`.
4. **Résultat** : `Terre:40420 km` et en alternance `Angle: 7.1 deg` / `Ecart: +0.8 %`. Le Moniteur Série donne le calcul complet, le rayon (≈ 6 400 km) et l'écart.

**Exemple historique** : ombre A = 0 cm (Syène), ombre B = 12,5 cm (Alexandrie), distance = 800 km → angle ≈ 7,1° → **C ≈ 40 400 km** (valeur réelle : 40 075 km).

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Potentiomètre** | 10 kΩ, linéaire |
| 1 | Bouton poussoir | validation (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + fils dupont | |
| 1 | **Gnomon** : bâton vertical de **1,00 m** (cadre en bois, tube) + niveau à bulle / fil à plomb | dehors, sur un sol plat |
| 1 | Mètre ruban + chronomètre (ou appli « midi solaire ») | |
| — | **Un correspondant** dans une autre ville (autre collège ?) | pour la 2ᵉ mesure ! |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Potentiomètre** : patte de gauche → **GND**, patte de droite → **5V**, **patte du milieu (curseur) → A0**.
3. **Bouton** : une patte sur **D2**, l'autre au **GND**.
4. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Potentiomètre | Patte 1 / patte 3 | **GND** / **5V** | |
| Potentiomètre | Patte 2 (curseur) | **A0** | règle un nombre |
| Bouton | Patte 1 | **D2** | patte 2 → GND (INPUT_PULLUP) |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
        ☀ rayons parallèles
        ╲  ╲
         ╲  ╲        Alexandrie  │ bâton (1 m)
          ╲  ╲                   │╲
           ╲  ╲  angle α         │ ╲  ombre
                                 ▔▔▔▔▔▔▔
      Syène : ombre = 0 (soleil à la verticale)

                    ┌───────────┐
                   ╱   Terre     ╲     Δα = angle au centre = α(Alexandrie) − α(Syène)
        Syène ●   │       ●O      │ ● Alexandrie           (800 km)
                   ╲             ╱
                    └───────────┘
        360° / Δα = circonférence / distance    →    C = 360 × D ÷ Δα
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Sur le terrain** : plante le gnomon **bien vertical**. Repère le **midi solaire** (l'ombre la plus courte de la journée, vers 13 h 30 en heure d'été en France). Mesure la longueur de l'ombre en cm. Note l'heure et le lieu.
3. Ton correspondant fait la **même chose** le **même jour** dans une autre ville, avec un bâton de la **même hauteur**.
4. Cherche la **distance** entre les 2 villes (carte, site de cartographie).
5. Entre les trois valeurs : ombre A, ombre B, distance. Lis le résultat !

> ⚠️ **Sécurité** : ne regarde jamais le Soleil en face. Pas besoin ici : on ne mesure que l'**ombre**.

### 🧪 Pour l'animateur

```bash
make test-31
```

Les tests vérifient la saisie par potentiomètre, les formules (angle, circonférence, rayon, écart), l'expérience historique (Syène / Alexandrie) et le cas de deux villes françaises. L'expérience réelle donne souvent **± 10 à 20 %** : l'ombre est difficile à mesurer, et deux villes doivent être **sur le même méridien** pour un résultat précis.

## 7. Pour aller plus loin (défis bonus)

1. **Deux collèges, un rendez-vous** : organise l'expérience avec un autre collège **au nord ou au sud** de chez toi (plus de 300 km). Quel écart obtenez-vous avec 40 075 km ? Comment améliorer la précision (gnomon plus haut, ombre mesurée toutes les 5 minutes) ?
2. **Et si la Terre était plate ?** Si les deux ombres étaient égales à toutes les distances, que conclurais-tu ? (Réponse : le Soleil serait proche et ses rayons non parallèles… Ératosthène savait que le Soleil est très loin.) Calcule l'ombre que ferait un bâton de 1 m à Paris (48,85° N) à l'équinoxe.
