# ☀️ TP 16 — Le Testeur de Crème Solaire UV

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%204e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(peau%2C%20%C5%93il)%20%7C%20Physique%20(rayons%20UV)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno%20%2F%20MKR-00979D)

> **Les UV sont invisibles… mais ton Arduino les voit ! Teste ta crème solaire comme un vrai laboratoire.**

---

## 1. Le Concept (l'effet « Waouh »)

Au soleil, tu ne vois pas les **rayons ultraviolets**, et pourtant ce sont eux qui donnent les coups de soleil. Ton capteur UV affiche l'**indice UV** en direct et te dit en combien de minutes tu risques un coup de soleil. Puis tu étales de la crème solaire sur un **film plastique transparent**, tu le places devant le capteur : l'Arduino calcule le **facteur de protection (SPF)** réel et le pourcentage d'UV bloqués. La LED passe au **vert** quand c'est sans danger, au **rouge** quand il faut se protéger !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Le spectre de la lumière** : lumière visible, **infrarouges** et **ultraviolets** (UV). Les UV ont plus d'énergie que la lumière visible, d'où leurs effets sur la peau.
- **Physique — Absorption et transmission** : un écran solaire **absorbe ou réfléchit** une partie des UV. Plus l'indice de protection est grand, moins il en passe.
- **SVT — La peau et le Soleil** : mélanine (bronzage = défense), coup de soleil, vieillissement de la peau, cancers cutanés. Les UV abîment aussi l'**œil** : lunettes avec la norme **UV400** !
- **SVT — Santé et prévention** : réapplication de la crème, éviter le soleil entre 12 h et 16 h, chapeau, ombre.
- **Maths — Proportionnalité et rapports** : tension → indice (÷ 0,1 V) ; **SPF = UV sans crème ÷ UV avec crème** ; pourcentage bloqué *(1 − 1/SPF) × 100*.
- **Techno — Capteur analogique, conversion tension, calibration, moyenne**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'écran affiche l'**indice UV** et le risque (*Faible, Modéré, Élevé, T.élevé, Extrême*) avec le temps avant un coup de soleil pour une peau claire.
2. **Action** : toutes les 250 ms, le capteur est lu 20 fois (moyenne) : tension = valeur × 5 ÷ 1023.
3. **Traitement** : indice UV = tension ÷ 0,1 V. En mode **crème** : `SPF = indice sans crème ÷ indice avec crème`.
4. **Résultat** : 🟢 **vert** si indice < 3, 🔴 **rouge** à partir de 3. Un appui sur le **bouton** mémorise l'indice « sans crème » (il faut au moins 1 d'indice UV) puis affiche `Creme: SPF 20` et `UV bloques 95%`. Un 2ᵉ appui revient à la mesure directe.

| Indice UV | Risque | Conseil |
|---|---|---|
| 0 – 2 | Faible | pas de protection spéciale |
| 3 – 5 | Modéré | chapeau, lunettes, crème |
| 6 – 7 | Élevé | ombre le midi, crème |
| 8 – 10 | Très élevé | éviter le soleil, crème forte |
| 11 + | Extrême | rester à l'ombre |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** (ou MKR WiFi 1010) + câble USB | |
| 1 | Capteur UV **GUVA-S12SD** (module 3 broches) | sensible aux UV-A et UV-B |
| 1 | LED verte + 1 LED rouge | |
| 2 | Résistances | **220 Ω** |
| 1 | Bouton poussoir | `INPUT_PULLUP` |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~14 fils dupont | |
| 1 | Film plastique transparent type **diapositive / pochette plastique** (UV transparent) | pour tester la crème |
| — | Crème solaire (indices différents) | à étaler **en couche fine et régulière** |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

> ⚠️ **Sur MKR WiFi 1010 (3,3 V)** : mets `TENSION_REFERENCE_V = 3.3` dans le code et alimente le capteur en 3,3 V.
> ⚠️ **Sécurité** : ne regarde jamais le Soleil en face. Fais les mesures près d'une fenêtre ou dehors **à l'ombre portée du ciel** ; ne reste pas longtemps exposé. Le verre ordinaire arrête une grande partie des UV : pour une mesure vraie, utilise un film en plastique ou fais la mesure dehors.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **GUVA-S12SD** : **VCC → +**, **GND → −**, **OUT → A0**. Oriente la fenêtre du capteur vers le ciel.
3. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche Arduino ; **cathode (patte courte, −)** → rail GND.
4. **Bouton** : une patte sur **D2**, l'autre au **GND**.
5. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| GUVA-S12SD | VCC | **5V** | (3,3 V sur MKR) |
| GUVA-S12SD | GND | **GND** | |
| GUVA-S12SD | OUT | **A0** | 0,1 V = indice UV 1 |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| Bouton | Patte 1 | **D2** | patte 2 → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
          ☀  rayons UV (invisibles)
          │ │ │
      ┌───▼─▼─▼───┐   film plastique + crème (mode test)
      │ GUVA-S12SD│
      │ VCC GND OUT
      └──┬───┬───┬┘
         │   │   └──────────────► A0
         5V  GND

      Arduino Uno
    ┌───────────────┐
    │  D4 ─[220Ω]─►|─ GND   (verte)
    │  D5 ─[220Ω]─►|─ GND   (rouge)
    │  D2 ─[BOUTON]─ GND
    │  A4/A5 ──────► LCD I2C
    └───────────────┘
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis la carte et le **Port**, puis **Téléverser**.
2. Dehors (ou à une fenêtre ensoleillée), lis l'**indice UV** : compare avec la météo du jour (service météo : indice UV de ta ville).
3. **Test crème** : appuie sur le bouton **sans rien devant le capteur** (réf mémorisée). Étale une couche de crème sur le film, place-le **à 1 cm devant la fenêtre** du capteur : le SPF mesuré s'affiche.
4. Compare avec le film **sans crème** (SPF ≈ 1), puis avec crème **SPF 15 / 30 / 50**. L'écart entre le SPF annoncé et mesuré s'explique (épaisseur, film différent de la peau, mesure en lumière naturelle…).

### 🧪 Pour l'animateur

```bash
make test-16
```

Les tests simulent le capteur (indice 0 à 11), le calcul du SPF, les messages de l'écran et les LED. La mesure réelle du SPF est **indicative** : le vrai SPF se mesure en laboratoire sur la peau.

## 7. Pour aller plus loin (défis bonus)

1. **Réapplication** : étale deux couches de crème : le SPF double-t-il ? Étale-la très fine : que devient le SPF ? Conclus sur la quantité à appliquer.
2. **Les lunettes de soleil** : place des lunettes (avec et sans norme UV400) devant le capteur. Lesquelles protègent vraiment les yeux ? Calcule le **pourcentage d'UV bloqués** de chaque paire.
