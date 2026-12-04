# ☔ TP 27 — L'Alerte « Rentre le linge ! »

![Niveau](https://img.shields.io/badge/Niveau-Coll%C3%A8ge%20(6e%20--%205e)-blue)
![Matières](https://img.shields.io/badge/Mati%C3%A8res-SVT%20(m%C3%A9t%C3%A9o)%20%7C%20Physique%20(conductivit%C3%A9)%20%7C%20Techno-orange)
![Carte](https://img.shields.io/badge/Carte-Arduino%20Uno-00979D)

> **Dès les premières gouttes : bip, bip, bip ! Ton Arduino veille sur le linge, le pique-nique et le terrain de sport.**

---

## 1. Le Concept (l'effet « Waouh »)

La plaque du capteur de pluie ressemble à un petit peigne métallique. Quand une goutte tombe dessus, elle **relie les pistes** et le courant passe : la valeur change tout de suite ! L'Arduino sonne **3 bips**, fait **clignoter la LED rouge** pendant 10 secondes, puis chronomètre la durée de l'averse. Quand la pluie cesse (10 secondes sans eau), il te donne la **durée de la pluie**. Pour tester : une pipette d'eau, c'est suffisant !

## 2. Ce que l'on révise (le lien avec les cours)

- **Physique — Conductivité** : l'eau (surtout avec des sels dissous) **conduit** le courant ; l'air sec **isole**. La plaque sèche est un circuit **ouvert**, mouillée, il devient **fermé**.
- **SVT — Météo** : pluie, averse, durée des précipitations, prévoir et se protéger. Lien avec le **pluviomètre** (TP 26) et le **baromètre** (TP 38).
- **Maths — Durées et seuils** : conversion ms → minutes/secondes, comparaison de nombres, valeurs seuils.
- **Techno — Hystérésis et confirmation** : on **n'accepte un changement d'état qu'après un certain temps** (1 s pour dire « il pleut », 10 s pour dire « c'est fini ») : ça évite les fausses alertes d'une goutte isolée ou d'une plaque qui sèche doucement.
- **Techno — Machine à états** (sec / humide / pluie), buzzer et bips **sans bloquer** le programme.

## 3. Fonctionnement étape par étape

1. **Initialisation / Attente** : la **LED verte** est allumée : tout est sec.
2. **Action** : toutes les 100 ms, l'Arduino lit la plaque (moyenne de 8 lectures). Sèche : ≈ 1023. Mouillée : la valeur **baisse**.
3. **Traitement** : l'état est *sec*, *humide* (< 800) ou *pluie* (< 500). Le nouvel état doit rester **identique 1 s** pour passer au « plus mouillé », et **10 s** pour revenir au sec. Des marges de 40 évitent les hésitations.
4. **Résultat** : au début de la pluie → **3 bips**, LED rouge **clignotante** 10 s puis **fixe**, message « PLUIE ! Rentre le linge ! ». À la fin → LED verte et « Fin de la pluie. Durée : 2 min 14 s ».

| Valeur lue | État |
|---|---|
| plus de 800 | Sec (LED verte) |
| 500 à 800 | Humide |
| moins de 500 | Pluie (LED rouge) |

## 4. Fiche Technique & Matériel

| Quantité | Composant | Valeur / Remarque |
|:--:|---|---|
| 1 | Carte **Arduino Uno** + câble USB | |
| 1 | **Capteur de pluie** (plaque + petit module à 4 broches) | on utilise la sortie **AO** (analogique) |
| 1 | LED verte + 1 LED rouge | |
| 2 | Résistances | **220 Ω** |
| 1 | Buzzer | actif ou passif |
| 1 | Breadboard + ~12 fils dupont | |
| 1 | Pipette ou petit arrosoir | pour tester |

**Bibliothèques : aucune.**

> 💧 **Plaque** : place-la **inclinée** (30°) pour que l'eau s'écoule. Garde l'électronique (module, Arduino, breadboard) **au sec**, seule la plaque est dehors. Les pistes s'oxydent avec le temps : essuie la plaque après usage.

## 5. Schéma de Câblage (le circuit)

### Règles de placement

1. **5V** → rail rouge (+), **GND** → rail bleu (−).
2. **Module du capteur** : **VCC → +**, **GND → −**, **AO → A0**. La plaque se branche sur le module avec ses 2 fils.
3. **LED** : **anode (patte longue, +)** → résistance 220 Ω → broche Arduino ; **cathode (patte courte, −)** → rail GND.
4. **Buzzer** : patte **+** → **D8**, autre patte → **GND**.

### Tableau de correspondance

| Composant | Broche du composant | Broche Arduino | Remarque |
|---|---|---|---|
| Module pluie | VCC | **5V** | |
| Module pluie | GND | **GND** | |
| Module pluie | AO (analogique) | **A0** | |
| LED verte + 220 Ω | Anode (via résistance) | **D4** | cathode → GND |
| LED rouge + 220 Ω | Anode (via résistance) | **D5** | cathode → GND |
| Buzzer | Patte + | **D8** | patte − → GND |

### Schéma ASCII

```text
      ☔ goutte
         │   plaque (30° d'inclinaison)
     ┌───▼────────────┐
     │ ║║║║║║║║║║║║║  │  pistes métalliques : l'eau les relie
     └────┬───┬───────┘
          └───┴── 2 fils vers le module

   Module : VCC → 5V,  GND → GND,  AO → A0

   D4 ──[220Ω]──►|── GND   (verte : sec)
   D5 ──[220Ω]──►|── GND   (rouge : pluie)
   D8 ──── (+) BUZZER (−) ── GND
```

## 6. Installation & Lancement

1. Ouvre `src/main.ino` dans l'**IDE Arduino**, **Arduino Uno**, **Port**, **Téléverser**.
2. Ouvre le **Moniteur Série** (9600 bauds). Pose une goutte d'eau sur la plaque, puis plusieurs : suis les messages.
3. **Réglage** : si ton capteur donne d'autres valeurs (certains modules sont inversés !), lis `valeurCapteur` avec `Serial.println` et adapte `SEUIL_HUMIDE` et `SEUIL_PLUIE`.
4. Place la plaque dehors à la prochaine averse : sonne-t-elle avant que tu ne sentes les gouttes ?

### 🧪 Pour l'animateur

```bash
make test-27
```

Les tests simulent une goutte isolée (rien), une averse d'une minute (3 bips, LED clignotante puis fixe, durée mesurée), une valeur qui hésite autour du seuil et une deuxième averse.

## 7. Pour aller plus loin (défis bonus)

1. **Qui est le plus rapide ?** Chronomètre le temps entre la 1ʳᵉ goutte et ton alerte. Combien de dixièmes de seconde ? Compare à ta réaction humaine (TP 06).
2. **Statistiques de pluie** : enregistre les dates, durées et nombre d'averses sur une semaine (ajoute un `Serial.println` formaté). Quelle est la durée moyenne d'une averse chez toi ?
