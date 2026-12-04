// ============================================================
//  TP 38 - Le Baromètre Prévisionniste (pression, altitude, météo)
//  Carte : Arduino Uno
//  Matériel : capteur de pression BMP280 (I2C), 1 potentiomètre 10 kohms, 1 bouton,
//             écran LCD I2C
//
//  Principe : l'air pèse ! La PRESSION atmosphérique (en hectopascals, hPa) varie avec
//  le temps qu'il fait : une pression qui BAISSE annonce souvent la pluie ; une pression qui
//  MONTE annonce le beau temps. Elle diminue aussi quand on monte en altitude : le baromètre
//  est aussi un ALTIMÈTRE (utile en randonnée, ou dans les escaliers du collège !).
//
//  Bibliothèques à installer : "Adafruit BMP280 Library" (+ "Adafruit BusIO")
//                              "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches et adresses ----------
const int PIN_POTENTIOMETRE = A0;       // règle l'altitude connue (pour calibrer)
const int PIN_BOUTON = 2;               // INPUT_PULLUP : calibre la pression au niveau de la mer

Adafruit_BMP280 bmp;                    // capteur BMP280 en I2C (adresse 0x76 ou 0x77)
const int ADRESSE_BMP = 0x76;
const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float PRESSION_NIVEAU_MER_STANDARD_HPA = 1013.25;   // pression "normale" au niveau de la mer
const float ALTITUDE_MAX_REGLABLE_M = 2000.0;
const int NB_POINTS_HISTORIQUE = 19;               // 19 points espacés de 10 min = 3 heures d'historique
const unsigned long INTERVALLE_POINT_MS = 600000UL;   // un point toutes les 10 minutes
const unsigned long PERIODE_MESURE_MS = 10000;     // une mesure toutes les 10 secondes
const unsigned long ALTERNANCE_MS = 3000;
const unsigned long ANTI_REBOND_MS = 300;
const int NB_POINTS_MIN_TENDANCE = 4;              // il faut au moins 30 minutes d'historique pour parler de tendance
const float SEUIL_TENDANCE_HPA = 1.6;              // en dessous de ±1,6 hPa en 3 h : pression "stable"
const float SEUIL_CHUTE_RAPIDE_HPA = 6.0;          // chute de plus de 6 hPa en 3 h : le mauvais temps arrive vite
const int ZONE_MORTE = 3;

// Les 5 tendances possibles
const int TENDANCE_INCONNUE = 0;
const int TENDANCE_CHUTE_RAPIDE = 1;
const int TENDANCE_BAISSE = 2;
const int TENDANCE_STABLE = 3;
const int TENDANCE_HAUSSE = 4;

// ---------- 3. Variables ----------
float pressionHpa = 0.0;
float temperatureC = 0.0;
float pressionNiveauMerHpa = PRESSION_NIVEAU_MER_STANDARD_HPA;   // P0, pour calculer l'altitude
float altitudeM = 0.0;
float historique[NB_POINTS_HISTORIQUE];    // une moyenne de pression toutes les 10 minutes
int nbPoints = 0;
int indexHistorique = 0;
float sommePression = 0.0;                 // pour la moyenne des 10 dernières minutes
int nbEchantillons = 0;
float tendanceHpa3h = 0.0;
int tendance = TENDANCE_INCONNUE;
bool capteurPresent = true;
unsigned long derniereMesureMs = 0, dernierPointMs = 0, dernierChangementMs = 0, dernierAppuiMs = 0;
int pageAffichee = 0;
int boutonPrecedent = HIGH;
int brutStable = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Le capteur donne la pression en pascals (Pa). 1 hectopascal (hPa) = 100 pascals.
float pascalsVersHpa(float pascals) {
  return pascals / 100.0;
}

// ALTITUDE : la pression diminue quand on monte. Formule du baromètre (atmosphère standard) :
//        altitude = 44330 x ( 1 - (P / P0) ^ (1 / 5,255) )
// P = pression mesurée, P0 = pression au niveau de la mer. (Environ 1 hPa de moins tous les 8 mètres.)
float altitudeMetres(float pression, float pressionMer) {
  if (pression <= 0.0 || pressionMer <= 0.0) return 0.0;
  return 44330.0 * (1.0 - pow(pression / pressionMer, 1.0 / 5.255));
}

// CALIBRATION : si je connais mon altitude, je peux retrouver la pression "ramenée au niveau de la mer" P0 :
//        P0 = P / (1 - altitude / 44330) ^ 5,255
// C'est cette pression que donnent les stations météo (elles la ramènent toutes au niveau de la mer pour pouvoir comparer).
float pressionRamenee(float pression, float altitudeConnue) {
  return pression / pow(1.0 - altitudeConnue / 44330.0, 5.255);
}

// TENDANCE : de combien la pression a-t-elle changé, ramené à 3 heures ?
// Si on a seulement 60 min d'historique et -1 hPa : en 3 h, ça ferait -1 x (180 / 60) = -3 hPa.
float tendanceSur3Heures(float pressionActuelle, float pressionAncienne, int minutesEcoulees) {
  if (minutesEcoulees <= 0) return 0.0;
  return (pressionActuelle - pressionAncienne) * (180.0 / minutesEcoulees);
}

int classerTendance(float hpaPar3h) {
  if (hpaPar3h <= -SEUIL_CHUTE_RAPIDE_HPA) return TENDANCE_CHUTE_RAPIDE;
  if (hpaPar3h <= -SEUIL_TENDANCE_HPA) return TENDANCE_BAISSE;
  if (hpaPar3h >= SEUIL_TENDANCE_HPA) return TENDANCE_HAUSSE;
  return TENDANCE_STABLE;
}

const char* nomTendance(int t) {
  if (t == TENDANCE_CHUTE_RAPIDE) return "Chute rapide";
  if (t == TENDANCE_BAISSE) return "En baisse";
  if (t == TENDANCE_HAUSSE) return "En hausse";
  if (t == TENDANCE_STABLE) return "Stable";
  return "Mesure...";
}

// PRÉVISION (règle simple de marin, valable pour 3 à 6 heures) en combinant la pression et sa tendance.
const char* prevision(float pression, int t) {
  if (t == TENDANCE_INCONNUE) return "Patiente 30 min";
  if (t == TENDANCE_CHUTE_RAPIDE) return "Coup de vent?";
  if (t == TENDANCE_BAISSE) return pression < 1010.0 ? "Pluie probable" : "Temps qui change";
  if (t == TENDANCE_HAUSSE) return pression < 1010.0 ? "Embellie" : "Beau temps";
  if (pression >= 1020.0) return "Beau temps";
  if (pression < 1005.0) return "Temps instable";
  return "Temps stable";
}

// Potentiomètre -> altitude (0 à 2000 m, par pas de 10 m).
float potentiometreVersAltitude(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  return (float)((long)brut * 201 / 1024) * 10.0;
}

bool pressionPlausible(float hpa) {
  return hpa > 300.0 && hpa < 1100.0;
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

int arrondi(float x) { return (int)(x + (x >= 0 ? 0.5 : -0.5)); }

void afficherEcran() {
  char texte[24];
  if (!capteurPresent) { ecrireLigne(0, "BMP280 absent"); ecrireLigne(1, "Verifie SDA/SCL"); return; }
  if (pageAffichee == 0) {
    snprintf(texte, sizeof(texte), "%d hPa %dC", arrondi(pressionHpa), arrondi(temperatureC));
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "Altitude %dm", arrondi(altitudeM));
    ecrireLigne(1, texte);
  } else if (pageAffichee == 1) {
    if (tendance == TENDANCE_INCONNUE) {
      ecrireLigne(0, "Tendance 3h");
      ecrireLigne(1, "Mesure...");
    } else {
      int dix = arrondi(tendanceHpa3h * 10);
      snprintf(texte, sizeof(texte), "%s%d.%d hPa/3h", dix < 0 ? "-" : "+", abs(dix) / 10, abs(dix) % 10);
      ecrireLigne(0, texte);
      ecrireLigne(1, nomTendance(tendance));
    }
  } else {
    ecrireLigne(0, "Prevision");
    ecrireLigne(1, prevision(pressionHpa, tendance));
  }
}

// Enregistre un point toutes les 10 minutes (moyenne des mesures de la période) dans l'historique de 3 heures.
void ajouterPointHistorique(float moyenne) {
  historique[indexHistorique] = moyenne;
  indexHistorique = (indexHistorique + 1) % NB_POINTS_HISTORIQUE;
  if (nbPoints < NB_POINTS_HISTORIQUE) nbPoints = nbPoints + 1;
}

// Le point le plus ancien de l'historique.
float pointLePlusAncien() {
  int indexAncien = (nbPoints < NB_POINTS_HISTORIQUE) ? 0 : indexHistorique;
  return historique[indexAncien];
}

void mettreAJourTendance() {
  if (nbPoints < NB_POINTS_MIN_TENDANCE) { tendance = TENDANCE_INCONNUE; return; }
  int minutes = (nbPoints - 1) * 10;
  tendanceHpa3h = tendanceSur3Heures(pressionHpa, pointLePlusAncien(), minutes);
  tendance = classerTendance(tendanceHpa3h);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  capteurPresent = bmp.begin(ADRESSE_BMP);
  if (!capteurPresent) Serial.println("BMP280 introuvable : verifie le cablage (adresse 0x76 ou 0x77 ?).");
  brutStable = analogRead(PIN_POTENTIOMETRE);
  afficherEcran();
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton : calibre P0 d'après l'altitude réglée avec le potentiomètre.
  int bouton = digitalRead(PIN_BOUTON);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS && capteurPresent) {
    dernierAppuiMs = maintenantMs;
    float altitudeReglee = potentiometreVersAltitude(brutStable);
    pressionNiveauMerHpa = pressionRamenee(pressionHpa, altitudeReglee);
    Serial.print("Calibration : altitude connue "); Serial.print(altitudeReglee, 0);
    Serial.print(" m -> pression au niveau de la mer : "); Serial.print(pressionNiveauMerHpa, 1); Serial.println(" hPa");
    altitudeM = altitudeMetres(pressionHpa, pressionNiveauMerHpa);
    redessiner = true;
  }
  boutonPrecedent = bouton;

  int brut = analogRead(PIN_POTENTIOMETRE);
  int ecart = brut - brutStable;
  if (ecart < 0) ecart = -ecart;
  if (ecart > ZONE_MORTE) brutStable = brut;

  // 1. ATTENTE puis 2. ACTION : une mesure toutes les 10 secondes.
  if (capteurPresent && maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    float p = pascalsVersHpa(bmp.readPressure());
    if (pressionPlausible(p)) {
      // 3. TRAITEMENT : pression, altitude, historique, tendance.
      pressionHpa = p;
      temperatureC = bmp.readTemperature();
      altitudeM = altitudeMetres(pressionHpa, pressionNiveauMerHpa);
      sommePression = sommePression + p;
      nbEchantillons = nbEchantillons + 1;
      if (maintenantMs - dernierPointMs >= INTERVALLE_POINT_MS || nbPoints == 0) {
        dernierPointMs = maintenantMs;
        ajouterPointHistorique(sommePression / nbEchantillons);
        sommePression = 0.0;
        nbEchantillons = 0;
      }
      mettreAJourTendance();
      // 4. RÉSULTAT
      Serial.print("P = "); Serial.print(pressionHpa, 1); Serial.print(" hPa | T = "); Serial.print(temperatureC, 1);
      Serial.print(" C | altitude = "); Serial.print(altitudeM, 0); Serial.print(" m | ");
      Serial.print(nomTendance(tendance)); Serial.print(" : "); Serial.println(prevision(pressionHpa, tendance));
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
