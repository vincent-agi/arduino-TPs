// ============================================================
//  TP 35 - Le Calorimètre : quel est ce métal ? (chaleur massique)
//  Carte : Arduino Uno
//  Matériel : sonde de température étanche DS18B20 + résistance de 4,7 kohms, 1 bouton,
//             écran LCD I2C, un calorimètre (vase isolé) avec de l'eau froide,
//             un bain d'eau chaude, un petit objet métallique de masse connue
//
//  Principe (MÉTHODE DES MÉLANGES) : on plonge un métal CHAUD dans de l'eau FROIDE.
//  Le métal se refroidit, l'eau se réchauffe, jusqu'à la même température d'ÉQUILIBRE.
//  La chaleur perdue par le métal est gagnée par l'eau :
//        m_métal x c_métal x (T_métal - T_éq)  =  m_eau x c_eau x (T_éq - T_eau)
//  On en tire la CHALEUR MASSIQUE c_métal et on devine de quel métal il s'agit !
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
const int PIN_SONDE = 2;                 // DS18B20 + résistance 4,7 kohms vers 5 V
const int PIN_BOUTON = 3;                // INPUT_PULLUP : valide l'étape

OneWire busOneWire(PIN_SONDE);
DallasTemperature sonde(&busOneWire);
const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages (À PESER avec une balance !) ----------
const float MASSE_EAU_G = 200.0;         // masse d'eau froide dans le calorimètre
const float MASSE_METAL_G = 50.0;        // masse du morceau de métal
const float CHALEUR_MASSIQUE_EAU = 4.18; // c de l'eau : 4,18 J pour chauffer 1 g d'eau de 1 °C (soit 4180 J/kg/°C)
const float ECART_MIN_EAU_C = 0.3;       // l'eau doit gagner au moins 0,3 °C pour que le calcul soit fiable
const float ECART_MIN_METAL_C = 5.0;     // le métal doit être au moins 5 °C plus chaud que l'équilibre
const unsigned long PERIODE_MESURE_MS = 1000;
const unsigned long TEMPS_CONVERSION_MS = 800;
const unsigned long ANTI_REBOND_MS = 300;

// Les étapes de l'expérience
const int ETAPE_EAU_FROIDE = 0;          // 1) la sonde est dans l'eau froide du calorimètre
const int ETAPE_METAL_CHAUD = 1;         // 2) la sonde est dans le bain chaud où on a chauffé le métal
const int ETAPE_EQUILIBRE = 2;           // 3) le métal est dans le calorimètre : on attend l'équilibre
const int ETAPE_RESULTAT = 3;

// Quelques métaux courants : chaleur massique en J/kg/°C
const int NB_METAUX = 5;
const char* NOMS_METAUX[NB_METAUX] = {"Aluminium", "Fer / acier", "Cuivre", "Etain", "Plomb"};
const float CHALEURS_METAUX[NB_METAUX] = {897.0, 450.0, 385.0, 228.0, 129.0};

// ---------- 3. Variables ----------
int etape = ETAPE_EAU_FROIDE;
float temperatureActuelle = 20.0;
bool temperatureConnue = false;
float tempEauFroide = 0.0, tempMetalChaud = 0.0, tempEquilibre = 0.0, tempMax = -100.0;
float chaleurMassique = 0.0;             // résultat en J/kg/°C
bool resultatValide = false;
bool conversionEnCours = false;
bool sondePresente = true;
unsigned long derniereMesureMs = 0, debutConversionMs = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// ÉNERGIE (en joules) gagnée ou perdue par une masse m qui change de température de ΔT :
//        Q = m x c x ΔT
float energieJoules(float masseG, float chaleurMassiqueJParGParC, float deltaT) {
  return masseG * chaleurMassiqueJParGParC * deltaT;
}

// CHALEUR MASSIQUE du métal (en J/kg/°C) par la méthode des mélanges :
//   Q perdue par le métal = Q gagnée par l'eau
//   m_métal x c_métal x (T_métal - T_éq) = m_eau x c_eau x (T_éq - T_eau)
//   c_métal = m_eau x c_eau x (T_éq - T_eau) / ( m_métal x (T_métal - T_éq) )
// Renvoie -1 si les mesures ne permettent pas de conclure.
float chaleurMassiqueMetal(float tEau, float tMetal, float tEq, float masseEauG, float masseMetalG) {
  float gainEau = tEq - tEau;
  float perteMetal = tMetal - tEq;
  if (gainEau < ECART_MIN_EAU_C || perteMetal < ECART_MIN_METAL_C) return -1.0;
  float c = masseEauG * CHALEUR_MASSIQUE_EAU * gainEau / (masseMetalG * perteMetal);   // en J/g/°C
  return c * 1000.0;                                                                     // en J/kg/°C
}

// Quel métal a la chaleur massique la plus proche ?
int metalLePlusProche(float c) {
  int meilleur = 0;
  float plusPetitEcart = 1e9;
  for (int i = 0; i < NB_METAUX; i++) {
    float ecart = c - CHALEURS_METAUX[i];
    if (ecart < 0) ecart = -ecart;
    if (ecart < plusPetitEcart) { plusPetitEcart = ecart; meilleur = i; }
  }
  return meilleur;
}

bool temperatureValable(float t) {
  return t > -55.0 && t <= 125.0;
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

void ecrireTemperature(char* tampon, int taille, const char* debut, float t) {
  int dix = (int)(t * 10 + (t >= 0 ? 0.5 : -0.5));
  snprintf(tampon, taille, "%s%d.%d C", debut, dix / 10, abs(dix % 10));
}

void afficherEcran() {
  char texte[24];
  if (!sondePresente) { ecrireLigne(0, "Sonde absente"); ecrireLigne(1, "Verifie le cable"); return; }
  if (etape == ETAPE_EAU_FROIDE) {
    ecrireLigne(0, "1)Eau froide [OK]");
    ecrireTemperature(texte, sizeof(texte), "T=", temperatureActuelle);
    ecrireLigne(1, texte);
  } else if (etape == ETAPE_METAL_CHAUD) {
    ecrireLigne(0, "2)Metal chaud[OK]");
    ecrireTemperature(texte, sizeof(texte), "T=", temperatureActuelle);
    ecrireLigne(1, texte);
  } else if (etape == ETAPE_EQUILIBRE) {
    ecrireLigne(0, "3)Equilibre [OK]");
    int dix = (int)(temperatureActuelle * 10 + 0.5), maxDix = (int)(tempMax * 10 + 0.5);
    if (tempMax < -50.0) snprintf(texte, sizeof(texte), "%d.%d  max --", dix / 10, dix % 10);
    else snprintf(texte, sizeof(texte), "%d.%d  max %d.%d", dix / 10, dix % 10, maxDix / 10, maxDix % 10);
    ecrireLigne(1, texte);
  } else if (!resultatValide) {
    ecrireLigne(0, "Mesure invalide");
    ecrireLigne(1, "Recommence [OK]");
  } else {
    snprintf(texte, sizeof(texte), "c=%d J/kg/C", (int)(chaleurMassique + 0.5));
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "~ %s", NOMS_METAUX[metalLePlusProche(chaleurMassique)]);
    ecrireLigne(1, texte);
  }
}

void calculerResultat() {
  chaleurMassique = chaleurMassiqueMetal(tempEauFroide, tempMetalChaud, tempEquilibre, MASSE_EAU_G, MASSE_METAL_G);
  resultatValide = (chaleurMassique > 0.0);
  Serial.println("--- Resultat ---");
  Serial.print("Eau : "); Serial.print(MASSE_EAU_G, 0); Serial.print(" g de "); Serial.print(tempEauFroide, 1); Serial.print(" a "); Serial.print(tempEquilibre, 1); Serial.println(" C");
  Serial.print("Energie gagnee par l'eau : Q = m x c x dT = "); Serial.print(energieJoules(MASSE_EAU_G, CHALEUR_MASSIQUE_EAU, tempEquilibre - tempEauFroide), 0); Serial.println(" J");
  Serial.print("Metal : "); Serial.print(MASSE_METAL_G, 0); Serial.print(" g de "); Serial.print(tempMetalChaud, 1); Serial.print(" a "); Serial.print(tempEquilibre, 1); Serial.println(" C");
  if (resultatValide) {
    Serial.print("c du metal = "); Serial.print(chaleurMassique, 0); Serial.print(" J/kg/C  ->  ressemble a : "); Serial.println(NOMS_METAUX[metalLePlusProche(chaleurMassique)]);
  } else {
    Serial.println("Mesures insuffisantes : l'eau n'a pas assez chauffe ou le metal n'etait pas assez chaud.");
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  sonde.begin();
  sonde.setWaitForConversion(false);
  ecran.init();
  ecran.backlight();
  afficherEcran();
  Serial.println("Calorimetre : suis les etapes a l'ecran, valide chaque etape avec le bouton.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : une mesure par seconde (la sonde met 750 ms, sans bloquer le programme).
  if (!conversionEnCours && maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    sonde.requestTemperatures();
    conversionEnCours = true;
    debutConversionMs = maintenantMs;
    derniereMesureMs = maintenantMs;
  }
  if (conversionEnCours && maintenantMs - debutConversionMs >= TEMPS_CONVERSION_MS) {
    conversionEnCours = false;
    float lecture = sonde.getTempCByIndex(0);
    sondePresente = temperatureValable(lecture);
    if (sondePresente) {
      temperatureActuelle = lecture;
      temperatureConnue = true;
      // On suit la température la plus haute atteinte DANS L'EAU. Quand on déplace la sonde du bain chaud vers le
      // calorimètre, elle lit d'abord des valeurs proches de celles du bain : on les ignore (elles sont trop chaudes).
      if (etape == ETAPE_EQUILIBRE && lecture < tempMetalChaud - ECART_MIN_METAL_C && lecture > tempMax) tempMax = lecture;
    }
    redessiner = true;
  }

  // Bouton : valide l'étape (appuyé = LOW).
  int bouton = digitalRead(PIN_BOUTON);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS && temperatureConnue && sondePresente) {
    dernierAppuiMs = maintenantMs;
    // 3. TRAITEMENT
    if (etape == ETAPE_EAU_FROIDE) { tempEauFroide = temperatureActuelle; etape = ETAPE_METAL_CHAUD; }
    else if (etape == ETAPE_METAL_CHAUD) { tempMetalChaud = temperatureActuelle; etape = ETAPE_EQUILIBRE; tempMax = -100.0; }
    else if (etape == ETAPE_EQUILIBRE) { tempEquilibre = tempMax > -100.0 ? tempMax : temperatureActuelle; etape = ETAPE_RESULTAT; calculerResultat(); }   // 4. RÉSULTAT
    else { etape = ETAPE_EAU_FROIDE; resultatValide = false; }
    redessiner = true;
  }
  boutonPrecedent = bouton;

  if (redessiner) {
    redessiner = false;
    afficherEcran();
  }
}
