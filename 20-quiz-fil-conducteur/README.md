# ❓ TP 20 — Le Quiz du Fil Conducteur

![Niveau](https://img.shields.io/badge/Niveau-Primaire%20(CM1%20--%20CM2)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-%C3%89lectricit%C3%A9%20%7C%20Culture%20g%C3%A9n%C3%A9rale-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Pour répondre, il faut fermer le circuit : branche la bonne carte et l'Arduino te dit si tu as gagné !**

---

## 1. Le Concept (l'effet « Waouh »)

Une question s'affiche à l'écran. Tu as 5 **cartes réponse** devant toi, numérotées de 1 à 5. Pour répondre, tu **branches la carte** de ton choix dans la prise du quiz : en la branchant, tu **fermes un circuit électrique**. L'Arduino devine quelle carte tu as choisie… sans bouton ni clavier ! Une mélodie joyeuse pour une bonne réponse, un son grave sinon. À la fin, ton score s'affiche. Ce qui est caché dans les cartes ? Des **résistances** de valeurs toutes différentes : c'est leur « carte d'identité » !

## 2. Ce que l'on révise (le lien avec les cours)

- **Électricité — Circuit fermé / ouvert** : le courant ne circule que si le circuit est **fermé**. Sans carte branchée, le circuit est ouvert : rien ne se passe.
- **Électricité — Résistance** : une résistance **freine** le courant. Chaque carte en cache une de valeur différente (1 kΩ, 2,2 kΩ, 4,7 kΩ, 10 kΩ, 22 kΩ).
- **Électricité — Pont diviseur de tension** : la résistance fixe de 10 kΩ et la résistance de la carte se **partagent** la tension de la pile (5 V). Plus la résistance de la carte est grande, plus elle « prend » de tension. L'Arduino mesure cette tension et reconnaît la carte.
- **Électricité — Conducteurs et isolants** (question 1 : le bois, le PVC isolent ; le fer conduit).
- **Culture générale — Planètes, géographie, nombres, nature** (questions du quiz, modifiables !).
- **Techno — Capteur analogique, tableau, boucle, tolérance des composants (±5 %)**.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : l'écran affiche la question 1 (ex. : `1.Qui conduit ?` / `1Bois 2Fer 3Pvc`). La prise est vide : le circuit est ouvert.
2. **Action** : tu branches la carte 2. La résistance de la carte ferme le circuit.
3. **Traitement** : l'Arduino lit la tension, la compare aux 5 valeurs possibles et choisit la **plus proche** (cela marche même si la résistance est à ±5 % de sa valeur). La carte doit rester stable 150 ms (anti-faux-contact).
4. **Résultat** : « Bravo ! » + mélodie, ou « Raté… » + son grave. Retire la carte : question suivante. Après 5 questions, le **score** s'affiche. Brancher une carte relance une partie.

| Carte | Résistance | Rôle |
|:--:|:--:|---|
| 1 | 1 kΩ | réponse 1 |
| 2 | 2,2 kΩ | réponse 2 |
| 3 | 4,7 kΩ | réponse 3 |
| 4 | 10 kΩ | réponse 4 |
| 5 | 22 kΩ | **passer** la question |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 5 | Résistances « cartes » | **1 kΩ**, **2,2 kΩ**, **4,7 kΩ**, **10 kΩ**, **22 kΩ** |
| 1 | Résistance fixe | **10 kΩ** |
| 1 | Écran **LCD 16×2 I2C** | adresse 0x27 (ou 0x3F) |
| 1 | Buzzer | actif ou passif (passif pour les 2 notes) |
| 1 | Prise à 2 trous (2 douilles bananes, ou 2 pinces crocodile) | « la prise du quiz » |
| 5 | Cartes en carton + 2 fiches/pointes métalliques + 1 résistance cachée dedans | à fabriquer (voir plus bas) |
| 1 | Breadboard + fils dupont | |

**Bibliothèque à installer** : `LiquidCrystal I2C` (Frank de Brabander).

**Fabriquer une carte** : colle une résistance au dos d'un carton, soude (ou entortille) ses deux pattes sur deux languettes d'aluminium qui dépassent du carton. Les languettes se glissent dans la prise. Colle une grande **étiquette 1, 2, 3, 4 ou 5** au recto.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Résistance fixe 10 kΩ** : une patte au **5V**, l'autre patte au **point X**.
3. **Point X** : relié à **A0** et à la **première douille** de la prise.
4. **Deuxième douille** de la prise → **GND**. Quand tu branches une carte, sa résistance relie X au GND.
5. **Buzzer** : patte **+** → **D8**, autre patte → **GND**. **LCD I2C** : VCC → +, GND → −, **SDA → A4**, **SCL → A5**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Résistance fixe 10 kΩ | Patte 1 | **5V** | haut du pont diviseur |
| Résistance fixe 10 kΩ | Patte 2 (point X) | **A0** | + douille 1 de la prise |
| Prise (douille 1) | — | **A0** (point X) | |
| Prise (douille 2) | — | **GND** | |
| Buzzer | Patte + | **D8** | patte − → GND |
| LCD I2C | SDA / SCL | **A4** / **A5** | + VCC → 5V, GND → GND |

### Schéma ASCII

```text
   5V ──[ 10 kΩ fixe ]──┬────────► A0
                        │
                    ┌───┴───┐  douille 1
                    │ PRISE │
                    └───┬───┘  douille 2
                        │
   GND ─────────────────┘

   Carte branchée : sa résistance Rx relie la douille 1 à la douille 2.
   tension en A0 = 5 V × Rx / (10 kΩ + Rx)

       carte 1 (1 kΩ)   → 0,45 V    (valeur ≈  93)
       carte 2 (2,2 kΩ) → 0,90 V    (valeur ≈ 184)
       carte 3 (4,7 kΩ) → 1,60 V    (valeur ≈ 327)
       carte 4 (10 kΩ)  → 2,50 V    (valeur ≈ 512)
       carte 5 (22 kΩ)  → 3,44 V    (valeur ≈ 703)
       aucune carte     → 5 V       (valeur ≈ 1023)
```

## 6. Installation & Lancement

1. Installe `LiquidCrystal I2C`, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Ouvre le **Moniteur Série** (9600 bauds) pour suivre les réponses (pour l'animateur).
3. Teste chaque carte avec une question : la carte 2 donne « Bravo ! » à la question 1.
4. **Modifier les questions** : change les trois tableaux `QUESTIONS_LIGNE1`, `QUESTIONS_LIGNE2` et `BONNES_REPONSES` en haut du code (16 caractères maximum par ligne ; la ligne 1 commence par « 1. », « 2. »…).

### 🧪 Pour l'animateur

```bash
make test-20
```

Les tests simulent chaque carte avec une résistance à ±5 % et ±10 % de sa valeur, les faux contacts, une carte laissée branchée, la carte « passer », une partie parfaite et une nouvelle partie.

## 7. Pour aller plus loin (défis bonus)

1. **Invente tes questions** : écris 5 nouvelles questions sur ton programme du moment (histoire, sciences…) et mets-les dans le code.
2. **La carte mystère** : une carte sans étiquette contient une résistance inconnue. Ajoute `Serial.println(analogRead(A0))` pour lire sa valeur, et utilise la formule du pont diviseur pour **retrouver sa résistance**. Quelle est-elle ?
