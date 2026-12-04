// ============================================================
//  TP 36 - Pourquoi sale-t-on les routes ? (la cryoscopie)
//  Carte : Arduino Uno
//  Matériel : 2 sondes DS18B20 étanches + résistance de 4,7 kohms, potentiomètre 10 kohms,
//             écran LCD I2C, 2 gobelets (eau douce / eau salée), un congélateur
//
//  Principe : l'eau pure gèle à 0 °C. Mais si on y dissout du sel, elle ne gèle qu'à une
//  température PLUS BASSE : c'est pour ça qu'on sale les routes en hiver ! L'Arduino suit
//  la température des deux gobelets, repère le PALIER de congélation (la température cesse
//  de baisser pendant que l'eau gèle) et compare avec la théorie :
//        abaissement du point de congélation = 1,86 x 2 x molalité   (pour du sel NaCl)
//
//  Bibliothèques à installer : "OneWire" + "DallasTemperature" + "LiquidCrystal I2C"
// ============================================================

#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_SONDES = 2;               // 2 sondes sur le même bus, une seule résistance de 4,7 kohms
const int PIN_POTENTIOMETRE = A0;       // règle la masse de sel (en g pour 100 mL d'eau)
const int PIN_BOUTON = 3;               // recommence l'expérience

OneWire busOneWire(PIN_SONDES);
DallasTemperature sondes(&busOneWire);
const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float MASSE_MOLAIRE_NACL = 58.44;     // g/mol : 1 mol de sel de cuisine pèse 58,44 g (Na = 23 g/mol + Cl = 35,45 g/mol)
const float CONSTANTE_CRYOSCOPIQUE = 1.86;  // K.kg/mol : pour l'eau, chaque mole de particules dissoutes baisse la congélation de 1,86 °C par kg d'eau
const float NB_PARTICULES_NACL = 2.0;       // NaCl se dissout en 2 particules : Na+ et Cl-
const float VOLUME_EAU_ML = 100.0;          // chaque gobelet contient 100 mL d'eau (soit 100 g)
const float SEL_MAX_G = 30.0;
const float TEMPERATURE_EUTECTIQUE_C = -21.1; // on ne peut pas descendre plus bas avec du sel de cuisine

const int TAILLE_FENETRE = 24;              // 24 mesures espacées de 5 s = 2 minutes
const unsigned long PERIODE_MESURE_MS = 5000;
const unsigned long TEMPS_CONVERSION_MS = 800;
const unsigned long ALTERNANCE_MS = 3000;
const unsigned long ANTI_REBOND_MS = 300;
const float AMPLITUDE_PALIER_C = 0.25;      // un palier = la température varie de moins de 0,25 °C pendant 2 minutes
const float TEMPERATURE_MAX_PALIER_C = 1.0; // et on est proche ou sous le point de congélation

const int DOUCE = 0;                        // gobelet d'eau douce : sonde n° 0
const int SALEE = 1;                        // gobelet d'eau salée : sonde n° 1

// ---------- 3. Variables ----------
float temperature[2] = {20.0, 20.0};
float fenetre[2][TAILLE_FENETRE];           // les 24 dernières températures de chaque sonde
int nbMesures[2] = {0, 0};
int indexFenetre[2] = {0, 0};
bool gelee[2] = {false, false};
float pointCongelation[2] = {0.0, 0.0};     // température du palier détecté
float selG = 10.0;                          // masse de sel pour 100 mL (réglée avec le potentiomètre)
bool sondesPresentes = true;
bool conversionEnCours = false;
unsigned long derniereMesureMs = 0, debutConversionMs = 0, dernierChangementMs = 0, dernierAppuiMs = 0;
int ecranAffiche = 0;
int boutonPrecedent = HIGH;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// MOLALITÉ = quantité de matière de sel (en mol) / masse d'eau (en kg).
//   quantité de matière = masse / masse molaire        (mol)
//   masse d'eau : 100 mL = 100 g = 0,1 kg
float molalite(float masseSelG, float masseEauG) {
  if (masseEauG <= 0) return 0.0;
  return (masseSelG / MASSE_MOLAIRE_NACL) / (masseEauG / 1000.0);
}

// ABAISSEMENT DU POINT DE CONGÉLATION (en °C) : ΔT = Kf x i x molalité
float abaissementCongelation(float masseSelG) {
  return CONSTANTE_CRYOSCOPIQUE * NB_PARTICULES_NACL * molalite(masseSelG, VOLUME_EAU_ML);
}

// Point de congélation THÉORIQUE de l'eau salée : 0 - ΔT, sans descendre sous l'eutectique.
float pointCongelationTheorique(float masseSelG) {
  float t = 0.0 - abaissementCongelation(masseSelG);
  if (t < TEMPERATURE_EUTECTIQUE_C) t = TEMPERATURE_EUTECTIQUE_C;
  return t;
}

// Potentiomètre -> masse de sel (0 à 30 g pour 100 mL, par pas de 1 g).
float potentiometreVersSelG(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  return (float)((long)brut * 31 / 1024);
}

// Écart entre le plus haut et le plus bas d'une liste de mesures.
float amplitude(const float valeurs[], int nombre) {
  if (nombre <= 0) return 0.0;
  float mini = valeurs[0], maxi = valeurs[0];
  for (int i = 1; i < nombre; i++) {
    if (valeurs[i] < mini) mini = valeurs[i];
    if (valeurs[i] > maxi) maxi = valeurs[i];
  }
  return maxi - mini;
}

float moyenne(const float valeurs[], int nombre) {
  if (nombre <= 0) return 0.0;
  float somme = 0.0;
  for (int i = 0; i < nombre; i++) somme = somme + valeurs[i];
  return somme / nombre;
}

// PALIER DE CONGÉLATION : pendant que l'eau gèle, elle libère de la chaleur et la température
// reste presque CONSTANTE. On repère donc 2 minutes pendant lesquelles elle varie de moins de 0,25 °C,
// à une température proche de 0 °C ou en dessous.
bool palierDetecte(const float valeurs[], int nombre) {
  if (nombre < TAILLE_FENETRE) return false;                          // il faut 2 minutes de mesures
  if (amplitude(valeurs, nombre) > AMPLITUDE_PALIER_C) return false;
  return moyenne(valeurs, nombre) <= TEMPERATURE_MAX_PALIER_C;
}

bool temperatureValable(float t) { return t > -55.0 && t <= 125.0; }

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void ecrireDixiemes(char* tampon, int taille, const char* debut, float t) {
  int d = (int)(t * 10 + (t >= 0 ? 0.5 : -0.5));
  snprintf(tampon, taille, "%s%s%d.%d", debut, (d < 0) ? "-" : "", abs(d) / 10, abs(d) % 10);
}

void afficherEcran() {
  char texte[24], a[20], b[20];
  if (!sondesPresentes) { ecrireLigne(0, "2 sondes requis"); ecrireLigne(1, "Verifie le bus"); return; }
  if (ecranAffiche == 0) {
    ecrireDixiemes(a, sizeof(a), "D:", temperature[DOUCE]);
    ecrireDixiemes(b, sizeof(b), "S:", temperature[SALEE]);
    snprintf(texte, sizeof(texte), "%s  %s", a, b);
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "%s%s", gelee[DOUCE] ? "D gele " : "D liquide ", gelee[SALEE] ? "S gele" : "S liq");
    ecrireLigne(1, texte);
  } else if (ecranAffiche == 1) {
    snprintf(texte, sizeof(texte), "Sel: %dg/100mL", (int)(selG + 0.5));
    ecrireLigne(0, texte);
    ecrireDixiemes(a, sizeof(a), "Theorie ", pointCongelationTheorique(selG));
    snprintf(texte, sizeof(texte), "%sC", a);
    ecrireLigne(1, texte);
  } else {
    ecrireDixiemes(a, sizeof(a), "Mesure D:", pointCongelation[DOUCE]);
    ecrireDixiemes(b, sizeof(b), "Mesure S:", pointCongelation[SALEE]);
    ecrireLigne(0, gelee[DOUCE] ? a : "Mesure D: ...");
    ecrireLigne(1, gelee[SALEE] ? b : "Mesure S: ...");
  }
}

void recommencer() {
  for (int s = 0; s < 2; s++) { nbMesures[s] = 0; indexFenetre[s] = 0; gelee[s] = false; pointCongelation[s] = 0.0; }
  Serial.println("Experience (re)lancee.");
  redessiner = true;
}

void enregistrerMesure(int s, float t) {
  temperature[s] = t;
  fenetre[s][indexFenetre[s]] = t;
  indexFenetre[s] = (indexFenetre[s] + 1) % TAILLE_FENETRE;
  if (nbMesures[s] < TAILLE_FENETRE) nbMesures[s] = nbMesures[s] + 1;
  if (!gelee[s] && palierDetecte(fenetre[s], nbMesures[s])) {
    gelee[s] = true;
    pointCongelation[s] = moyenne(fenetre[s], nbMesures[s]);
    Serial.print(s == DOUCE ? "L'eau DOUCE" : "L'eau SALEE");
    Serial.print(" gele a ");
    Serial.print(pointCongelation[s], 1);
    Serial.println(" C");
    if (gelee[DOUCE] && gelee[SALEE]) {
      float ecart = pointCongelation[DOUCE] - pointCongelation[SALEE];
      Serial.print("Le sel a abaisse le point de congelation de ");
      Serial.print(ecart, 1);
      Serial.print(" C (theorie : ");
      Serial.print(abaissementCongelation(selG), 1);
      Serial.println(" C).");
    }
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  sondes.begin();
  sondes.setWaitForConversion(false);
  ecran.init();
  ecran.backlight();
  sondesPresentes = (sondes.getDeviceCount() >= 2);
  selG = potentiometreVersSelG(analogRead(PIN_POTENTIOMETRE));
  recommencer();
  afficherEcran();
}

void loop() {
  unsigned long maintenantMs = millis();

  int bouton = digitalRead(PIN_BOUTON);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    recommencer();
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE puis 2. ACTION : une mesure toutes les 5 s (la sonde met 750 ms, sans bloquer).
  if (!conversionEnCours && maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    sondes.requestTemperatures();
    conversionEnCours = true;
    debutConversionMs = maintenantMs;
    derniereMesureMs = maintenantMs;
    selG = potentiometreVersSelG(analogRead(PIN_POTENTIOMETRE));
  }
  if (conversionEnCours && maintenantMs - debutConversionMs >= TEMPS_CONVERSION_MS) {
    conversionEnCours = false;
    float tD = sondes.getTempCByIndex(DOUCE);
    float tS = sondes.getTempCByIndex(SALEE);
    sondesPresentes = temperatureValable(tD) && temperatureValable(tS);
    if (sondesPresentes) {
      // 3. TRAITEMENT : on range les mesures et on cherche un palier de congélation.
      enregistrerMesure(DOUCE, tD);
      enregistrerMesure(SALEE, tS);
    }
    redessiner = true;
  }

  // 4. RÉSULTAT : l'écran alterne entre 3 pages.
  if (maintenantMs - dernierChangementMs >= ALTERNANCE_MS) {
    dernierChangementMs = maintenantMs;
    ecranAffiche = (ecranAffiche + 1) % 3;
    redessiner = true;
  }
  if (redessiner) {
    redessiner = false;
    afficherEcran();
  }
}
