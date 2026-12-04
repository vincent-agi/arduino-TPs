// ============================================================
//  TP 31 - L'Expérience d'Ératosthène (la circonférence de la Terre)
//  Carte : Arduino Uno
//  Matériel : potentiomètre 10 kohms, 1 bouton, écran LCD I2C,
//             + dehors : un bâton vertical (gnomon) et un mètre ruban
//
//  Histoire : vers -240, le savant grec Ératosthène remarque qu'à midi, le jour du
//  solstice d'été, le Soleil est exactement à la verticale à Syène (les rayons
//  éclairent le fond d'un puits) alors qu'à Alexandrie, 800 km plus au nord, un bâton
//  fait une petite ombre. Avec la géométrie, il en déduit la taille de la Terre !
//
//  Principe : on mesure l'ombre d'un bâton de 1 m à midi SOLAIRE dans deux villes.
//  L'angle du Soleil se calcule avec la trigonométrie (tangente). La différence
//  d'angle entre les deux villes est l'angle au centre de la Terre qui les sépare :
//        circonférence = 360 / angle x distance entre les villes   (proportionnalité)
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_POTENTIOMETRE = A0;     // sert à "taper" les nombres
const int PIN_BOUTON = 2;             // INPUT_PULLUP : valide le nombre choisi

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float HAUTEUR_GNOMON_CM = 100.0;       // le bâton fait 1 mètre (À ADAPTER si ton bâton est différent)
const float CIRCONFERENCE_REELLE_KM = 40075.0;   // valeur actuelle (à l'équateur), pour comparer
const float ANGLE_MIN_DEGRES = 0.5;          // en dessous, les deux ombres sont trop proches pour conclure
const int ZONE_MORTE = 3;
const unsigned long PERIODE_LECTURE_MS = 50;
const unsigned long ANTI_REBOND_MS = 300;
const unsigned long ALTERNANCE_MS = 3000;
const int NB_LECTURES = 8;

// Les étapes de l'expérience
const int ETAPE_OMBRE_A = 0;        // on entre l'ombre du bâton dans la ville A
const int ETAPE_OMBRE_B = 1;        // puis dans la ville B
const int ETAPE_DISTANCE = 2;       // puis la distance entre les deux villes
const int ETAPE_RESULTAT = 3;       // le calcul !

// ---------- 3. Variables ----------
int etape = ETAPE_OMBRE_A;
int brutStable = 0;
float ombreACm = 0.0, ombreBCm = 0.0, distanceKm = 0.0;
float valeurEnCours = 0.0;            // la valeur que le potentiomètre propose en ce moment
float circonferenceKm = 0.0;
float deltaAngle = 0.0;
bool resultatValide = false;
bool afficherEcart = false;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0, derniereLectureMs = 0, dernierChangementMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Potentiomètre -> ombre en cm, de 0 à 200 cm par pas de 0,5 cm.
float potentiometreVersOmbreCm(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  int pas = (int)((long)brut * 401 / 1024);        // de 0 à 400
  return pas * 0.5;
}

// Potentiomètre -> distance en km, de 0 à 1500 km par pas de 10 km.
float potentiometreVersDistanceKm(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  int pas = (int)((long)brut * 151 / 1024);        // de 0 à 150
  return pas * 10.0;
}

// ANGLE DU SOLEIL au-dessus de la verticale : dans le triangle rectangle formé par le bâton,
// son ombre et le rayon de soleil :   tan(angle) = côté opposé / côté adjacent = ombre / hauteur
// donc  angle = arctan(ombre / hauteur)   (en radians), converti en degrés (x 180 / PI).
float angleSoleilDegres(float ombreCm, float hauteurCm) {
  return atan2(ombreCm, hauteurCm) * 180.0 / PI;
}

// La différence entre les deux angles = l'angle au CENTRE de la Terre entre les deux villes
// (deux droites verticales + des rayons de soleil parallèles : angles correspondants !).
float differenceAngles(float angleA, float angleB) {
  float d = angleA - angleB;
  if (d < 0) d = -d;
  return d;
}

// PROPORTIONNALITÉ : si un arc de cercle de distance D correspond à un angle de "delta" degrés,
// alors le cercle entier (360°) mesure :   circonférence = 360 x D / delta
float circonferenceTerreKm(float deltaDegres, float distanceEntreVillesKm) {
  if (deltaDegres < ANGLE_MIN_DEGRES) return 0.0;      // impossible de conclure
  return 360.0 * distanceEntreVillesKm / deltaDegres;
}

// Écart avec la valeur réelle, en pourcentage.
float ecartPourcent(float mesure, float reference) {
  return (mesure - reference) / reference * 100.0;
}

// Rayon de la Terre à partir de la circonférence :  C = 2 x PI x R  donc  R = C / (2 PI)
float rayonDepuisCirconference(float circonference) {
  return circonference / (2.0 * PI);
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

void calculerResultat() {
  float angleA = angleSoleilDegres(ombreACm, HAUTEUR_GNOMON_CM);
  float angleB = angleSoleilDegres(ombreBCm, HAUTEUR_GNOMON_CM);
  deltaAngle = differenceAngles(angleA, angleB);
  circonferenceKm = circonferenceTerreKm(deltaAngle, distanceKm);
  resultatValide = (circonferenceKm > 0.0);
  Serial.println("--- Resultat ---");
  Serial.print("Angle A = "); Serial.print(angleA, 2); Serial.println(" deg (arctan(ombre / hauteur))");
  Serial.print("Angle B = "); Serial.print(angleB, 2); Serial.println(" deg");
  Serial.print("Difference = "); Serial.print(deltaAngle, 2); Serial.println(" deg");
  if (resultatValide) {
    Serial.print("Circonference = 360 x ");
    Serial.print(distanceKm, 0);
    Serial.print(" / ");
    Serial.print(deltaAngle, 2);
    Serial.print(" = ");
    Serial.print(circonferenceKm, 0);
    Serial.println(" km");
    Serial.print("Rayon de la Terre : ");
    Serial.print(rayonDepuisCirconference(circonferenceKm), 0);
    Serial.print(" km | ecart avec la valeur reelle : ");
    Serial.print(ecartPourcent(circonferenceKm, CIRCONFERENCE_REELLE_KM), 1);
    Serial.println(" %");
  } else {
    Serial.println("Les deux ombres sont presque egales : impossible de calculer. Choisis deux villes plus eloignees !");
  }
}

void afficherEcran() {
  char texte[24];
  if (etape == ETAPE_OMBRE_A || etape == ETAPE_OMBRE_B) {
    snprintf(texte, sizeof(texte), "Ombre ville %c :", etape == ETAPE_OMBRE_A ? 'A' : 'B');
    ecrireLigne(0, texte);
    int dixiemes = (int)(valeurEnCours * 10 + 0.5);
    snprintf(texte, sizeof(texte), "%d.%d cm  [OK]", dixiemes / 10, dixiemes % 10);
    ecrireLigne(1, texte);
  } else if (etape == ETAPE_DISTANCE) {
    ecrireLigne(0, "Distance A-B :");
    snprintf(texte, sizeof(texte), "%d km  [OK]", (int)(valeurEnCours + 0.5));
    ecrireLigne(1, texte);
  } else if (!resultatValide) {
    ecrireLigne(0, "Impossible !");
    ecrireLigne(1, "Ombres egales");
  } else {
    snprintf(texte, sizeof(texte), "Terre:%ld km", (long)(circonferenceKm + 0.5));
    ecrireLigne(0, texte);
    if (afficherEcart) {
      int ecartDixiemes = (int)(ecartPourcent(circonferenceKm, CIRCONFERENCE_REELLE_KM) * 10);
      int absolu = ecartDixiemes < 0 ? -ecartDixiemes : ecartDixiemes;
      snprintf(texte, sizeof(texte), "Ecart: %c%d.%d %%", ecartDixiemes < 0 ? '-' : '+', absolu / 10, absolu % 10);
    } else {
      int dixiemes = (int)(deltaAngle * 10 + 0.5);
      snprintf(texte, sizeof(texte), "Angle: %d.%d deg", dixiemes / 10, dixiemes % 10);
    }
    ecrireLigne(1, texte);
  }
}

void mettreAJourValeur() {
  if (etape == ETAPE_OMBRE_A || etape == ETAPE_OMBRE_B) valeurEnCours = potentiometreVersOmbreCm(brutStable);
  else if (etape == ETAPE_DISTANCE) valeurEnCours = potentiometreVersDistanceKm(brutStable);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  brutStable = lirePotentiometre();
  etape = ETAPE_OMBRE_A;
  mettreAJourValeur();
  afficherEcran();
  Serial.println("Experience d'Eratosthene : regle l'ombre avec le potentiometre, valide avec le bouton.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton : valide la valeur en cours et passe à l'étape suivante.
  int bouton = digitalRead(PIN_BOUTON);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    if (etape == ETAPE_OMBRE_A) { ombreACm = valeurEnCours; etape = ETAPE_OMBRE_B; }
    else if (etape == ETAPE_OMBRE_B) { ombreBCm = valeurEnCours; etape = ETAPE_DISTANCE; }
    else if (etape == ETAPE_DISTANCE) { distanceKm = valeurEnCours; etape = ETAPE_RESULTAT; calculerResultat(); dernierChangementMs = maintenantMs; afficherEcart = false; }
    else { etape = ETAPE_OMBRE_A; }                 // un appui dans le résultat : on recommence
    mettreAJourValeur();
    redessiner = true;
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE puis 2. ACTION : lecture du potentiomètre toutes les 50 ms.
  if (maintenantMs - derniereLectureMs >= PERIODE_LECTURE_MS) {
    derniereLectureMs = maintenantMs;
    int brut = lirePotentiometre();
    int ecart = brut - brutStable;
    if (ecart < 0) ecart = -ecart;
    if (ecart > ZONE_MORTE) {
      brutStable = brut;
      if (etape != ETAPE_RESULTAT) {
        float avant = valeurEnCours;
        mettreAJourValeur();                       // 3. TRAITEMENT : brut -> nombre
        if (valeurEnCours != avant) redessiner = true;
      }
    }
  }

  // Dans le résultat, l'écran alterne entre l'angle et l'écart avec la valeur réelle.
  if (etape == ETAPE_RESULTAT && resultatValide && maintenantMs - dernierChangementMs >= ALTERNANCE_MS) {
    dernierChangementMs = maintenantMs;
    afficherEcart = !afficherEcart;
    redessiner = true;
  }

  // 4. RÉSULTAT : écran.
  if (redessiner) {
    redessiner = false;
    afficherEcran();
  }
}
