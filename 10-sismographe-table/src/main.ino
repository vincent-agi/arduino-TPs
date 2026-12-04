// ============================================================
//  TP 10 - Le Sismographe de Table
//  Carte : Arduino Uno (ou MKR WiFi 1010 : seul le câblage I2C change)
//  Matériel : accéléromètre MPU-6050 (module GY-521), 1 buzzer
//
//  Principe : le MPU-6050 mesure l'accélération sur 3 axes
//  (x, y, z). Posé sur une table immobile, il ne ressent que
//  la gravité (1 g). Quand la table tremble, l'accélération
//  change : c'est une secousse ! On calcule l'intensité de la
//  vibration, on trace la courbe sur ordinateur et on sonne
//  l'alarme si ça secoue trop.
//
//  Aucune bibliothèque à installer : on parle au capteur avec "Wire"
//  (fournie avec l'IDE). Pour tracer : Outils > Traceur série.
// ============================================================

#include <Wire.h>
#include <math.h>

// ---------- 1. Broches et adresses ----------
const int PIN_BUZZER = 8;
// Bus I2C : SDA = A4 et SCL = A5 sur Uno (D11 et D12 sur MKR WiFi 1010) : câblés d'office.
const int ADRESSE_MPU = 0x68;           // adresse du MPU-6050 (0x69 si la broche AD0 est reliée au 3,3 V)
const int REGISTRE_ALIMENTATION = 0x6B; // registre qui sort le capteur du mode veille
const int REGISTRE_ACCEL_X = 0x3B;      // début des mesures : 14 octets à lire

// ---------- 2. Réglages ----------
// Avec la sensibilité par défaut (±2 g), le capteur donne 16384 unités pour 1 g.
const float UNITES_PAR_G = 16384.0;

const unsigned long PERIODE_MESURE_MS = 20;      // 50 mesures par seconde
const int NB_MESURES_CALIBRATION = 50;           // 1 seconde pour apprendre l'état "immobile"
const float COEFF_SUIVI = 0.002;                 // la référence suit TRÈS lentement les dérives (inclinaison, température)

// Seuils d'intensité en milli-g (1 mg = 0,001 g)
const float SEUIL_FAIBLE_MG = 30.0;
const float SEUIL_MODERE_MG = 150.0;
const float SEUIL_FORT_MG = 400.0;

const unsigned long FIN_SECOUSSE_MS = 2000;      // 2 s de calme = la secousse est terminée
const int FREQUENCE_MIN_HZ = 500;                // son grave pour une secousse modérée...
const int FREQUENCE_MAX_HZ = 2500;               // ...son aigu pour une forte secousse

// Niveaux de secousse (un peu comme une échelle de gravité)
const int NIVEAU_CALME = 0;
const int NIVEAU_FAIBLE = 1;
const int NIVEAU_MODERE = 2;
const int NIVEAU_FORT = 3;

// ---------- 3. Variables ----------
float referenceG = 1.0;               // norme "au repos" (≈ 1 g : la gravité)
float sommeCalibration = 0.0;
int nbMesuresCalibration = 0;
bool calibrationFinie = false;

float intensiteMg = 0.0;              // intensité de la vibration actuelle
int niveauActuel = NIVEAU_CALME;

bool secousseEnCours = false;         // true entre le début et la fin d'une secousse
unsigned long debutSecousseMs = 0;
unsigned long dernierMouvementMs = 0;
float intensiteMaxMg = 0.0;           // record de la secousse en cours
int nbSecousses = 0;

bool erreurCapteurSignalee = false;
unsigned long derniereMesureMs = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Assemble 2 octets (partie haute + partie basse) en un nombre signé de 16 bits.
// Exemple : haut = 0x40, bas = 0x00  ->  0x4000 = 16384  (soit 1 g).
// "int16_t" peut être négatif : le capteur mesure aussi dans l'autre sens !
int16_t assembler16Bits(int octetHaut, int octetBas) {
  return (int16_t)((octetHaut << 8) | octetBas);
}

// Transforme une valeur brute en g (1 g = 9,81 m/s², l'accélération de la pesanteur).
float brutVersG(int16_t brut) {
  return brut / UNITES_PAR_G;
}

// NORME 3D : c'est le théorème de Pythagore en 3 dimensions !
//    norme = racine( x² + y² + z² )
// Posée à plat, immobile : x ≈ 0, y ≈ 0, z ≈ 1 g -> norme ≈ 1 g.
// Posée sur la tranche : z ≈ 0, x ≈ 1 g -> norme ≈ 1 g aussi ! La norme ne dépend pas
// de l'orientation du capteur : c'est ça qui est génial.
float calculerNormeG(float x, float y, float z) {
  return sqrt(x * x + y * y + z * z);
}

// Intensité de la vibration = écart entre la norme mesurée et la norme "au repos".
// On l'exprime en milli-g pour avoir des nombres plus lisibles.
float calculerIntensiteMg(float normeG, float referenceNormeG) {
  float ecart = normeG - referenceNormeG;
  if (ecart < 0) ecart = -ecart;              // valeur absolue : on ignore le signe
  return ecart * 1000.0;
}

// Quel niveau de secousse ?
int calculerNiveau(float mg) {
  if (mg >= SEUIL_FORT_MG) return NIVEAU_FORT;
  if (mg >= SEUIL_MODERE_MG) return NIVEAU_MODERE;
  if (mg >= SEUIL_FAIBLE_MG) return NIVEAU_FAIBLE;
  return NIVEAU_CALME;
}

const char* nomNiveau(int niveau) {
  if (niveau == NIVEAU_FORT) return "FORTE";
  if (niveau == NIVEAU_MODERE) return "moderee";
  if (niveau == NIVEAU_FAIBLE) return "faible";
  return "calme";
}

// Fréquence du buzzer : plus la secousse est forte, plus le son est aigu.
// map() fait un produit en croix : 150 mg -> 500 Hz et 400 mg -> 2500 Hz.
int frequenceBuzzer(float mg) {
  long mgEntier = (long)mg;
  long frequence = map(mgEntier, (long)SEUIL_MODERE_MG, (long)SEUIL_FORT_MG, FREQUENCE_MIN_HZ, FREQUENCE_MAX_HZ);
  return constrain(frequence, FREQUENCE_MIN_HZ, FREQUENCE_MAX_HZ);   // constrain : reste entre min et max
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

// Réveille le capteur (il dort au démarrage pour économiser l'énergie).
void reveillerCapteur() {
  Wire.beginTransmission(ADRESSE_MPU);
  Wire.write(REGISTRE_ALIMENTATION);
  Wire.write(0);                           // 0 = réveillé
  Wire.endTransmission(true);
}

// Lit l'accélération sur les 3 axes (en g). Renvoie false si le capteur ne répond pas.
bool lireAcceleration(float* x, float* y, float* z) {
  Wire.beginTransmission(ADRESSE_MPU);
  Wire.write(REGISTRE_ACCEL_X);            // "je veux lire à partir de ce registre"
  Wire.endTransmission(false);
  Wire.requestFrom(ADRESSE_MPU, 14, true); // "donne-moi 14 octets"
  if (Wire.available() < 14) return false;

  // Chaque mesure tient sur 2 octets : le haut d'abord, puis le bas.
  // IMPORTANT : on lit les octets UN PAR UN dans des variables. Écrire
  // (Wire.read() << 8) | Wire.read() est dangereux : l'ordre des deux lectures n'est pas garanti !
  int axHaut = Wire.read(); int axBas = Wire.read();
  int ayHaut = Wire.read(); int ayBas = Wire.read();
  int azHaut = Wire.read(); int azBas = Wire.read();
  // Les 8 octets suivants (température et gyroscope) ne nous servent pas.
  for (int i = 0; i < 8; i++) Wire.read();

  *x = brutVersG(assembler16Bits(axHaut, axBas));
  *y = brutVersG(assembler16Bits(ayHaut, ayBas));
  *z = brutVersG(assembler16Bits(azHaut, azBas));
  return true;
}

void gererBuzzer() {
  if (niveauActuel >= NIVEAU_MODERE) {
    tone(PIN_BUZZER, frequenceBuzzer(intensiteMg));
  } else {
    noTone(PIN_BUZZER);
  }
}

// Suit le début, la durée et le record de chaque secousse.
void suivreSecousse(unsigned long maintenantMs) {
  if (niveauActuel >= NIVEAU_FAIBLE) {
    dernierMouvementMs = maintenantMs;
    if (!secousseEnCours) {
      secousseEnCours = true;
      debutSecousseMs = maintenantMs;
      intensiteMaxMg = 0.0;
      Serial.println("# Secousse detectee !");
    }
    if (intensiteMg > intensiteMaxMg) intensiteMaxMg = intensiteMg;
  } else if (secousseEnCours && maintenantMs - dernierMouvementMs >= FIN_SECOUSSE_MS) {
    secousseEnCours = false;
    nbSecousses = nbSecousses + 1;
    Serial.print("# Secousse terminee : duree ");
    Serial.print((dernierMouvementMs - debutSecousseMs) / 1000.0, 1);
    Serial.print(" s, intensite max ");
    Serial.print(intensiteMaxMg, 0);
    Serial.print(" mg (");
    Serial.print(nomNiveau(calculerNiveau(intensiteMaxMg)));
    Serial.println(")");
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(115200);                    // vitesse plus rapide pour le traceur
  pinMode(PIN_BUZZER, OUTPUT);
  Wire.begin();
  reveillerCapteur();
  Serial.println("# Calibration : ne touche pas la table pendant 1 seconde...");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE : 50 mesures par seconde.
  if (maintenantMs - derniereMesureMs < PERIODE_MESURE_MS) return;
  derniereMesureMs = maintenantMs;

  // 2. ACTION : on lit les 3 axes.
  float x, y, z;
  if (!lireAcceleration(&x, &y, &z)) {
    if (!erreurCapteurSignalee) {
      Serial.println("# ERREUR : MPU-6050 introuvable, verifie SDA, SCL, VCC et GND !");
      erreurCapteurSignalee = true;
    }
    noTone(PIN_BUZZER);
    return;
  }
  erreurCapteurSignalee = false;

  // 3. TRAITEMENT : norme 3D (Pythagore), puis écart avec le repos.
  float norme = calculerNormeG(x, y, z);

  if (!calibrationFinie) {
    // Pendant la calibration on fait la moyenne de la norme : ce sera notre "zéro".
    sommeCalibration = sommeCalibration + norme;
    nbMesuresCalibration = nbMesuresCalibration + 1;
    if (nbMesuresCalibration >= NB_MESURES_CALIBRATION) {
      referenceG = sommeCalibration / nbMesuresCalibration;
      calibrationFinie = true;
      Serial.println("# Pret ! Tapote la table...");
    }
    return;
  }

  intensiteMg = calculerIntensiteMg(norme, referenceG);
  niveauActuel = calculerNiveau(intensiteMg);

  // Quand tout est calme, la référence suit doucement la norme (compense les petites dérives).
  if (niveauActuel == NIVEAU_CALME) {
    referenceG = referenceG + COEFF_SUIVI * (norme - referenceG);
  }

  // 4. RÉSULTAT : buzzer, suivi des secousses et courbe pour le traceur série.
  gererBuzzer();
  suivreSecousse(maintenantMs);

  // Le Traceur Série (Outils > Traceur série) trace chaque "nom:valeur" séparé par une virgule.
  Serial.print("intensite_mg:");
  Serial.print(intensiteMg, 0);
  Serial.print(",seuil_alarme:");
  Serial.println(SEUIL_MODERE_MG, 0);
}
