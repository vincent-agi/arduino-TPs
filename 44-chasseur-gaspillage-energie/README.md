# 💡 TP 44 — Le Chasseur de Gaspillage d'Énergie

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(6e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-EMC%20(d%C3%A9veloppement%20durable)%20%7C%20Maths%20(%C3%A9nergie%2C%20proportionnalit%C3%A9)%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Une salle vide, la lumière allumée : combien ça coûte ? Ton Arduino fait le compte, à l'euro et au gramme de CO₂ !**

---

## 1. Le Concept (l'effet « Waouh »)

Le dernier élève sort de la classe… et laisse la lumière allumée. Ton « chasseur de gaspillage » le **voit** : un détecteur de mouvement (PIR) constate que **personne n'a bougé depuis 5 minutes**, et une photorésistance voit que la **lumière brille**. La LED rouge clignote, un rappel sonore sonne chaque minute, et l'écran affiche en direct les **minutes gaspillées**, les **kilowattheures**, les **euros** et les **grammes de CO₂** perdus. En 12 h de nuit : plus de 1,7 kWh et 35 centimes pour **une seule salle**. Multiplie par toutes les salles du collège…

## 2. Ce que l'on révise (le lien avec les cours)

- **EMC / Développement durable** : économies d'énergie, **gaspillage**, gestes éco-responsables, empreinte carbone de l'électricité (≈ 60 g de CO₂ par kWh en France, bien plus ailleurs).
- **Physique — Énergie et puissance** : **E = P × t**. Une puissance de 144 W pendant 1 h consomme 0,144 kWh. Différence entre **watt** (puissance) et **wattheure** (énergie).
- **Maths — Proportionnalité et conversions** : *W → kW (÷ 1000)*, *minutes → heures (÷ 60)*, **coût = énergie × prix**, **CO₂ = énergie × g/kWh**. Multiplication de petits gaspillages par le nombre de salles et de jours.
- **Maths — Statistiques** : cumul de temps, moyenne, projection sur un mois.
- **Techno — Capteurs de présence (PIR) et de lumière (LDR), hystérésis, accélération du temps pour les démonstrations, alertes qui se répètent**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : « Chauffe du PIR » : le capteur de mouvement a besoin de **30 s** pour se stabiliser (il ne faut pas bouger devant lui !).
2. **Action** : le PIR passe à HIGH quand quelqu'un bouge : l'Arduino retient l'heure de la **dernière détection**. Toutes les 200 ms, il lit aussi la lumière.
3. **Traitement** : la **lumière est allumée** si la valeur dépasse 550 (avec une marge de 60 pour ne pas hésiter). La **classe est vide** si aucun mouvement depuis **5 minutes**. Si les deux sont vrais : **gaspillage** → on ajoute le temps au compteur.
4. **Résultat** : 🔴 LED rouge clignotante + **2 bips par minute** + écran en 3 pages :

| Page | Ligne 1 | Ligne 2 |
|:--:|---|---|
| 1 | `Lumiere: allumee` | `Classe: vide` |
| 2 | `Gaspi: 31 min` | `0.07 kWh` |
| 3 | `Cout: 0.01 EUR` | `CO2: 4 g` |

Quand quelqu'un revient ou éteint la lumière, le compteur s'arrête (il ne diminue pas). Le bouton remet à zéro.

> 🕐 **Démonstration accélérée** : mets `FACTEUR_TEMPS = 60` dans le code : 1 seconde réelle compte pour 1 minute, et la classe est « vide » au bout de 5 secondes. Remets `1` pour un usage réel.

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Détecteur de mouvement PIR** (HC-SR501) | 3 broches : VCC, OUT, GND |
| 1 | **Photorésistance** (LDR) | ex. GL5528 |
| 1 | Résistance **10 kΩ** | pont diviseur avec la LDR |
| 2 | LED (verte, rouge) | |
| 2 | Résistances | **220 Ω** |
| 1 | Buzzer | actif ou passif |
| 1 | Bouton poussoir | remise à zéro (`INPUT_PULLUP`) |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~16 fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C`.

> 📍 **Placement** : le PIR doit **voir** la salle (le long d'un mur, à 2 m de haut ou sur un meuble), pas la fenêtre ni un radiateur. La LDR doit être orientée vers **une lampe** (pas vers le soleil, sinon elle croira toujours à une lampe allumée).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **PIR HC-SR501** : **VCC → +**, **GND → −**, **OUT → D2**. Règle les 2 vis du module : sensibilité au **minimum** moyen, durée au **minimum** (~ 3 s).
3. **Photorésistance** : une patte au **5V**, l'autre au **point X**. **Résistance 10 kΩ** entre **X** et **GND**. **X → A0**. (Plus il y a de lumière, plus la valeur est **haute**.)
4. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche ; **cathode (patte courte, −)** → GND. Verte : **D4**, rouge : **D5**.
5. **Buzzer** : **+ → D8**, **− → GND**. **Bouton** : D3 et GND. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| PIR HC-SR501 | VCC / GND | **5V** / **GND** | |
| PIR HC-SR501 | OUT | **D2** | HIGH = mouvement |
| LDR + 10 kΩ | point X (milieu) | **A0** | LDR au 5V, 10 kΩ au GND |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| Buzzer | Patte + | **D8** | patte − → GND |
| Bouton RAZ | Patte 1 | **D3** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
          💡 lampe (LDR la regarde)                 🚶 élèves (PIR les regarde)
              │                                        │
        5V ─[LDR]─┬── A0                          ┌────┴────┐
                  │                               │ PIR     │── OUT → D2
               [10 kΩ]                            └─────────┘
                  │
                 GND

   Lumière allumée ET aucun mouvement depuis 5 min   →   GASPILLAGE
     énergie = 144 W × temps      coût = kWh × 0,20 €      CO₂ = kWh × 60 g
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, **Arduino Uno**, **Port**, **Téléverser**.
2. **Règle le seuil de lumière** : lis `valeurLumiere` avec le Moniteur Série (lumière allumée / éteinte) et mets `SEUIL_LUMIERE_ALLUMEE` entre les deux valeurs.
3. **Adapte la puissance** : compte les tubes ou lampes de la salle et leur puissance : `PUISSANCE_LUMIERES_W`.
4. **Mode démo** : `FACTEUR_TEMPS = 60`. Laisse la salle vide quelques secondes, lumière allumée : la LED rouge clignote !
5. **Mode réel** : `FACTEUR_TEMPS = 1`. Laisse tourner pendant une semaine et relève le gaspillage de ta salle.

### 🧪 Pour l'animateur

```bash
make test-44
```

Les tests simulent le PIR et la lumière : classe occupée, vide avec lumière éteinte, gaspillage de 30 minutes, rappels sonores chaque minute, retour d'un élève, extinction et remise à zéro. Les tests couvrent les **calculs** (E = P × t) mais pas le réglage fin du PIR sur le matériel réel.

## 7. Pour aller plus loin (défis bonus)

1. **Le collège entier** : multiplie le gaspillage de ta salle par le nombre de salles et de soirées d'une année scolaire. Combien d'euros et de kg de CO₂ ? À quoi servirait cet argent ?
2. **Une action** : propose 3 gestes pour éviter ce gaspillage (affiche, éco-délégué, minuteur, détecteur de présence). Mesure à nouveau pendant une semaine : le gaspillage a-t-il diminué ?
