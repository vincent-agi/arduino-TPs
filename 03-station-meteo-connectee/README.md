# 🌦️ TP 03 — La Station Météo Connectée

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(climat)%20%7C%20Maths%20(moyennes)%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20MKR%20WiFi%201010-00979D)

> **Ta propre station météo, consultable depuis ton téléphone !**

---

## 1. Le Concept (l'effet « Waouh »)

Ton Arduino mesure la température et l'humidité de la salle, puis les envoie **sur Internet** (Arduino IoT Cloud). Sur ton téléphone, tu vois une jauge et une courbe qui évoluent en direct. Souffle sur le capteur : l'humidité grimpe ! Mets-le près d'une fenêtre : la température change. Il calcule même le **point de rosée** : la température à laquelle de la buée apparaît.

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Météo et climat** : température, humidité, différence entre *météo* (court terme) et *climat* (long terme), rosée, buée, brouillard.
- **Physique-Chimie — Changements d'état** : la vapeur d'eau se **condense** en gouttelettes quand l'air est refroidi jusqu'au point de rosée.
- **Maths — Statistiques** : **moyenne** de 5 mesures (moyenne glissante), lecture de graphique, évolution dans le temps.
- **Maths — Fonctions** : le calcul du point de rosée utilise le logarithme (juste pour les curieux !).
- **Technologie — Objets connectés (IoT)** : capteur → carte → Wi-Fi → Cloud → tableau de bord. Gestion d'erreurs (capteur débranché).

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino se connecte au Wi-Fi puis au Cloud. À chaque tour, `ArduinoCloud.update()` maintient le lien.
2. **Action** : toutes les 2 secondes, il lit la température et l'humidité du capteur DHT.
3. **Traitement** : il vérifie que la lecture est valable (sinon, il garde les anciennes valeurs), calcule la **moyenne des 5 dernières mesures**, le **point de rosée** et l'**alerte gel** (T ≤ 0 °C).
4. **Résultat** : les variables sont envoyées au Cloud (au plus toutes les 10 s) et un résumé s'affiche sur le Moniteur Série.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | **Arduino MKR WiFi 1010** + câble micro-USB | |
| 1 | Capteur **DHT22** (ou DHT11) | version 3 broches (module) ou 4 broches |
| 1 | Résistance **10 kΩ** | seulement pour le capteur 4 broches (pull-up) |
| 1 | Breadboard + 3 à 4 fils dupont | |
| — | Un compte gratuit **Arduino Cloud** + du Wi-Fi 2,4 GHz | |

**Bibliothèques à installer** (IDE Arduino → *Outils → Gérer les bibliothèques*) :
- `DHT sensor library` (Adafruit) et `Adafruit Unified Sensor`
- `ArduinoIoTCloud` et `Arduino_ConnectionHandler`

> ⚠️ La MKR WiFi 1010 fonctionne en **3,3 V** ! Alimente le DHT avec la broche **VCC (3,3 V)**, jamais le 5 V de la carte. DHT22 : précis (±0,5 °C). DHT11 : moins précis (±2 °C), à changer dans le code (`#define TYPE_CAPTEUR DHT11`).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. Relie la broche **VCC** de la MKR au rail rouge (+) : c'est du **3,3 V**. Relie **GND** au rail bleu (−).
2. **DHT à 3 broches (module)** : `+` → rail 3,3 V, `−` → GND, `OUT/DATA` → **D2**.
3. **DHT à 4 broches (nu)** : broche 1 → 3,3 V ; broche 2 (DATA) → **D2** ; broche 3 non connectée ; broche 4 → GND. Ajoute la résistance **10 kΩ entre DATA et 3,3 V** (pull-up : elle maintient la ligne à HIGH au repos).

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| DHT22 | VCC / + | **VCC (3,3 V)** | pas le 5 V ! |
| DHT22 | DATA / OUT | **D2** | |
| DHT22 | GND / − | **GND** | |
| Résistance 10 kΩ | une patte sur DATA | **VCC (3,3 V)** | pull-up (capteur 4 broches) |

### Schéma ASCII

```text
          MKR WiFi 1010                    DHT22
        ┌────────────────┐             ┌─────────┐
        │   VCC (3,3 V)  ├──┬──────────┤ 1  VCC  │
        │                │  │          │         │
        │         D2     ├──┼───┬──────┤ 2  DATA │
        │                │  │   │      │ 3  (NC) │
        │         GND    ├──┼───┼──┬───┤ 4  GND  │
        └────────────────┘  │   │  │   └─────────┘
                            │ ┌─┴─┐ │
                            └─┤10k├ │   (pull-up : DATA ↔ 3,3 V)
                              └───┘ │
```

## 6. Installation & Lancement

1. **Crée un compte** sur https://cloud.arduino.cc et ajoute ta carte (*Devices → Add → Arduino board*) : le site te donne un **identifiant de carte** et une **clé secrète**.
2. Dans `src/main.ino`, remplis `WIFI_NOM`, `WIFI_MOT_DE_PASSE`, `DEVICE_LOGIN_NAME` et `DEVICE_KEY`. 🔒 Ne publie jamais ces valeurs.
3. Installe les bibliothèques ci-dessus, choisis **Outils → Type de carte → Arduino MKR WiFi 1010**, puis téléverse.
4. Sur Arduino Cloud, crée un **Thing** avec 5 variables en lecture seule : `temperature`, `temperatureMoyenne`, `humidite`, `pointRosee` (Float) et `alerteGel` (Boolean), associe-le à ta carte, puis construis un **tableau de bord** (jauges + graphique).
5. Ouvre le **Moniteur Série** (9600 bauds) pour voir les mesures.

### 🧪 Pour l'animateur

```bash
make test-03     # teste le calcul, les erreurs capteur et la boucle Cloud (simulés)
```

Les tests utilisent un faux capteur et un faux Cloud : ils ne vérifient **pas** la connexion Wi-Fi réelle.

## 7. Pour aller plus loin (défis bonus)

1. **Alerte canicule** : déclare une variable `alerteChaleur` (booléen) qui passe à `true` au-dessus de `TEMPERATURE_CANICULE_C`, et fais-la apparaître sur le tableau de bord (voyant rouge).
2. **Enregistre le climat de la classe** : laisse la station tourner une journée entière. À quelle heure fait-il le plus chaud ? Calcule l'**amplitude thermique** (température max − min).
