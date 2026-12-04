// ============================================================
//  TP 40 - La Qualité de l'Eau d'une Mare ou d'une Rivière
//  Carte : Arduino Uno
//  Matériel : capteur de turbidité (module analogique), sonde DS18B20 étanche + résistance de
//             4,7 kohms, 2 électrodes inox + résistance de 1 kohm (conductivité), 1 bouton, écran LCD I2C
//
//  Principe : on juge la santé d'une eau avec 3 mesures :
//    - la TURBIDITÉ (eau claire ou trouble ? en NTU) ;
//    - la TEMPÉRATURE (une eau chaude contient moins de dioxygène, vital pour les poissons) ;
//    - la CONDUCTIVITÉ (quantité de sels dissous, en µS/cm).
//  Chaque mesure reçoit une note sur 100, puis l'Arduino calcule la note globale.
//
//  Bibliothèques à installer : "OneWire" + "DallasTemperature" + "LiquidCrystal I2C"
// ============================================================

#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_SONDE_TEMPERATURE = 2;     // DS18B20 + résistance 4,7 kohms vers 5 V
const int PIN_BOUTON = 3;                // INPUT_PULLUP : calibre la conductivité
const int PIN_ALIM_CONDUCTIVITE = 7;     // alimente le pont diviseur SEULEMENT pendant la mesure (anti-électrolyse, voir TP 17)
const int PIN_CONDUCTIVITE = A1;
const int PIN_TURBIDITE = A0;

OneWire busOneWire(PIN_SONDE_TEMPERATURE);
DallasTemperature sonde(&busOneWire);
const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float TENSION_REFERENCE_V = 5.0;
const float RESISTANCE_REFERENCE_OHMS = 1000.0;          // résistance de 1 kohm du pont diviseur de la conductivité
const float CONSTANTE_CELLULE_PAR_CM = 5.0;              // K : à calibrer avec une solution connue
const float CONDUCTIVITE_ETALON_US_CM = 1000.0;          // solution de calibration : ~ 0,5 g de sel par litre = 1000 µS/cm
const float COEFF_TEMPERATURE = 0.02;                    // la conductivité augmente de 2 % par degré
const unsigned long PERIODE_MESURE_MS = 2000;
const unsigned long TEMPS_CONVERSION_MS = 800;
const unsigned long TEMPS_STABILISATION_MS = 20;
const unsigned long ALTERNANCE_MS = 3000;
const unsigned long ANTI_REBOND_MS = 300;
const int NB_LECTURES = 10;

// Notes (sur 100) selon les seuils
const float NTU_BON = 5.0;               // eau claire : jusqu'à 5 NTU
const float NTU_MAUVAIS = 100.0;         // eau très trouble : à partir de 100 NTU
const float TEMPERATURE_BONNE_C = 16.0;  // fraîche : jusqu'à 16 °C
const float TEMPERATURE_MAUVAISE_C = 28.0;
const float CONDUCTIVITE_BONNE_MAX = 800.0;      // eau douce naturelle : 50 à 800 µS/cm
const float CONDUCTIVITE_MAUVAISE = 2000.0;

// ---------- 3. Variables ----------
float constanteCellule = CONSTANTE_CELLULE_PAR_CM;
float temperatureC = 20.0, turbiditeNtu = 0.0, conductiviteUsCm = 0.0, noteGlobale = 0.0;
bool temperatureConnue = false, conversionEnCours = false, sondePresente = true, alimentationActive = false;
bool calibrationEnAttente = false, messageCalibration = false;
unsigned long derniereMesureMs = 0, debutConversionMs = 0, debutAlimentationMs = 0, dernierChangementMs = 0, dernierAppuiMs = 0, debutMessageMs = 0;
int pageAffichee = 0;
int boutonPrecedent = HIGH;
int dernierBrutConductivite = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

float brutVersTension(float brut) {
  return brut * TENSION_REFERENCE_V / 1023.0;
}

// TURBIDITÉ en NTU (unité de trouble de l'eau) à partir de la tension du capteur.
// Plus l'eau est trouble, moins la lumière traverse : la tension BAISSE.
// Formule du fabricant (polynôme de degré 2, valable de 2,5 V à 4,2 V) :
//        NTU = -1120,4 x V² + 5742,3 x V - 4352,9
float tensionVersNtu(float tension) {
  if (tension >= 4.2) return 0.0;               // eau claire
  if (tension < 2.5) return 3000.0;             // eau très boueuse : au-delà de la plage du capteur
  float ntu = -1120.4 * tension * tension + 5742.3 * tension - 4352.9;
  if (ntu < 0.0) ntu = 0.0;
  return ntu;
}

// Pont diviseur de la conductivité (voir TP 17) : Reau = Rref x brut / (1023 - brut)
float resistanceEauOhms(int brut) {
  if (brut <= 0) return 0.0;
  if (brut >= 1023) return 1000000000.0;
  return RESISTANCE_REFERENCE_OHMS * brut / (1023.0 - brut);
}

// CONDUCTIVITÉ en µS/cm : G = 1 / R (en siemens) puis x K. 1 S = 1 000 000 µS.
//    conductivité = (1 000 000 / R) x K    puis ramenée à 25 °C (2 % de moins par degré en dessous).
float conductiviteUsParCm(float resistanceOhms, float constanteK, float temperatureEauC) {
  if (resistanceOhms <= 0.0) return 0.0;
  float c = 1000000.0 / resistanceOhms * constanteK;
  return c / (1.0 + COEFF_TEMPERATURE * (temperatureEauC - 25.0));
}

// Calibration : avec une solution de conductivité CONNUE, on calcule K.
float calculerConstanteCellule(float resistanceOhms, float conductiviteConnue, float temperatureEauC) {
  if (resistanceOhms <= 0.0) return CONSTANTE_CELLULE_PAR_CM;
  float attendueATemperature = conductiviteConnue * (1.0 + COEFF_TEMPERATURE * (temperatureEauC - 25.0));
  return attendueATemperature / (1000000.0 / resistanceOhms);
}

// Une NOTE se calcule par interpolation linéaire entre deux seuils : 100 en dessous du seuil "bon", 0 au-dessus du seuil "mauvais".
float noteLineaire(float valeur, float seuilBon, float seuilMauvais) {
  if (valeur <= seuilBon) return 100.0;
  if (valeur >= seuilMauvais) return 0.0;
  return 100.0 * (seuilMauvais - valeur) / (seuilMauvais - seuilBon);
}

float noteTurbidite(float ntu) { return noteLineaire(ntu, NTU_BON, NTU_MAUVAIS); }
float noteTemperature(float t) { return noteLineaire(t, TEMPERATURE_BONNE_C, TEMPERATURE_MAUVAISE_C); }
// La conductivité est bonne entre 50 et 800 µS/cm (une eau parfaitement "vide" de minéraux n'est pas naturelle non plus).
float noteConductivite(float c) {
  if (c < 50.0) return 70.0;
  return noteLineaire(c, CONDUCTIVITE_BONNE_MAX, CONDUCTIVITE_MAUVAISE);
}

// NOTE GLOBALE : moyenne PONDÉRÉE (la turbidité compte 40 %, la température 30 %, la conductivité 30 %).
float noteGlobaleSur100(float noteTurb, float noteTemp, float noteCond) {
  return 0.4 * noteTurb + 0.3 * noteTemp + 0.3 * noteCond;
}

const char* verdict(float note) {
  if (note >= 70.0) return "Bonne";
  if (note >= 40.0) return "Moyenne";
  return "Mauvaise";
}

bool temperatureValable(float t) { return t > -55.0 && t <= 125.0; }

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lireBrutMoyenne(int broche) {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(broche);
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
  if (messageCalibration) { ecrireLigne(0, "Calibre !"); snprintf(texte, sizeof(texte), "K=%d.%02d", (int)constanteCellule, (int)(constanteCellule * 100) % 100); ecrireLigne(1, texte); return; }
  if (!sondePresente) { ecrireLigne(0, "Sonde absente"); ecrireLigne(1, "Verifie le cable"); return; }
  if (pageAffichee == 0) {
    int dix = (int)(temperatureC * 10 + 0.5);
    snprintf(texte, sizeof(texte), "Temp: %d.%d C", dix / 10, dix % 10);
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "Turbidite:%d NTU", (int)(turbiditeNtu + 0.5));
    ecrireLigne(1, texte);
  } else if (pageAffichee == 1) {
    ecrireLigne(0, "Conductivite:");
    snprintf(texte, sizeof(texte), "%d uS/cm", (int)(conductiviteUsCm + 0.5));
    ecrireLigne(1, texte);
  } else {
    snprintf(texte, sizeof(texte), "Qualite: %d/100", (int)(noteGlobale + 0.5));
    ecrireLigne(0, texte);
    ecrireLigne(1, verdict(noteGlobale));
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  pinMode(PIN_ALIM_CONDUCTIVITE, OUTPUT);
  digitalWrite(PIN_ALIM_CONDUCTIVITE, LOW);
  sonde.begin();
  sonde.setWaitForConversion(false);
  ecran.init();
  ecran.backlight();
  sondePresente = (sonde.getDeviceCount() >= 1);
  afficherEcran();
}

void loop() {
  unsigned long maintenantMs = millis();

  int bouton = digitalRead(PIN_BOUTON);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    calibrationEnAttente = true;
  }
  boutonPrecedent = bouton;
  if (messageCalibration && maintenantMs - debutMessageMs >= 2500) { messageCalibration = false; redessiner = true; }

  // 1. ATTENTE puis 2. ACTION : une mesure toutes les 2 s.
  if (!conversionEnCours && !alimentationActive && maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    sonde.requestTemperatures();                       // la sonde met 750 ms : sans bloquer le programme
    conversionEnCours = true;
    debutConversionMs = maintenantMs;
    derniereMesureMs = maintenantMs;
    digitalWrite(PIN_ALIM_CONDUCTIVITE, HIGH);         // on alimente le pont diviseur de la conductivité le temps de la mesure
    alimentationActive = true;
    debutAlimentationMs = maintenantMs;
  }
  // Conductivité : lue 20 ms après la mise sous tension, puis courant coupé tout de suite.
  if (alimentationActive && maintenantMs - debutAlimentationMs >= TEMPS_STABILISATION_MS) {
    dernierBrutConductivite = lireBrutMoyenne(PIN_CONDUCTIVITE);
    digitalWrite(PIN_ALIM_CONDUCTIVITE, LOW);
    alimentationActive = false;
  }
  if (conversionEnCours && maintenantMs - debutConversionMs >= TEMPS_CONVERSION_MS) {
    conversionEnCours = false;
    float lecture = sonde.getTempCByIndex(0);
    sondePresente = temperatureValable(lecture);
    if (sondePresente) {
      // 3. TRAITEMENT : trois mesures -> trois notes -> une note globale.
      temperatureC = lecture;
      temperatureConnue = true;
      turbiditeNtu = tensionVersNtu(brutVersTension(lireBrutMoyenne(PIN_TURBIDITE)));
      float resistance = resistanceEauOhms(dernierBrutConductivite);
      if (calibrationEnAttente) {
        calibrationEnAttente = false;
        if (dernierBrutConductivite > 20 && dernierBrutConductivite < 1000) {
          constanteCellule = calculerConstanteCellule(resistance, CONDUCTIVITE_ETALON_US_CM, temperatureC);
          messageCalibration = true;
          debutMessageMs = maintenantMs;
          Serial.print("Calibration : K = "); Serial.println(constanteCellule, 2);
        }
      }
      conductiviteUsCm = conductiviteUsParCm(resistance, constanteCellule, temperatureC);
      noteGlobale = noteGlobaleSur100(noteTurbidite(turbiditeNtu), noteTemperature(temperatureC), noteConductivite(conductiviteUsCm));
      // 4. RÉSULTAT
      Serial.print("T = "); Serial.print(temperatureC, 1); Serial.print(" C (note "); Serial.print(noteTemperature(temperatureC), 0);
      Serial.print(") | turbidite = "); Serial.print(turbiditeNtu, 0); Serial.print(" NTU (note "); Serial.print(noteTurbidite(turbiditeNtu), 0);
      Serial.print(") | conductivite = "); Serial.print(conductiviteUsCm, 0); Serial.print(" uS/cm (note "); Serial.print(noteConductivite(conductiviteUsCm), 0);
      Serial.print(") -> qualite "); Serial.print(noteGlobale, 0); Serial.print("/100 : "); Serial.println(verdict(noteGlobale));
    }
    redessiner = true;
  }

  if (maintenantMs - dernierChangementMs >= ALTERNANCE_MS) {
    dernierChangementMs = maintenantMs;
    pageAffichee = (pageAffichee + 1) % 3;
    redessiner = true;
  }
  if (redessiner) {
    redessiner = false;
    afficherEcran();
  }
}
