# 🦇 TP 18 — Le Radar Chauve-Souris

![Niveau](https://img.shields.io/badge/Niveau-Primaire%20(CM2)%20%2F%206e-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(%C3%A9cholocation)%20%7C%20Physique%20(ultrasons)-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Ferme les yeux : dans le noir, les chauves-souris « voient » avec leurs oreilles. Et si ton Arduino faisait pareil ?**

---

## 1. Le Concept (l'effet « Waouh »)

Une chauve-souris pousse des cris **trop aigus pour nos oreilles** (des ultrasons) et écoute leur écho : elle sait ainsi où sont les murs, les branches… et les moustiques ! Quand elle approche de sa proie, elle crie de plus en plus vite : le **« buzz final »**. Ton radar fait pareil : il émet des **clics** de plus en plus rapides et aigus quand tu approches la main d'un obstacle. Bande ton bandeau, prends la pile, et **guide-toi les yeux fermés** dans la classe !

## 2. Ce que l'on révise (le lien avec les cours)

- **SVT — Adaptation des animaux au milieu** : chauves-souris, dauphins, baleines et même certains oiseaux (guacharos) utilisent l'**écholocation** pour vivre la nuit ou dans l'eau trouble.
- **SVT — Les sens** : l'oreille humaine entend de **20 Hz à 20 000 Hz**. Les **ultrasons** (> 20 000 Hz) sont inaudibles pour nous mais audibles pour les chauves-souris et les chiens.
- **Physique — Le son** : le son est une **vibration** qui se propage dans l'air à ≈ **343 m/s** et **rebondit** sur les obstacles (écho).
- **Maths — Vitesse, distance, temps** : *distance = vitesse × temps ÷ 2* (aller-retour). Le **produit en croix** donne le rythme des clics selon la distance.
- **Techno — Capteur ultrasons, alimentation autonome** : un radar alimenté par une **pile 9 V** se déplace dans la classe. Programmation sans `delay()`.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : le buzzer est silencieux, le radar « écoute ». Il mesure toutes les 60 ms.
2. **Action** : le HC-SR04 émet un cri ultrasonore (40 000 Hz) et l'Arduino chronomètre l'écho (`pulseIn`).
3. **Traitement** : `distance = 0,0343 cm/µs × durée ÷ 2`. Il en déduit le **rythme** et la **hauteur** des clics, la **vitesse d'approche** et s'il s'agit d'une **cible qui bouge d'un coup** (un « insecte »).
4. **Résultat** : des clics courts de 15 ms :

| Distance | Clics | Son |
|---|---|---|
| 250 cm | 1 toutes les 600 ms | grave (800 Hz) |
| 100 cm | 1 toutes les ~270 ms | moyen |
| 15 cm ou moins | **buzz final** : 1 toutes les 40 ms | aigu (3 500 Hz) |
| pas d'obstacle | silence | — |

Le Moniteur Série (9600 bauds) affiche le **délai de l'écho** en µs, la distance et « Cible rapide détectée (insecte ?) ».

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** | |
| 1 | Capteur à ultrasons **HC-SR04** | 5 V |
| 1 | Buzzer **piézo** passif | |
| 1 | **Pile 9 V** + clip avec fiche **jack** (ou connecteur « barrel ») | branche sur la prise jack de l'Uno |
| 1 | Breadboard + ~8 fils dupont | |
| 1 | Bandeau / foulard | pour le jeu « les yeux bandés » |

**Bibliothèques : aucune.**

> 🔋 **Mobilité** : l'Arduino Uno accepte **7 à 12 V** sur sa prise jack (ou sur **VIN**). Une pile 9 V convient. **Ne branche jamais** la pile sur la broche **5V** (tu grillerais la carte). Débranche-la après la séance.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **Alimentation** : pile 9 V → prise **jack** de l'Uno (le + au centre). La carte fournit le **5V** et le **GND** aux composants.
2. **HC-SR04** : VCC → **5V**, GND → **GND**, **TRIG → D9**, **ECHO → D10**. Fixe-le à l'avant de la breadboard, sur un carton, orienté vers l'avant.
3. **Buzzer piézo** : patte **+** → **D8**, autre patte → **GND**.
4. Fixe le tout sur un carton ou une planchette que tu peux tenir devant toi.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| HC-SR04 | VCC | **5V** | |
| HC-SR04 | TRIG | **D9** | émet le cri |
| HC-SR04 | ECHO | **D10** | reçoit l'écho |
| HC-SR04 | GND | **GND** | |
| Buzzer piézo | Patte + | **D8** | patte − → GND |
| Pile 9 V | + / − | **jack** (+ au centre) | jamais sur le 5V ! |

### Schéma ASCII

```text
    ((( cri ultrasonore 40 kHz )))            ((( écho )))
   🦇 ──────────────────────────►  🪰  ─────────────────────► 🦇

       Pile 9V ──► [jack] Arduino Uno
                        ┌──────────────┐        HC-SR04
                        │       5V     ├────────┤ VCC
                        │       GND    ├────┬───┤ GND
                        │       D9     ├────┼───┤ TRIG
                        │       D10    ├◄───┼───┤ ECHO
                        │       D8     ├─(+)BUZZER(−)─┘
                        └──────────────┘
```

## 6. Installation & Lancement

1. Branche l'Arduino à l'ordinateur, ouvre `src/main.ino`, choisis **Arduino Uno** et le **Port**, puis **Téléverser**.
2. Teste devant un mur : approche et éloigne le radar, écoute le rythme. Regarde le Moniteur Série.
3. **Débranche l'USB**, branche la **pile 9 V** sur la prise jack : ton radar est **autonome** !
4. **Jeu** : un élève, les yeux bandés, avance en suivant les clics ; un camarade déplace les obstacles (cartons, chaises). Comment s'oriente-t-il ?

### 🧪 Pour l'animateur

```bash
make test-18
```

Les tests simulent un obstacle à différentes distances et vérifient que le **nombre de clics** et leur **hauteur** augmentent quand on approche, que le buzz final se déclenche à moins de 15 cm et que la détection de cible rapide fonctionne.

## 7. Pour aller plus loin (défis bonus)

1. **Combien de clics par seconde ?** Compte les clics à 200 cm, 100 cm, 50 cm et 15 cm. Trace la courbe *clics par seconde = f(distance)*. Est-elle proportionnelle ? (Non : demande-toi pourquoi !)
2. **Détecte un chien** : un chien entend jusqu'à **45 kHz**, la chauve-souris jusqu'à **100 kHz**. Cherche l'**échelle** des fréquences audibles de 5 animaux et classe-les sur une frise.
