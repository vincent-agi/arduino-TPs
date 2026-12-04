// ============================================================
//  TP 17 - Le Salinomètre de la Mer Morte
//  Carte : Arduino Uno
//  Matériel : 2 électrodes en inox (2 vis inox), 1 résistance de 1 kohm,
//             1 bouton, écran LCD 16x2 I2C, un verre d'eau salée
//
//  Principe : l'eau pure conduit très mal l'électricité, mais le SEL
//  dissous donne des IONS (Na+ et Cl-) qui transportent le courant.
//  Plus l'eau est salée, mieux elle conduit. On mesure la résistance
//  de l'eau avec un pont diviseur, on en déduit la conductivité puis
//  la concentration massique (en grammes de sel par litre).
//
//  IMPORTANT : le courant ne circule que PENDANT la mesure (quelques
//  millisecondes). Un courant continu dans l'eau salée provoquerait
//  l'ÉLECTROLYSE : bulles de gaz et rouille sur les vis !
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_ALIMENTATION = 7;     // alimente le pont diviseur SEULEMENT pendant la mesure
const int PIN_MESURE = A0;          // lit la tension entre la résistance et l'électrode
const int PIN_BOUTON_CALIBRATION = 2;   // INPUT_PULLUP : l'autre patte au GND

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float RESISTANCE_REFERENCE_OHMS = 1000.0;     // la résistance de 1 kohm du pont diviseur
const float CONSTANTE_CELLULE_PAR_CM = 5.0;         // K : dépend de la taille et de l'écart des électrodes (calibration !)
const float CONCENTRATION_REFERENCE_G_PAR_L = 10.0; // solution de calibration : 10 g de sel dans 1 litre d'eau
const float TEMPERATURE_EAU_C = 20.0;               // température de l'eau (la conductivité en dépend)
const float COEFF_TEMPERATURE = 0.02;               // +2 % de conductivité par degré
const float G_PAR_L_PAR_MS_CM = 0.58;               // facteur approximatif NaCl : 1 mS/cm ~ 0,58 g/L (valable jusqu'à ~40 g/L)
const float CONCENTRATION_MAX_FIABLE_G_PAR_L = 60.0;// au-delà, la mesure n'est plus linéaire

const unsigned long PERIODE_MESURE_MS = 500;        // une mesure toutes les 500 ms
const unsigned long TEMPS_STABILISATION_MS = 20;    // on laisse 20 ms au courant pour s'établir avant de lire
const int NB_LECTURES = 10;
const unsigned long ANTI_REBOND_MS = 300;
const unsigned long DUREE_MESSAGE_MS = 2500;
const int BRUT_COURT_CIRCUIT = 3;                   // électrodes qui se touchent
const int BRUT_AIR = 1018;                          // quasi 1023 = aucune conduction (air / eau très pure)

// ---------- 3. Variables ----------
float constanteCellule = CONSTANTE_CELLULE_PAR_CM;
bool alimentationActive = false;
unsigned long debutAlimentationMs = 0;
unsigned long derniereMesureMs = 0;
int dernierBrut = 0;
float concentrationGParL = 0.0;
float conductiviteMsParCm = 0.0;
unsigned long debutMessageMs = 0;
bool messageCalibration = false;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
bool calibrationEnAttente = false;     // l'appui est mémorisé jusqu'à la prochaine mesure

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// PONT DIVISEUR :  D7 (5 V) ──[ 1 kohm ]──┬──[ EAU ]── GND
//                                         └── A0
// brut = 1023 x Reau / (Rref + Reau)   donc   Reau = Rref x brut / (1023 - brut)
float brutVersResistanceEauOhms(int brut) {
  if (brut <= 0) return 0.0;
  if (brut >= 1023) return 1000000000.0;         // quasi infini
  return RESISTANCE_REFERENCE_OHMS * brut / (1023.0 - brut);
}

// CONDUCTANCE G = 1 / R (en siemens). On la veut en millisiemens (mS) : 1 S = 1000 mS.
float conductanceMilliSiemens(float resistanceOhms) {
  if (resistanceOhms <= 0.0) return 0.0;
  return 1000.0 / resistanceOhms;
}

// CONDUCTIVITÉ = conductance x constante de la cellule  (en mS/cm).
// La constante K (en cm^-1) tient compte de la forme des électrodes : deux grandes
// électrodes proches conduisent mieux que deux petites éloignées, à eau identique.
float conductiviteMsParCmDepuisG(float conductanceMs, float constanteK) {
  return conductanceMs * constanteK;
}

// La conductivité augmente d'environ 2 % par degré. On ramène tout à 25 °C pour pouvoir comparer.
float conductiviteA25C(float conductivite, float temperatureC) {
  return conductivite / (1.0 + COEFF_TEMPERATURE * (temperatureC - 25.0));
}

// CONCENTRATION MASSIQUE Cm = masse de sel / volume de solution (en g/L).
// Relation approchée (eau salée au NaCl, jusqu'à ~40 g/L) :  Cm = 0,58 x conductivité (mS/cm)
float concentrationDepuisConductivite(float conductivite25) {
  return G_PAR_L_PAR_MS_CM * conductivite25;
}

// Calibration : avec une solution de concentration CONNUE, on calcule la constante K.
//   conductivité attendue = concentration / 0,58  ;   K = conductivité attendue / conductance
float calculerConstanteCellule(float conductanceMs, float concentrationConnue, float temperatureC) {
  if (conductanceMs <= 0.0) return CONSTANTE_CELLULE_PAR_CM;
  float conductiviteAttendue25 = concentrationConnue / G_PAR_L_PAR_MS_CM;
  float conductiviteAttendue = conductiviteAttendue25 * (1.0 + COEFF_TEMPERATURE * (temperatureC - 25.0));
  return conductiviteAttendue / conductanceMs;
}

// Un nom pour la catégorie d'eau (sans accent, 16 caractères maximum).
const char* categorieEau(float concentration) {
  if (concentration < 0.5) return "Eau douce";
  if (concentration < 5.0) return "Peu salee";
  if (concentration < 25.0) return "Saumatre";
  if (concentration < 45.0) return "Eau de mer";
  return "Saumure";
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lireBrutMoyenne() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_MESURE);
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
  if (messageCalibration) {
    int kCentiemes = (int)(constanteCellule * 100 + 0.5);
    ecrireLigne(0, "Calibre !");
    snprintf(texte, sizeof(texte), "K=%d.%02d (10 g/L)", kCentiemes / 100, kCentiemes % 100);
    ecrireLigne(1, texte);
    return;
  }
  if (dernierBrut <= BRUT_COURT_CIRCUIT) {
    ecrireLigne(0, "Court-circuit !");
    ecrireLigne(1, "Ecarte les vis");
    return;
  }
  int dixiemes = (int)(concentrationGParL * 10 + 0.5);       // 35,2 -> 352 -> "35.2"
  snprintf(texte, sizeof(texte), "Sel: %d.%d g/L", dixiemes / 10, dixiemes % 10);
  ecrireLigne(0, texte);
  if (concentrationGParL > CONCENTRATION_MAX_FIABLE_G_PAR_L) {
    ecrireLigne(1, "Hors plage fiable");
  } else {
    ecrireLigne(1, categorieEau(concentrationGParL));
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_ALIMENTATION, OUTPUT);
  digitalWrite(PIN_ALIMENTATION, LOW);          // pas de courant dans l'eau au repos
  pinMode(PIN_BOUTON_CALIBRATION, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  ecrireLigne(0, "Salinometre");
  ecrireLigne(1, "Plonge les vis");
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton de calibration (appuyé = LOW).
  int bouton = digitalRead(PIN_BOUTON_CALIBRATION);
  bool appui = (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS);
  if (appui) {
    dernierAppuiMs = maintenantMs;
    calibrationEnAttente = true;     // on s'en souvient : la mesure aura lieu un peu plus tard
  }
  boutonPrecedent = bouton;

  if (messageCalibration && maintenantMs - debutMessageMs >= DUREE_MESSAGE_MS) {
    messageCalibration = false;
  }

  if (!alimentationActive) {
    // 1. ATTENTE : le courant est coupé. Toutes les 500 ms, on lance une mesure.
    if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
      // 2. ACTION : on envoie 5 V dans le pont diviseur.
      digitalWrite(PIN_ALIMENTATION, HIGH);
      alimentationActive = true;
      debutAlimentationMs = maintenantMs;
    }
  } else if (maintenantMs - debutAlimentationMs >= TEMPS_STABILISATION_MS) {
    // 3. TRAITEMENT : on lit, puis on COUPE tout de suite le courant.
    dernierBrut = lireBrutMoyenne();
    digitalWrite(PIN_ALIMENTATION, LOW);
    alimentationActive = false;
    derniereMesureMs = maintenantMs;

    float resistance = brutVersResistanceEauOhms(dernierBrut);
    float conductance = conductanceMilliSiemens(resistance);

    if (calibrationEnAttente) {
      calibrationEnAttente = false;
      if (dernierBrut > BRUT_COURT_CIRCUIT && dernierBrut < BRUT_AIR) {
        constanteCellule = calculerConstanteCellule(conductance, CONCENTRATION_REFERENCE_G_PAR_L, TEMPERATURE_EAU_C);
        messageCalibration = true;
        debutMessageMs = maintenantMs;
        Serial.print("Calibration : K = ");
        Serial.println(constanteCellule, 2);
      }
    }

    conductiviteMsParCm = conductiviteA25C(conductiviteMsParCmDepuisG(conductance, constanteCellule), TEMPERATURE_EAU_C);
    concentrationGParL = (dernierBrut >= BRUT_AIR) ? 0.0 : concentrationDepuisConductivite(conductiviteMsParCm);

    // 4. RÉSULTAT
    afficherEcran();
    Serial.print("Brut=");
    Serial.print(dernierBrut);
    Serial.print(" R=");
    Serial.print(resistance, 0);
    Serial.print(" ohm | conductivite=");
    Serial.print(conductiviteMsParCm, 2);
    Serial.print(" mS/cm | sel=");
    Serial.print(concentrationGParL, 1);
    Serial.println(" g/L");
  }
}
