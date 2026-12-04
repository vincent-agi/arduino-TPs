# ⛈️ TP 11 — Le Chasseur de Foudre

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(5e%20--%203e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-Physique%20(son%20%2F%20lumi%C3%A8re)%20%7C%20Maths%20%7C%20SVT%20(m%C3%A9t%C3%A9o)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **« 1… 2… 3… » : à quelle distance est l'orage ? Ton Arduino compte à ta place, au millième de seconde !**

---

## 1. Le Concept (l'effet « Waouh »)

Pendant un orage, tu vois l'éclair **d'abord**, tu entends le tonnerre **ensuite**. Pourquoi ? Parce que la lumière est **près d'un million de fois plus rapide** que le son ! Ton Arduino repère l'éclair avec une photorésistance, lance son chronomètre, et l'arrête au premier bruit du tonnerre capté par le micro. Il affiche alors la **distance de l'orage**. Pas d'orage sous la main ? Pas de souci : un flash de téléphone et un clap lointain suffisent pour la démonstration !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Vitesse du son et de la lumière** : le son voyage à ≈ **343 m/s** dans l'air à 20 °C, la lumière à ≈ **300 000 km/s**. La lumière met 0,00003 s pour 10 km : on peut la considérer comme instantanée.
- **Physique — Vitesse, distance, temps** : *d = v × t* (et la conversion ms → s).
- **Physique — Son et température** : la vitesse du son augmente avec la température (*v ≈ 331,3 + 0,606 × T*).
- **Physique — Capteurs** : photorésistance (LDR) = résistance qui **baisse** quand la lumière augmente ; micro = convertit le son en signal électrique.
- **Maths — Proportionnalité et règle des 3 secondes** : 3 s de retard ≈ 1 km. Vérifie : 343 m/s × 3 s ≈ 1 029 m !
- **SVT — Météo** : formation des orages, danger de la foudre, quoi faire en cas d'orage.
- **Techno — Seuils, valeur « normale » mobile, machine à états**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'Arduino mesure en permanence la lumière et le son. Il retient le niveau « normal » de chacun (moyenne qui bouge **lentement**, pour ignorer le lever du soleil ou un nuage).
2. **Action** : un **saut brutal** de lumière (+150 sur 1023) = **éclair** ! Le chronomètre démarre.
3. **Traitement** : l'Arduino écoute le micro. Un bruit qui s'écarte de plus de 120 du niveau de silence = **tonnerre**. (Pendant les 30 premières ms, il ignore les parasites du flash.)
4. **Résultat** : `distance = vitesse du son × retard`. L'écran affiche le retard et la distance (en m ou km). Si rien après 30 s : « Orage > 10 km ».

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Photorésistance** (LDR) | ex. GL5528 |
| 1 | Résistance **10 kΩ** | pont diviseur avec la LDR |
| 1 | Module micro **KY-038** | on utilise la sortie analogique **A0 du module** |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Breadboard + ~14 fils dupont | |
| — | Pour la démo : un smartphone (lampe torche) et un camarade qui frappe dans ses mains | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Photorésistance** : un côté de la LDR au **5V**, l'autre côté sur un point commun **X**. La résistance **10 kΩ** relie **X au GND**. **X est relié à A0.** Résultat : plus il y a de lumière, plus la tension en A0 **monte**.
3. **Micro KY-038** : **+ → 5V**, **G → GND**, **A0 (du module) → A1** (Arduino). Règle la vis du potentiomètre du module pour que la valeur au silence soit vers **500** (Moniteur Série / écran). Le module a aussi une sortie D0 (numérique) : on ne l'utilise pas ici.
4. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Photorésistance | Patte 1 | **5V** | |
| Photorésistance | Patte 2 (point X) | **A0** | + résistance 10 kΩ vers GND |
| Résistance 10 kΩ | Patte 1 (point X) | **A0** | patte 2 → GND |
| KY-038 | + | **5V** | |
| KY-038 | G | **GND** | |
| KY-038 | A0 (sortie analogique) | **A1** | |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
   5V ──[ LDR ]──┬── X ──────► A0 (Arduino)       Plus de lumière :
                 │                                  LDR conduit mieux,
                 └──[ 10 kΩ ]── GND                 la tension en A0 monte.

        KY-038 (micro)                    Arduino Uno
      ┌─────────────┐                   ┌─────────────┐
      │ +    ───────┼───────────────────┤ 5V          │
      │ G    ───────┼───────────────────┤ GND         │
      │ A0   ───────┼───────────────────┤ A1          │
      └─────────────┘                   │ A4 / A5 ────┼──► LCD I2C (SDA, SCL)
                                        └─────────────┘
```

## 6. Installation & Lancement

1. Installe la bibliothèque **LiquidCrystal I2C**, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. L'écran affiche `L:xxx S:xxx` (lumière / son). Vérifie que **S ≈ 500** au silence (tourne la vis du KY-038).
3. **Test sans orage** : un camarade se place à **100 m** (cour de récré, couloir long) avec un téléphone en mode lampe. Il allume la lampe **et** frappe dans ses mains **en même temps** (ou utilise une planche de bois : *clap !*). Le capteur doit voir le flash.
   Attendu : 100 m ÷ 343 m/s ≈ **0,29 s** de retard.
4. **Orage réel** : dehors, derrière une fenêtre, au sec ! (Jamais sous un arbre, jamais au contact de l'eau ou d'un appareil branché au secteur.)

> ⚠️ **Sécurité** : en cas d'orage réel, reste à l'**intérieur**. Ne fais pas de montage dehors. La règle : si le retard est **moins de 30 secondes** entre éclair et tonnerre, l'orage est à moins de 10 km et dangereux.

### 🧪 Pour l'animateur

```bash
make test-11
```

Les tests simulent un éclair (saut de lumière) puis un tonnerre (pic sonore) avec différents retards. En classe, la démo « flash + clap à 100 m » est la plus fiable : ajuster `SEUIL_ECLAIR` et `SEUIL_TONNERRE` selon l'éclairage et la distance.

## 7. Pour aller plus loin (défis bonus)

1. **Combien de temps pour l'orage ?** Chaque fois qu'un nouveau retard est mesuré, compare au précédent : l'orage **s'approche-t-il ou s'éloigne-t-il** ? Affiche une flèche (↑ / ↓) ou un message sur l'écran.
2. **Température et précision** : change `TEMPERATURE_AIR_C` de 20 °C à 0 °C. De combien de mètres la distance change-t-elle pour un retard de 6 secondes ? (Réponse : ≈ 71 m !)
