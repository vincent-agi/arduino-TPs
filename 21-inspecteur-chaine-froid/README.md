# 🧊 TP 21 — L'Inspecteur de la Chaîne du Froid

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(6e%20--%205e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(bact%C3%A9ries)%20%7C%20Physique%20(inertie%20thermique)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno%20%2F%20MKR-00979D)

> **Une glace qui a fondu puis qui a été re-congelée : mangerais-tu ça ? L'inspecteur a la réponse !**

---

## 1. Le Concept (l'effet « Waouh »)

Dans une glacière ou un frigo, une sonde étanche surveille la température d'un aliment. **LED bleue** : c'est au froid, tout va bien. **LED rouge** : l'aliment s'est réchauffé, le chronomètre tourne. Au bout de **2 heures cumulées** hors du froid, la LED rouge **clignote** : la chaîne du froid est **rompue**, l'aliment est dangereux ! L'Arduino estime même **combien de fois les bactéries se sont multipliées**. Et tu peux comparer une glacière isolée et une glacière « nue » pour comprendre les **isolants** !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Micro-organismes** : les **bactéries** se multiplient très vite à température ambiante (elles **doublent** toutes les 20 minutes à 37 °C), beaucoup plus lentement au froid. Le froid ne les tue pas, il les **ralentit**. Le chaud (> 60 °C) les détruit : c'est la cuisson.
- **SVT — Santé et alimentation** : toxi-infections alimentaires, **date limite de consommation**, chaîne du froid, conservation, congélation.
- **Physique — Température et chaleur** : transferts de chaleur, **inertie thermique** (une grosse masse d'eau met du temps à chauffer), **conducteurs et isolants** thermiques (polystyrène, laine, papier alu).
- **Maths — Puissances de 2** : si la population **double** *n* fois, elle est multipliée par **2ⁿ** (3 doublements = × 8). Croissance exponentielle !
- **Maths — Durées et pourcentages** : conversions ms → min → h, pente = variation ÷ durée (°C par minute).
- **Techno — Capteur numérique DS18B20, bus 1-Wire, mesure non bloquante, résistance de rappel**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino cherche la sonde (message d'erreur s'il ne la trouve pas). LED bleue allumée.
2. **Action** : toutes les 2 s, il demande une mesure à la sonde (elle met 750 ms, **sans bloquer** le programme) puis lit la température.
3. **Traitement** : si l'aliment est **au-dessus de 4 °C**, il ajoute le temps écoulé au **cumul hors du froid** et compte les **doublements de bactéries** (selon la température). Il calcule aussi la **pente** (°C par minute) pour mesurer l'inertie.
4. **Résultat** :

| Situation | LED bleue | LED rouge | Message |
|---|---|---|---|
| ≤ 4 °C | **allumée** | éteinte | CHAINE DU FROID OK |
| > 4 °C, cumul < 2 h | éteinte | **allumée** | ATTENTION : hors du froid ! |
| cumul ≥ 2 h | éteinte | **clignote** | CHAINE DU FROID ROMPUE |
| sonde absente | clignote | clignote (alternée) | ERREUR SONDE |

Une chaîne rompue **le reste** même si l'aliment est ensuite remis au froid : les bactéries ne disparaissent pas !

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** (ou MKR WiFi 1010) + câble USB | |
| 1 | Sonde de température étanche **DS18B20** | 3 fils : rouge (VCC), noir (GND), jaune/blanc (DATA) |
| 1 | Résistance **4,7 kΩ** | entre DATA et 5 V (pull-up) |
| 1 | LED bleue + 1 LED rouge | |
| 2 | Résistances | **220 Ω** |
| 1 | Breadboard + ~10 fils dupont | |
| 2 | Petites glacières ou boîtes (une isolée au polystyrène/papier alu, l'autre nue) | pour comparer |
| — | Glaçons, bouteille d'eau (sert d'« aliment »), pour tester | |

**Bibliothèques à installer** : `OneWire` et `DallasTemperature` (*Outils → Gérer les bibliothèques*).

> 🔒 **Sécurité** : la sonde est étanche, mais pas l'électronique ! Garde l'Arduino et la breadboard **au sec**, hors de la glacière. Aucun vrai aliment n'est mangé pendant le TP : utilise de l'eau.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **DS18B20** : fil **rouge** → **5V**, fil **noir** → **GND**, fil **jaune (DATA)** → **D2**.
3. **Résistance de rappel (pull-up) 4,7 kΩ** : entre **D2 (DATA)** et le **5V**. Elle maintient la ligne de données à HIGH au repos : sans elle, la sonde ne répond pas.
4. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche Arduino ; **cathode (patte courte, −)** → rail GND.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| DS18B20 | VCC (rouge) | **5V** | |
| DS18B20 | DATA (jaune) | **D2** | + résistance 4,7 kΩ vers 5V |
| DS18B20 | GND (noir) | **GND** | |
| Résistance 4,7 kΩ | Patte 1 / patte 2 | **D2** / **5V** | pull-up |
| LED bleue + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |

### Schéma ASCII

```text
                              5V
                               │
                           [ 4,7 kΩ ]  (pull-up)
                               │
   Sonde DS18B20 (étanche)     │
   ┌───────────────┐           │
   │ rouge ────────┼───────── 5V
   │ jaune (DATA)──┼───────────┴────── D2
   │ noir ─────────┼───────── GND
   └───────────────┘

   D4 ──[220Ω]──►|── GND     LED bleue : au froid
   D5 ──[220Ω]──►|── GND     LED rouge : alerte
```

## 6. Installation & Lancement

1. Installe `OneWire` et `DallasTemperature`, ouvre `src/main.ino`, choisis la carte et le **Port**, puis **Téléverser**.
2. Ouvre le **Moniteur Série** (9600 bauds). Plonge la sonde dans de l'eau avec des glaçons : tu dois lire ~0-4 °C et la LED bleue s'allume.
3. **Démo accélérée** : dans le code, mets `FACTEUR_TEMPS = 60` : 1 seconde réelle compte pour 1 minute ! Retire la sonde de l'eau glacée et réchauffe-la dans la main : le cumul grimpe vite. Remets `1` pour un usage réel.
4. **Comparaison** : place une bouteille d'eau froide dans chaque glacière (une isolée, une nue) à température ambiante. Laquelle atteint 4 °C en premier ? Quelle **pente** (°C/min) pour chacune ?

### 🧪 Pour l'animateur

```bash
make test-21
```

Les tests simulent la sonde et plusieurs heures de réchauffement en quelques secondes : cumul de temps, croissance des bactéries (×8 en 1 h à 37 °C), chaîne rompue, pente, erreur de sonde. Le modèle de croissance est **pédagogique** : les vraies bactéries varient énormément selon l'espèce.

## 7. Pour aller plus loin (défis bonus)

1. **Le meilleur isolant** : enveloppe une bouteille d'eau glacée dans : rien, du papier journal, du papier alu, de la laine, du polystyrène. Mesure le temps pour monter de 2 °C à 10 °C. Classe les matériaux de l'isolant le plus efficace au moins efficace.
2. **Alarme sonore** : ajoute un buzzer qui sonne quand la chaîne est rompue, et un deuxième capteur pour comparer l'**intérieur** et l'**extérieur** de la glacière.
