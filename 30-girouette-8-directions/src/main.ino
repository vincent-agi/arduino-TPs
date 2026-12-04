// ============================================================
//  TP 30 - La Girouette à 8 Directions
//  Carte : Arduino Uno
//  Matériel : 8 capteurs reed (interrupteurs magnétiques) disposés en cercle,
//             8 résistances de valeurs différentes, 1 résistance de 10 kohms,
//             1 aimant fixé sous la girouette, écran LCD I2C
//
//  Principe : la girouette tourne et pointe vers l'endroit D'OÙ VIENT le vent.
//  L'aimant fermera un des 8 reeds. Chaque reed est relié à une résistance
//  différente : l'Arduino mesure la tension d'un PONT DIVISEUR et reconnaît ainsi
//  quel reed est fermé, donc la direction. Une seule broche suffit pour les 8 !
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>
#include <string.h>

// ---------- 1. Les broches ----------
const int PIN_GIROUETTE = A0;      // tension du pont diviseur

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const int NB_DIRECTIONS = 8;
const float RESISTANCE_FIXE_OHMS = 10000.0;     // la résistance de 10 kohms reliée au 5 V
// Résistance en série avec chaque reed, de la direction 0 (Nord) à la direction 7 (Nord-Ouest), en ohms.
const float RESISTANCES_REED[NB_DIRECTIONS] = {1000.0, 2200.0, 3300.0, 4700.0, 6800.0, 10000.0, 22000.0, 47000.0};
const int BRUT_AUCUN_REED = 950;                // aucun reed fermé : la tension monte à 5 V (valeur ~ 1023)
const int BRUT_COURT_CIRCUIT = 15;
const unsigned long STABLE_MS = 300;            // la direction doit rester la même 300 ms avant d'être affichée
const unsigned long PERIODE_LECTURE_MS = 50;

const char* NOMS[NB_DIRECTIONS] = {"Nord", "Nord-Est", "Est", "Sud-Est", "Sud", "Sud-Ouest", "Ouest", "Nord-Ouest"};
const char* CODES[NB_DIRECTIONS] = {"N", "NE", "E", "SE", "S", "SO", "O", "NO"};

// ---------- 3. Variables ----------
int directionAffichee = -1;        // -1 = pas de direction connue
int directionCandidate = -1;
unsigned long debutCandidateMs = 0;
unsigned long derniereLectureMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// PONT DIVISEUR :  5 V ──[ 10 kohms ]──┬──[ reed + résistance Rx ]── GND
//                                      └── A0
// brut = 1023 x Rx / (10 000 + Rx).  Chaque direction a un Rx différent, donc une valeur différente.
int brutAttendu(int direction) {
  float rx = RESISTANCES_REED[direction];
  return (int)(1023.0 * rx / (RESISTANCE_FIXE_OHMS + rx) + 0.5);
}

// Reconnaît la direction : celle dont la valeur attendue est la plus proche de la mesure.
// Renvoie -1 si aucun reed n'est fermé (aimant entre deux reeds) ou en cas de court-circuit.
int reconnaitreDirection(int brut) {
  if (brut >= BRUT_AUCUN_REED || brut <= BRUT_COURT_CIRCUIT) return -1;
  int meilleure = 0;
  int plusPetitEcart = 9999;
  for (int d = 0; d < NB_DIRECTIONS; d++) {
    int ecart = brut - brutAttendu(d);
    if (ecart < 0) ecart = -ecart;
    if (ecart < plusPetitEcart) { plusPetitEcart = ecart; meilleure = d; }
  }
  return meilleure;
}

// Angle de la direction, en degrés, dans le sens des aiguilles d'une montre depuis le Nord :
// 8 directions, un tour = 360° : chaque direction est séparée de 360 / 8 = 45°.
int angleDeLaDirection(int direction) {
  return direction * (360 / NB_DIRECTIONS);
}

// La girouette indique D'OÙ vient le vent. Le vent souffle donc vers la direction OPPOSÉE,
// à 180° = 4 directions plus loin sur la rose des vents.
int directionVersLaquelleSouffle(int directionDOuVient) {
  return (directionDOuVient + NB_DIRECTIONS / 2) % NB_DIRECTIONS;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEcran() {
  char texte[24];
  if (directionAffichee < 0) {
    ecrireLigne(0, "Direction ?");
    ecrireLigne(1, "Aimant entre 2");
    return;
  }
  snprintf(texte, sizeof(texte), "Vent: %s", NOMS[directionAffichee]);
  ecrireLigne(0, texte);
  snprintf(texte, sizeof(texte), "%d deg > %s", angleDeLaDirection(directionAffichee), CODES[directionVersLaquelleSouffle(directionAffichee)]);
  ecrireLigne(1, texte);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  ecran.init();
  ecran.backlight();
  afficherEcran();
  Serial.println("Girouette prete. Tourne-la !");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : une lecture toutes les 50 ms.
  if (maintenantMs - derniereLectureMs >= PERIODE_LECTURE_MS) {
    derniereLectureMs = maintenantMs;
    int direction = reconnaitreDirection(analogRead(PIN_GIROUETTE));

    // 3. TRAITEMENT : la direction doit rester la même pendant 300 ms (l'aimant passe entre 2 reeds en tournant).
    if (direction != directionCandidate) {
      directionCandidate = direction;
      debutCandidateMs = maintenantMs;
    } else if (direction != directionAffichee && maintenantMs - debutCandidateMs >= STABLE_MS) {
      directionAffichee = direction;
      redessiner = true;
      // 4. RÉSULTAT
      if (directionAffichee >= 0) {
        Serial.print("Le vent vient du ");
        Serial.print(NOMS[directionAffichee]);
        Serial.print(" (");
        Serial.print(angleDeLaDirection(directionAffichee));
        Serial.print(" degres) et souffle vers le ");
        Serial.println(NOMS[directionVersLaquelleSouffle(directionAffichee)]);
      }
    }
  }

  if (redessiner) {
    redessiner = false;
    afficherEcran();
  }
}
