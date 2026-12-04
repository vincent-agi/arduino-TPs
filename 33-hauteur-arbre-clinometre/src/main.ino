// ============================================================
//  TP 33 - La Hauteur d'un Arbre (clinomètre + trigonométrie)
//  Carte : Arduino Uno
//  Matériel : accéléromètre MPU-6050 (GY-521), capteur à ultrasons HC-SR04,
//             1 bouton, écran LCD I2C, une petite planche pour tenir le tout
//
//  Principe : on ne peut pas monter en haut d'un arbre avec un mètre ! Mais avec la
//  trigonométrie, on peut mesurer sa hauteur depuis le sol :
//    1) on vise le TRONC à l'horizontale : le HC-SR04 donne la distance d ;
//    2) on vise le SOMMET : le MPU-6050 donne l'angle (comme un clinomètre) ;
//    3) hauteur de l'arbre = d x tan(angle) + hauteur des yeux
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
//  (le MPU-6050 se lit directement avec "Wire", sans bibliothèque)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_TRIG = 9;
const int PIN_ECHO = 10;
const int PIN_BOUTON = 2;           // INPUT_PULLUP : valide chaque étape

const int ADRESSE_MPU = 0x68;
const int REGISTRE_ALIMENTATION = 0x6B;
const int REGISTRE_ACCEL_X = 0x3B;

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float HAUTEUR_YEUX_M = 1.50;               // hauteur de l'appareil au-dessus du sol (À MESURER !)
const float UNITES_PAR_G = 16384.0;              // sensibilité du MPU-6050 (±2 g) : 16384 pour 1 g
const float VITESSE_SON_CM_PAR_US = 0.0343;
const unsigned long DELAI_MAX_ECHO_US = 30000;
const float DISTANCE_MIN_CM = 30.0;
const float DISTANCE_MAX_CM = 400.0;             // le HC-SR04 voit jusqu'à ~ 4 m : on se place à moins de 4 m de l'arbre
const float ANGLE_HORIZONTAL_MAX_DEG = 5.0;      // pour mesurer la distance, il faut viser à l'horizontale (± 5°)
const float ANGLE_SOMMET_MIN_DEG = 5.0;
const float ANGLE_SOMMET_MAX_DEG = 85.0;
const int NB_MESURES = 10;                        // on moyenne 10 mesures à chaque validation
const unsigned long PERIODE_AFFICHAGE_MS = 250;
const unsigned long ANTI_REBOND_MS = 300;
const unsigned long DUREE_MESSAGE_MS = 1800;

// Les étapes
const int ETAPE_DISTANCE = 0;       // viser le tronc à l'horizontale
const int ETAPE_SOMMET = 1;         // viser le sommet
const int ETAPE_RESULTAT = 2;

// ---------- 3. Variables ----------
int etape = ETAPE_DISTANCE;
float elevationDeg = 0.0;           // angle de visée actuel (0° = horizontal, 90° = vertical)
float distanceCm = -1.0;            // distance actuelle (-1 = pas d'écho)
float distanceMemoriseeM = 0.0;
float angleSommetDeg = 0.0;
float hauteurArbreM = 0.0;
bool mpuOk = true;
unsigned long debutMessageMs = 0;
const char* messageTemporaire = "";
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0, dernierAffichageMs = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

int16_t assembler16Bits(int octetHaut, int octetBas) {
  return (int16_t)((octetHaut << 8) | octetBas);
}

// ANGLE D'ÉLÉVATION de la visée : l'accéléromètre mesure la pesanteur (1 g vers le bas).
// Quand on lève le nez de l'appareil d'un angle α, la pesanteur se projette sur l'axe de visée (x) :
//        a_x / norme = sin(α)      donc      α = arcsin(a_x / norme)
// (la norme ne dépend pas de l'orientation : c'est Pythagore en 3D, voir TP 10).
float elevationDegres(float ax, float ay, float az) {
  float norme = sqrt(ax * ax + ay * ay + az * az);
  if (norme < 0.5) return 0.0;                     // mesure absurde
  float rapport = ax / norme;
  if (rapport > 1.0) rapport = 1.0;
  if (rapport < -1.0) rapport = -1.0;
  return asin(rapport) * 180.0 / PI;
}

// Durée de l'écho -> distance en cm (distance = vitesse x temps / 2).
float dureeVersDistanceCm(unsigned long dureeUs) {
  if (dureeUs == 0) return -1.0;
  return dureeUs * VITESSE_SON_CM_PAR_US / 2.0;
}

// TRIGONOMÉTRIE dans le triangle rectangle (œil - pied de l'arbre - sommet) :
//        tan(α) = côté opposé / côté adjacent = (hauteur au-dessus des yeux) / d
//        donc   hauteur au-dessus des yeux = d x tan(α)    et    hauteur de l'arbre = d x tan(α) + hauteur des yeux
float hauteurObjetM(float distanceM, float angleDegres, float hauteurYeuxM) {
  float angleRadians = angleDegres * PI / 180.0;
  return distanceM * tan(angleRadians) + hauteurYeuxM;
}

bool distanceUtilisable(float cm) { return cm >= DISTANCE_MIN_CM && cm <= DISTANCE_MAX_CM; }
bool viseeHorizontale(float angleDegres) {
  return angleDegres >= -ANGLE_HORIZONTAL_MAX_DEG && angleDegres <= ANGLE_HORIZONTAL_MAX_DEG;
}
bool angleSommetValable(float angleDegres) {
  return angleDegres >= ANGLE_SOMMET_MIN_DEG && angleDegres <= ANGLE_SOMMET_MAX_DEG;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

void reveillerMpu() {
  Wire.beginTransmission(ADRESSE_MPU);
  Wire.write(REGISTRE_ALIMENTATION);
  Wire.write(0);
  Wire.endTransmission(true);
}

// Lit l'accélération (en g) sur les 3 axes. Renvoie false si le MPU ne répond pas.
bool lireAcceleration(float* x, float* y, float* z) {
  Wire.beginTransmission(ADRESSE_MPU);
  Wire.write(REGISTRE_ACCEL_X);
  Wire.endTransmission(false);
  Wire.requestFrom(ADRESSE_MPU, 14, true);
  if (Wire.available() < 14) return false;
  int axH = Wire.read(); int axL = Wire.read();     // un octet à la fois : l'ordre des lectures compte !
  int ayH = Wire.read(); int ayL = Wire.read();
  int azH = Wire.read(); int azL = Wire.read();
  for (int i = 0; i < 8; i++) Wire.read();
  *x = assembler16Bits(axH, axL) / UNITES_PAR_G;
  *y = assembler16Bits(ayH, ayL) / UNITES_PAR_G;
  *z = assembler16Bits(azH, azL) / UNITES_PAR_G;
  return true;
}

float mesurerDistanceBruteCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  return dureeVersDistanceCm(pulseIn(PIN_ECHO, HIGH, DELAI_MAX_ECHO_US));
}

// Mesure l'angle en moyennant NB_MESURES lectures (pour lisser les petites tremblotes de la main).
float mesurerElevationMoyenne() {
  float somme = 0; int n = 0;
  for (int i = 0; i < NB_MESURES; i++) {
    float x, y, z;
    if (lireAcceleration(&x, &y, &z)) { somme = somme + elevationDegres(x, y, z); n = n + 1; }
  }
  mpuOk = (n > 0);
  return n > 0 ? somme / n : 0.0;
}

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEcran(unsigned long maintenantMs) {
  char texte[24];
  if (!mpuOk) { ecrireLigne(0, "MPU-6050 absent"); ecrireLigne(1, "Verifie SDA/SCL"); return; }
  if (messageTemporaire[0] != '\0' && maintenantMs - debutMessageMs < DUREE_MESSAGE_MS) {
    ecrireLigne(0, messageTemporaire);
    ecrireLigne(1, "");
    return;
  }
  messageTemporaire = "";
  int angle = (int)(elevationDeg + (elevationDeg >= 0 ? 0.5 : -0.5));
  if (etape == ETAPE_DISTANCE) {
    ecrireLigne(0, "1) Vise le tronc");
    if (distanceCm < 0) snprintf(texte, sizeof(texte), "a=%d  d=?", angle);
    else snprintf(texte, sizeof(texte), "a=%d d=%dcm", angle, (int)(distanceCm + 0.5));
    ecrireLigne(1, texte);
  } else if (etape == ETAPE_SOMMET) {
    snprintf(texte, sizeof(texte), "2) Vise le haut");
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "angle=%d  d=%d.%dm", angle, (int)distanceMemoriseeM, (int)(distanceMemoriseeM * 10 + 0.5) % 10);
    ecrireLigne(1, texte);
  } else {
    int dixiemes = (int)(hauteurArbreM * 10 + 0.5);
    snprintf(texte, sizeof(texte), "Hauteur:%d.%d m", dixiemes / 10, dixiemes % 10);
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "d=%d.%dm a=%ddeg", (int)distanceMemoriseeM, (int)(distanceMemoriseeM * 10 + 0.5) % 10, (int)(angleSommetDeg + 0.5));
    ecrireLigne(1, texte);
  }
}

void afficherMessage(const char* texte, unsigned long maintenantMs) {
  messageTemporaire = texte;
  debutMessageMs = maintenantMs;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  Wire.begin();
  reveillerMpu();
  ecran.init();
  ecran.backlight();
  Serial.println("Hauteur d'un arbre : 1) vise le tronc a l'horizontale, bouton ; 2) vise le sommet, bouton.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : on lit l'angle et la distance 4 fois par seconde.
  if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    if (etape != ETAPE_RESULTAT) {
      elevationDeg = mesurerElevationMoyenne();
      if (etape == ETAPE_DISTANCE) distanceCm = mesurerDistanceBruteCm();
    }
    afficherEcran(maintenantMs);
  }

  // Bouton (appuyé = LOW) : valide l'étape.
  int bouton = digitalRead(PIN_BOUTON);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;

    if (etape == ETAPE_DISTANCE) {
      // 3. TRAITEMENT : on ne valide que si on vise bien à l'horizontale, avec une distance exploitable.
      elevationDeg = mesurerElevationMoyenne();
      if (!viseeHorizontale(elevationDeg)) {
        afficherMessage("Vise l'horizont.", maintenantMs);
      } else {
        float somme = 0; int n = 0;
        for (int i = 0; i < NB_MESURES; i++) { float d = mesurerDistanceBruteCm(); if (distanceUtilisable(d)) { somme = somme + d; n = n + 1; } }
        if (n == 0) {
          afficherMessage("Hors de portee", maintenantMs);     // trop près (< 30 cm) ou trop loin (> 4 m)
        } else {
          distanceMemoriseeM = somme / n / 100.0;                  // cm -> m
          etape = ETAPE_SOMMET;
          Serial.print("Distance a l'arbre : "); Serial.print(distanceMemoriseeM, 2); Serial.println(" m");
        }
      }
    } else if (etape == ETAPE_SOMMET) {
      angleSommetDeg = mesurerElevationMoyenne();
      if (!angleSommetValable(angleSommetDeg)) {
        afficherMessage("Vise le sommet", maintenantMs);
      } else {
        // 4. RÉSULTAT
        hauteurArbreM = hauteurObjetM(distanceMemoriseeM, angleSommetDeg, HAUTEUR_YEUX_M);
        etape = ETAPE_RESULTAT;
        Serial.print("Angle du sommet : "); Serial.print(angleSommetDeg, 1); Serial.println(" deg");
        Serial.print("Hauteur = "); Serial.print(distanceMemoriseeM, 2); Serial.print(" x tan(");
        Serial.print(angleSommetDeg, 1); Serial.print(") + "); Serial.print(HAUTEUR_YEUX_M, 2);
        Serial.print(" = "); Serial.print(hauteurArbreM, 1); Serial.println(" m");
      }
    } else {
      etape = ETAPE_DISTANCE;                                      // un appui dans le résultat : on recommence
    }
    dernierAffichageMs = 0;
  }
  boutonPrecedent = bouton;
}
