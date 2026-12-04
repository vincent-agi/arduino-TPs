// ============================================================
//  TP 24 - Le Simulateur de Phases de la Lune
//  Carte : Arduino Uno
//  Matériel : potentiomètre 10 kohms, écran LCD 16x2 I2C,
//             une maquette Terre / Lune / Soleil (carton, polystyrène)
//
//  Principe : la Lune tourne autour de la Terre en 29,53 jours
//  (un MOIS LUNAIRE). Selon sa position, nous voyons une partie plus
//  ou moins grande de sa face éclairée par le Soleil : ce sont les PHASES.
//  Tourne le potentiomètre pour faire avancer la Lune jour après jour :
//  l'écran affiche le jour du cycle, l'angle, le pourcentage éclairé,
//  le nom de la phase et le type de MARÉE.
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_POTENTIOMETRE = A0;

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float PERIODE_LUNAIRE_JOURS = 29.53;     // durée d'un cycle complet de phases (mois lunaire)
const int ZONE_MORTE = 3;
const unsigned long PERIODE_LECTURE_MS = 50;
const unsigned long ALTERNANCE_MS = 3000;      // la ligne 2 change toutes les 3 secondes (phase <-> marée)
const int NB_LECTURES = 8;
const int NB_PHASES = 8;

// ---------- 3. Variables ----------
int brutStable = 0;
float jourCycle = 0.0;               // jour du cycle, de 0 à 29,53 (0 = nouvelle lune)
float angleDegres = 0.0;             // angle Soleil - Terre - Lune, de 0° à 360°
int phaseActuelle = -1;
int phasePrecedenteSerie = -1;
unsigned long derniereLectureMs = 0;
bool afficherMaree = false;
unsigned long dernierChangementLigneMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Potentiomètre (0 à 1023) -> jour du cycle (0 à 29,53). C'est un produit en croix.
float potentiometreVersJour(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  return brut * PERIODE_LUNAIRE_JOURS / 1023.0;
}

// La Lune fait un tour complet (360°) en 29,53 jours : c'est une PROPORTIONNALITÉ.
//    angle = jour / 29,53 x 360      (≈ 12,2 degrés par jour)
float jourVersAngle(float jour) {
  return jour / PERIODE_LUNAIRE_JOURS * 360.0;
}

// POURCENTAGE DE LA FACE VISIBLE ÉCLAIRÉE (de 0 % à 100 %).
// Quand la Lune est du même côté que le Soleil (angle 0°) : face éclairée tournée vers l'autre côté -> 0 % (nouvelle lune).
// Quand elle est à l'opposé (180°) : face entièrement éclairée -> 100 % (pleine lune).
//      éclairée = (1 - cos(angle)) / 2 x 100
float illuminationPourcent(float angle) {
  float radians = angle * PI / 180.0;          // sin et cos travaillent en RADIANS
  return (1.0 - cos(radians)) / 2.0 * 100.0;
}

// Les 8 phases : on découpe le cercle en 8 parts de 45°, centrées sur 0°, 45°, 90°... 360°.
//   0 nouvelle lune - 1 premier croissant - 2 premier quartier - 3 gibbeuse croissante
//   4 pleine lune - 5 gibbeuse décroissante - 6 dernier quartier - 7 dernier croissant
int numeroPhase(float angle) {
  int numero = (int)((angle + 22.5) / 45.0);
  return numero % NB_PHASES;                   // 360° revient à la phase 0
}

const char* nomPhase(int numero) {
  if (numero == 0) return "Nouvelle lune";
  if (numero == 1) return "Premier croiss.";
  if (numero == 2) return "Premier quartier";
  if (numero == 3) return "Gibbeuse crois.";
  if (numero == 4) return "Pleine lune";
  if (numero == 5) return "Gibbeuse decr.";
  if (numero == 6) return "Dernier quartier";
  return "Dernier croiss.";
}

// MARÉES : l'attraction de la Lune ET du Soleil s'ajoutent quand ils sont alignés avec la Terre
// (nouvelle lune ou pleine lune) : marées de VIVE-EAU, les plus fortes. Aux quartiers, leurs
// effets se contrarient : marées de MORTE-EAU, les plus faibles.
// |cos(angle)| vaut 1 en nouvelle et pleine lune, 0 aux quartiers.
float forceMaree(float angle) {
  float c = cos(angle * PI / 180.0);
  if (c < 0) c = -c;                           // valeur absolue
  return c;
}

const char* typeMaree(float angle) {
  float force = forceMaree(angle);
  if (force >= 0.7) return "Vive-eau";
  if (force <= 0.3) return "Morte-eau";
  return "Moyenne";
}

// La Lune est "croissante" pendant la 1re moitié du cycle (de 0° à 180°), "décroissante" ensuite.
bool luneCroissante(float angle) {
  return angle < 180.0;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lirePotentiometre() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_POTENTIOMETRE);
  return somme / NB_LECTURES;
}

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEcran() {
  char texte[24];
  int jourDixiemes = (int)(jourCycle * 10 + 0.5);                     // 14,8 -> 148 -> "14.8"
  int pourcent = (int)(illuminationPourcent(angleDegres) + 0.5);
  snprintf(texte, sizeof(texte), "J%d.%d %3dd %3d%%", jourDixiemes / 10, jourDixiemes % 10, (int)(angleDegres + 0.5), pourcent);
  ecrireLigne(0, texte);
  if (afficherMaree) {
    snprintf(texte, sizeof(texte), "Maree:%s", typeMaree(angleDegres));
    ecrireLigne(1, texte);
  } else {
    ecrireLigne(1, nomPhase(phaseActuelle));
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  ecran.init();
  ecran.backlight();
  brutStable = lirePotentiometre();
  jourCycle = potentiometreVersJour(brutStable);
  angleDegres = jourVersAngle(jourCycle);
  phaseActuelle = numeroPhase(angleDegres);
  afficherEcran();
  Serial.println("Simulateur de phases de la Lune : tourne le potentiometre !");
}

void loop() {
  unsigned long maintenantMs = millis();

  // La ligne 2 alterne entre le nom de la phase et le type de marée.
  if (maintenantMs - dernierChangementLigneMs >= ALTERNANCE_MS) {
    dernierChangementLigneMs = maintenantMs;
    afficherMaree = !afficherMaree;
    redessiner = true;
  }

  // 1. ATTENTE : lecture toutes les 50 ms.
  if (maintenantMs - derniereLectureMs >= PERIODE_LECTURE_MS) {
    derniereLectureMs = maintenantMs;

    // 2. ACTION : on lit le potentiomètre.
    int brut = lirePotentiometre();
    int ecart = brut - brutStable;
    if (ecart < 0) ecart = -ecart;
    if (ecart > ZONE_MORTE) {
      brutStable = brut;
      redessiner = true;
    }

    // 3. TRAITEMENT : jour -> angle -> phase.
    jourCycle = potentiometreVersJour(brutStable);
    angleDegres = jourVersAngle(jourCycle);
    phaseActuelle = numeroPhase(angleDegres);

    // 4. RÉSULTAT : écran (seulement si ça a changé) et message quand la phase change.
    if (redessiner) {
      afficherEcran();
      redessiner = false;
    }
    if (phaseActuelle != phasePrecedenteSerie) {
      phasePrecedenteSerie = phaseActuelle;
      Serial.print(nomPhase(phaseActuelle));
      Serial.print(" - jour ");
      Serial.print(jourCycle, 1);
      Serial.print(", angle ");
      Serial.print(angleDegres, 0);
      Serial.print(" deg, ");
      Serial.print(illuminationPourcent(angleDegres), 0);
      Serial.print(" % eclairee, maree de ");
      Serial.println(typeMaree(angleDegres));
    }
  }
}
