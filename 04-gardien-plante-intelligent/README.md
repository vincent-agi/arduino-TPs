# 🌱 TP 04 — Le Gardien de Plante Intelligent

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(6e%20--%204e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(v%C3%A9g%C3%A9taux)%20%7C%20Maths%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20MKR%20WiFi%201010-00979D)

> **Ta plante te dit quand elle a soif… avec des LED !**

---

## 1. Le Concept (l'effet « Waouh »)

Plante le capteur dans le pot : la **LED rouge** s'allume si la terre est trop sèche (« J'ai soif ! »), la **verte** quand tout va bien, la **bleue** si tu as trop arrosé. Verse un verre d'eau et regarde les couleurs changer en direct. Fini les plantes oubliées pendant les vacances !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Végétaux** : une plante a besoin d'eau (photosynthèse, absorption par les racines). Trop peu d'eau → elle se dessèche ; trop d'eau → les racines **pourrissent** (elles manquent d'air).
- **Physique-Chimie — Conductivité** : l'eau (avec ses sels minéraux) conduit le courant. Le capteur exploite ce principe. L'**électrolyse** explique pourquoi on ne le laisse pas alimenté en continu : les pistes rouillent.
- **Maths — Proportionnalité** : le **produit en croix** transforme une valeur brute (400 à 800) en pourcentage (0 à 100 %).
- **Maths — Moyenne** : on fait la moyenne de 10 lectures pour éliminer les petites erreurs.
- **Technologie — Capteurs et seuils** : conversion analogique → numérique, comparaison à des seuils, **hystérésis** (comme un thermostat).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : toutes les secondes, l'Arduino se réveille. Le capteur est éteint le reste du temps.
2. **Action** : il alimente le capteur, attend 20 ms qu'il se stabilise (sans bloquer le programme), puis le lit 10 fois.
3. **Traitement** : moyenne des 10 lectures → pourcentage d'humidité (produit en croix) → état de la plante (soif / OK / trop arrosé), avec une marge de 3 % pour éviter que la LED ne clignote.
4. **Résultat** : une seule LED allumée, et un message dans le Moniteur Série.

| Humidité | État | LED |
|---|---|---|
| < 30 % | « J'ai soif ! » | 🔴 rouge |
| 30 à 70 % | « Tout va bien » | 🟢 verte |
| > 70 % | « Trop d'eau ! » | 🔵 bleue |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | **Arduino MKR WiFi 1010** + câble micro-USB | (une Uno marche aussi, voir plus bas) |
| 1 | Capteur d'humidité du sol | **capacitif** (conseillé, ne rouille pas) ou résistif (FC-28 / YL-69) |
| 1 | LED rouge, 1 LED verte, 1 LED bleue | 5 mm |
| 3 | Résistances | **220 Ω** |
| 1 | Breadboard + ~10 fils dupont | |
| 1 | Plante en pot (ou un verre de terre) | + un verre d'eau pour les tests ! |

**Bibliothèques : aucune.**

> ⚠️ Sur la MKR, le signal est en **3,3 V** et `analogRead` donne 0 à 1023. Sur une **Uno**, le capteur s'alimente en 5 V : les valeurs de calibration seront un peu différentes, c'est normal. Le capteur est alimenté par la broche **D2** (qui délivre bien 3,3 V sur la MKR / 5 V sur Uno) ; ces capteurs consomment peu (< 20 mA).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **GND** de la carte → rail bleu (−) de la breadboard.
2. **Capteur** : sa broche **VCC** va sur **D2** (alimentation commandée par le programme), **GND** au rail −, **AOUT/SIG** sur **A0**.
3. **LED** : **anode (patte longue)** → résistance 220 Ω → broche Arduino ; **cathode (patte courte)** → rail GND.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Capteur d'humidité | VCC | **D2** | alimenté seulement pendant la mesure |
| Capteur d'humidité | AOUT / SIG | **A0** | entrée analogique |
| Capteur d'humidité | GND | **GND** | |
| LED rouge + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED verte + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| LED bleue + 220 Ω | Anode (via résistance) | **D6** | cathode → GND |

### Schéma ASCII

```text
        MKR WiFi 1010                      Capteur d'humidité
      ┌────────────────┐                   ┌──────────────┐
      │          D2    ├───────────────────┤ VCC          │
      │          A0    ├◄──────────────────┤ AOUT         │
      │          GND   ├──────────┬────────┤ GND          │
      │                │          │        └──────┬───────┘
      │          D4    ├─[220Ω]─►|─┤  rouge        │ (plantée dans la terre)
      │          D5    ├─[220Ω]─►|─┤  verte
      │          D6    ├─[220Ω]─►|─┤  bleue
      └────────────────┘          │
                              rail GND (−)
   ►| = LED (anode côté résistance, cathode vers GND)
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**.
2. **Outils → Type de carte → Arduino MKR WiFi 1010** (ou Uno), choisis le **Port**, puis **Téléverser**.
3. **🔧 Calibration (important)** : ouvre le **Moniteur Série** (9600 bauds). Capteur **dans l'air** : note la « valeur brute » → `VALEUR_SEC`. Capteur **dans un verre d'eau** (jusqu'à la ligne de repère, pas plus haut que le trait !) : note la valeur → `VALEUR_EAU`. Recopie-les dans le code et téléverse à nouveau.
4. Plante le capteur dans la terre et arrose petit à petit.

### 🧪 Pour l'animateur

```bash
make test-04
```

## 7. Pour aller plus loin (défis bonus)

1. **Alerte Wi-Fi** : relie le code au TP 03 pour envoyer le pourcentage sur Arduino IoT Cloud et recevoir une notification quand la plante a soif.
2. **Arrosage automatique** : ajoute une mini-pompe (avec un transistor et une diode, sur conseil de l'animateur !) qui s'active 2 secondes quand l'état passe à « soif ».
