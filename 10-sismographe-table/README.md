# 🌍 TP 10 — Le Sismographe de Table

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(4e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(s%C3%A9ismes)%20%7C%20Maths%20(3D%2C%20Pythagore)%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno%20%2F%20MKR-00979D)

> **Tape sur la table : ton Arduino ressent le « séisme » et trace la courbe en direct !**

---

## 1. Le Concept (l'effet « Waouh »)

Un petit capteur de mouvement (l'**accéléromètre MPU-6050**) est collé sur la table. Tapote, saute à côté, fais tomber un livre : la **courbe de vibration** s'affiche sur l'ordinateur, comme sur un vrai sismographe, et le **buzzer** sonne d'autant plus aigu que la secousse est forte. À la fin, l'Arduino te donne le bilan : durée et intensité maximale !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Séismes** : les **ondes sismiques** font vibrer le sol ; un **sismographe** enregistre ces vibrations (sismogramme). L'intensité dépend de l'énergie libérée. Prévention, zones sismiques, plaques tectoniques.
- **Physique — Accélération et gravité** : au repos, le capteur mesure la **pesanteur** : 1 g = 9,81 m/s². Une vibration = une variation d'accélération.
- **Maths — Pythagore en 3D** : la norme du vecteur `√(x² + y² + z²)`. Elle vaut **1 g quel que soit le sens du capteur** : à plat, sur la tranche, incliné…
- **Maths — Repères et graphiques** : lecture d'une courbe, maximum, durée, unités (g, mg).
- **Maths — Proportionnalité** : fonction `map()` (produit en croix) pour passer de l'intensité à la hauteur du son.
- **Technologie — Bus I2C, registres, calibration** et **filtrage** (suivi lent de la référence).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino réveille le capteur, puis pendant **1 seconde** apprend l'état « immobile » (la norme moyenne ≈ 1 g). Ne touche pas la table !
2. **Action** : 50 fois par seconde, il lit l'accélération sur les 3 axes (x, y, z) via le bus I2C.
3. **Traitement** : norme 3D (Pythagore) → écart avec la référence → **intensité en milli-g** → niveau (calme / faible / modérée / forte).
4. **Résultat** : courbe sur le **Traceur Série**, buzzer dès « modérée » (plus aigu quand c'est plus fort), et bilan écrit à la fin de chaque secousse.

| Intensité | Niveau | Buzzer |
|---|---|---|
| < 30 mg | calme | non |
| 30 à 150 mg | faible | non |
| 150 à 400 mg | modérée | oui (son moyen) |
| ≥ 400 mg | **forte** | oui (son aigu) |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** (ou MKR WiFi 1010) + câble USB | |
| 1 | Module accéléromètre/gyroscope **MPU-6050** (GY-521) | I2C, 3,3 V ou 5 V selon le module |
| 1 | Buzzer | actif ou passif (passif conseillé pour la hauteur du son) |
| 1 | Breadboard + ~8 fils dupont | |
| 1 | Ruban adhésif double face | pour fixer le capteur sur la table |

**Bibliothèques : aucune à installer.** On utilise `Wire` (fournie avec l'IDE) et `math.h`.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** (Uno) ou **3,3 V** (MKR) → rail rouge (+), **GND** → rail bleu (−). Le module GY-521 accepte 3,3 V à 5 V.
2. **MPU-6050** : **VCC → +**, **GND → −**, **SDA → A4**, **SCL → A5** (Uno). Sur **MKR WiFi 1010** : SDA → **D11**, SCL → **D12**. Laisse **AD0 non relié** (adresse 0x68).
3. **Buzzer** : patte **+** → **D8**, autre patte → **GND**.
4. Colle le capteur **bien à plat** sur la table avec le double face, fils souples pour qu'ils ne tirent pas.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino (Uno) | Remarque |
|---|---|---|---|
| MPU-6050 | VCC | **5V** | (3,3 V sur MKR) |
| MPU-6050 | GND | **GND** | |
| MPU-6050 | SDA | **A4** | (D11 sur MKR) |
| MPU-6050 | SCL | **A5** | (D12 sur MKR) |
| MPU-6050 | AD0 | non relié | adresse 0x68 |
| Buzzer | Patte + | **D8** | patte − → GND |

### Schéma ASCII

```text
         Arduino Uno                    MPU-6050 (GY-521)
      ┌───────────────┐               ┌─────────────────┐
      │          5V   ├───────────────┤ VCC             │
      │         GND   ├──────┬────────┤ GND             │
      │          A4   ├──────┼────────┤ SDA             │
      │          A5   ├──────┼────────┤ SCL             │
      │               │      │        │ AD0  (libre)    │
      │          D8   ├── (+) BUZZER (−) ──┐             │
      └───────────────┘      │        └─────────────────┘
                             └──────────────┘ (GND commun)

      Axes du capteur : z ⟂ plaque (vers le haut), x et y dans le plan.
      Au repos à plat : x ≈ 0, y ≈ 0, z ≈ +1 g.
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**, choisis la carte et le **Port**, puis **Téléverser**.
2. Ouvre le **Moniteur Série** à **115200 bauds** : tu vois les messages `#`.
3. **Ne touche rien pendant 1 seconde** (calibration), jusqu'à « Pret ! ».
4. Ouvre **Outils → Traceur série** (115200 bauds) : la courbe `intensite_mg` apparaît, avec la ligne `seuil_alarme`.
5. Tapote la table, tape du pied à côté, fais tomber un stylo !

### 🧪 Pour l'animateur

```bash
make test-10
```

Les tests injectent des accélérations fictives (vibrations de ±60 à ±400 mg, inclinaisons, capteur absent). Si le capteur n'est pas trouvé, vérifie SDA/SCL, l'alimentation et l'adresse (0x68 ou 0x69).

## 7. Pour aller plus loin (défis bonus)

1. **Échelle personnelle** : crée ta propre échelle de 1 à 5 avec 5 seuils (comme l'échelle de Mercalli). Avec quel objet obtient-on chaque niveau (tapoter, poser un sac, sauter…) ?
2. **Sismographe à LED** : ajoute 3 LED (verte, orange, rouge) qui s'allument selon le niveau, et affiche sur un écran LCD le **nombre de secousses** depuis le démarrage.
