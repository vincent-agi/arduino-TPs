// ============================================================
//  TP 39 - Le Podomètre de la Sortie
//  Carte : Arduino Uno
//  Matériel : accéléromètre MPU-6050 (GY-521), 1 potentiomètre 10 kohms,
//             1 bouton, écran LCD I2C, pile 9 V (pour marcher avec)
//
//  Principe : à chaque pas, ton corps reçoit un petit "choc" : l'accéléromètre le sent
//  comme un pic d'accélération. En comptant les pics, on compte les PAS ! Avec la longueur
//  d'une foulée, on en déduit la distance parcourue, la vitesse et l'énergie dépensée.
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
//  (le MPU-6050 se lit avec "Wire", sans bibliothèque)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_POTENTIOMETRE = A0;        // règle la longueur de ta foulée
const int PIN_BOUTON_RAZ = 2;            // remet tout à zéro (INPUT_PULLUP)

const int ADRESSE_MPU = 0x68;
const int REGISTRE_ALIMENTATION = 0x6B;
const int REGISTRE_ACCEL_X = 0x3B;
const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float UNITES_PAR_G = 16384.0;
const unsigned long PERIODE_MESURE_MS = 20;            // 50 mesures par seconde
const float SEUIL_PAS_G = 0.20;                        // un pas = un pic d'au moins 0,20 g au-dessus de la valeur "calme"
const float SEUIL_RETOUR_G = 0.10;                     // il faut redescendre sous 0,10 g avant de compter un nouveau pas (hystérésis)
const unsigned long PAUSE_MIN_ENTRE_PAS_MS = 280;      // on ne marche pas à plus de ~ 215 pas/minute
const unsigned long PAUSE_MAX_ENTRE_PAS_MS = 2000;     // au-delà de 2 s : on s'est arrêté
const float COEFF_SUIVI = 0.01;                        // la valeur "calme" suit lentement l'orientation du boîtier
const int NB_INTERVALLES_CADENCE = 5;                  // la cadence est la moyenne des 5 derniers intervalles
const float FOULEE_MIN_CM = 40.0;
const float FOULEE_MAX_CM = 100.0;
const float POIDS_KG = 45.0;                           // ton poids : sert aux calories
const float KCAL_PAR_KG_PAR_KM = 0.9;                  // marcher 1 km dépense environ 0,9 kcal par kg
const unsigned long ALTERNANCE_MS = 3000;
const unsigned long ANTI_REBOND_MS = 300;

// ---------- 3. Variables ----------
float referenceG = 1.0;                  // norme de l'accélération "au calme" (≈ 1 g)
bool pasPossible = true;                 // false juste après un pas, tant qu'on n'est pas redescendu sous le seuil de retour
long nbPas = 0;
unsigned long dernierPasMs = 0;
int intervalles[NB_INTERVALLES_CADENCE];
int nbIntervalles = 0;
int indexIntervalle = 0;
float fouleeCm = 65.0;
unsigned long debutMs = 0;
unsigned long derniereMesureMs = 0, dernierChangementMs = 0, dernierAppuiMs = 0;
int page = 0;
int boutonPrecedent = HIGH;
bool mpuOk = true;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

int16_t assembler16Bits(int octetHaut, int octetBas) {
  return (int16_t)((octetHaut << 8) | octetBas);
}

// Norme 3D : racine(x² + y² + z²) : indépendante de l'orientation du boîtier (poche, sac, ceinture).
float calculerNormeG(float x, float y, float z) {
  return sqrt(x * x + y * y + z * z);
}

// Potentiomètre -> longueur de la foulée en cm (40 à 100 cm).
float potentiometreVersFoulee(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  return FOULEE_MIN_CM + (float)((long)brut * 61 / 1024);
}

// Distance parcourue = nombre de pas x longueur d'un pas   (en mètres).
float distanceMetres(long pas, float fouleeEnCm) {
  return pas * fouleeEnCm / 100.0;
}

// Cadence = nombre de pas par minute.  Un pas toutes les 600 ms = 100 pas par minute (60 000 / 600).
float cadencePasParMinute(float intervalleMoyenMs) {
  if (intervalleMoyenMs <= 0.0) return 0.0;
  return 60000.0 / intervalleMoyenMs;
}

// Vitesse (en km/h) = cadence x foulée.   pas/min x m/pas = m/min  ->  x 60 / 1000 = km/h.
float vitesseKmh(float cadence, float fouleeEnCm) {
  return cadence * (fouleeEnCm / 100.0) * 60.0 / 1000.0;
}

// Énergie dépensée : environ 0,9 kcal par kg et par km.
float calories(float distanceKm, float poidsKg) {
  return distanceKm * poidsKg * KCAL_PAR_KG_PAR_KM;
}

float moyenneIntervalles(const int valeurs[], int nombre) {
  if (nombre <= 0) return 0.0;
  long somme = 0;
  for (int i = 0; i < nombre; i++) somme = somme + valeurs[i];
  return (float)somme / nombre;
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

bool lireAcceleration(float* x, float* y, float* z) {
  Wire.beginTransmission(ADRESSE_MPU);
  Wire.write(REGISTRE_ACCEL_X);
  Wire.endTransmission(false);
  Wire.requestFrom(ADRESSE_MPU, 14, true);
  if (Wire.available() < 14) return false;
  int axH = Wire.read(); int axL = Wire.read();
  int ayH = Wire.read(); int ayL = Wire.read();
  int azH = Wire.read(); int azL = Wire.read();
  for (int i = 0; i < 8; i++) Wire.read();
  *x = assembler16Bits(axH, axL) / UNITES_PAR_G;
  *y = assembler16Bits(ayH, ayL) / UNITES_PAR_G;
  *z = assembler16Bits(azH, azL) / UNITES_PAR_G;
  return true;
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
  float distanceKm = distanceMetres(nbPas, fouleeCm) / 1000.0;
  if (page == 0) {
    snprintf(texte, sizeof(texte), "Pas: %ld", nbPas);
    ecrireLigne(0, texte);
    int centiemes = (int)(distanceKm * 100 + 0.5);
    snprintf(texte, sizeof(texte), "Dist: %d.%02d km", centiemes / 100, centiemes % 100);
    ecrireLigne(1, texte);
  } else {
    unsigned long minutes = (maintenantMs - debutMs) / 60000UL;
    snprintf(texte, sizeof(texte), "Temps %lu min", minutes);
    ecrireLigne(0, texte);
    float cadence = (maintenantMs - dernierPasMs < PAUSE_MAX_ENTRE_PAS_MS) ? cadencePasParMinute(moyenneIntervalles(intervalles, nbIntervalles)) : 0.0;
    int dixiemes = (int)(vitesseKmh(cadence, fouleeCm) * 10 + 0.5);
    snprintf(texte, sizeof(texte), "%d.%dkm/h %dkcal", dixiemes / 10, dixiemes % 10, (int)(calories(distanceKm, POIDS_KG) + 0.5));
    ecrireLigne(1, texte);
  }
}

void remettreAZero(unsigned long maintenantMs) {
  nbPas = 0; nbIntervalles = 0; indexIntervalle = 0; debutMs = maintenantMs; dernierPasMs = 0; pasPossible = true;
  redessiner = true;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON_RAZ, INPUT_PULLUP);
  Wire.begin();
  reveillerMpu();
  ecran.init();
  ecran.backlight();
  remettreAZero(millis());
  afficherEcran(millis());
  Serial.println("Podometre pret. Mets-le a la ceinture et marche !");
}

void loop() {
  unsigned long maintenantMs = millis();

  int bouton = digitalRead(PIN_BOUTON_RAZ);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    remettreAZero(maintenantMs);
    Serial.println("Compteurs remis a zero.");
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE puis 2. ACTION : 50 mesures par seconde.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    float x, y, z;
    bool mpuAvant = mpuOk;
    mpuOk = lireAcceleration(&x, &y, &z);
    if (mpuOk != mpuAvant) redessiner = true;       // le MPU vient d'apparaître ou de disparaître : on met l'écran à jour
    if (mpuOk) {
      // 3. TRAITEMENT : écart entre la norme mesurée et la valeur "calme". Un pas = un pic.
      float norme = calculerNormeG(x, y, z);
      float ecart = norme - referenceG;
      if (ecart < 0) ecart = -ecart;
      if (ecart < SEUIL_RETOUR_G) {
        pasPossible = true;                                             // on est redescendu : un nouveau pas peut être compté
        referenceG = referenceG + COEFF_SUIVI * (norme - referenceG);   // la valeur calme suit doucement l'orientation
      }
      if (ecart >= SEUIL_PAS_G && pasPossible && maintenantMs - dernierPasMs >= PAUSE_MIN_ENTRE_PAS_MS) {
        pasPossible = false;
        if (nbPas > 0 && maintenantMs - dernierPasMs < PAUSE_MAX_ENTRE_PAS_MS) {
          intervalles[indexIntervalle] = (int)(maintenantMs - dernierPasMs);
          indexIntervalle = (indexIntervalle + 1) % NB_INTERVALLES_CADENCE;
          if (nbIntervalles < NB_INTERVALLES_CADENCE) nbIntervalles = nbIntervalles + 1;
        } else {
          nbIntervalles = 0;                                            // on repart d'un arrêt : la cadence repart de zéro
        }
        dernierPasMs = maintenantMs;
        nbPas = nbPas + 1;
        redessiner = true;
      }
    }
    // La foulée suit le potentiomètre.
    float nouvelleFoulee = potentiometreVersFoulee(analogRead(PIN_POTENTIOMETRE));
    if (nouvelleFoulee != fouleeCm) { fouleeCm = nouvelleFoulee; redessiner = true; }
  }

  // 4. RÉSULTAT : l'écran alterne entre "pas + distance" et "temps + vitesse + calories".
  if (maintenantMs - dernierChangementMs >= ALTERNANCE_MS) {
    dernierChangementMs = maintenantMs;
    page = 1 - page;
    redessiner = true;
  }
  if (redessiner || page == 1) {
    redessiner = false;
    afficherEcran(maintenantMs);
  }
}
