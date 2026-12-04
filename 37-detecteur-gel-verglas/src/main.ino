// ============================================================
//  TP 37 - Le Détecteur de Gel et de Verglas
//  Carte : Arduino Uno
//  Matériel : capteur DHT22, 3 LED (bleue, orange, rouge) + 3 résistances de 220 ohms,
//             1 buzzer, écran LCD I2C
//
//  Principe : le VERGLAS est une fine couche de glace qui se forme sur la route quand
//  l'air est froid et humide. Le capteur mesure la température et l'humidité, l'Arduino
//  calcule le POINT DE ROSÉE (température à laquelle l'humidité de l'air se condense) et
//  annonce le risque de gel : de quoi prévenir les automobilistes et les cyclistes !
//
//  Bibliothèques à installer : "DHT sensor library" + "Adafruit Unified Sensor"
//                              "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_DHT = 2;
#define TYPE_CAPTEUR DHT22
const int PIN_LED_BLEUE = 4;       // pas de gel
const int PIN_LED_ORANGE = 5;      // risque de gel
const int PIN_LED_ROUGE = 6;       // gel / verglas
const int PIN_BUZZER = 8;

DHT capteur(PIN_DHT, TYPE_CAPTEUR);
const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const unsigned long PERIODE_MESURE_MS = 2000;
const unsigned long ALTERNANCE_MS = 3000;
// La route est souvent PLUS FROIDE que l'air (elle rayonne sa chaleur la nuit) : on se méfie dès 4 °C.
const float SEUIL_RISQUE_C = 4.0;
const float SEUIL_GEL_C = 1.0;
const float HUMIDITE_VERGLAS = 85.0;       // air très humide : l'eau est là, et elle va geler

const int NIVEAU_AUCUN = 0;
const int NIVEAU_RISQUE = 1;
const int NIVEAU_GEL = 2;
const int NIVEAU_VERGLAS = 3;

// ---------- 3. Variables ----------
float temperatureC = 0.0, humidite = 0.0, pointRoseeC = 0.0;
int niveau = NIVEAU_AUCUN;
bool mesureValide = false, erreurCapteur = false;
unsigned long derniereMesureMs = 0, dernierChangementMs = 0;
bool afficherConseil = false;
int bipsRestants = 0;
bool bipActif = false;
unsigned long dernierChangementBipMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// POINT DE ROSÉE : température à laquelle l'air devient saturé en vapeur d'eau (formule de Magnus) :
//    gamma = ln(humidité / 100) + a x T / (b + T)        pointRosée = b x gamma / (a - gamma)
// Si le point de rosée est négatif, l'eau de l'air se dépose sous forme de GIVRE (gelée blanche).
float calculerPointRosee(float tempC, float humiditePourcent) {
  const float a = 17.62;
  const float b = 243.12;
  if (humiditePourcent < 1.0) humiditePourcent = 1.0;
  float gamma = log(humiditePourcent / 100.0) + a * tempC / (b + tempC);
  return b * gamma / (a - gamma);
}

// Niveau de risque :
//   VERGLAS : il gèle (≤ 1 °C) ET l'air est très humide (≥ 85 %) : la route va se couvrir de glace
//   GEL     : il gèle (≤ 1 °C) mais l'air est plus sec
//   RISQUE  : l'air est à 4 °C ou moins : la route peut déjà être à 0 °C
int calculerNiveau(float tempC, float humiditePourcent) {
  if (tempC <= SEUIL_GEL_C && humiditePourcent >= HUMIDITE_VERGLAS) return NIVEAU_VERGLAS;
  if (tempC <= SEUIL_GEL_C) return NIVEAU_GEL;
  if (tempC <= SEUIL_RISQUE_C) return NIVEAU_RISQUE;
  return NIVEAU_AUCUN;
}

const char* nomNiveau(int n) {
  if (n == NIVEAU_AUCUN) return "Pas de gel";
  if (n == NIVEAU_RISQUE) return "Risque de gel";
  if (n == NIVEAU_GEL) return "Gel probable";
  return "VERGLAS !";
}

const char* conseil(int n) {
  if (n == NIVEAU_AUCUN) return "Route OK";
  if (n == NIVEAU_RISQUE) return "Couvre-toi";
  if (n == NIVEAU_GEL) return "Attention route";
  return "Roule doucement";
}

bool mesureValable(float t, float h) {
  return !isnan(t) && !isnan(h) && h >= 0.0 && h <= 100.0;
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
  if (erreurCapteur) { ecrireLigne(0, "Capteur DHT ?"); ecrireLigne(1, "Verifie le cable"); return; }
  if (!mesureValide) { ecrireLigne(0, "Mesure en cours"); ecrireLigne(1, ""); return; }
  snprintf(texte, sizeof(texte), "%dC %d%% Td%d", arrondi(temperatureC), arrondi(humidite), arrondi(pointRoseeC));
  ecrireLigne(0, texte);
  ecrireLigne(1, afficherConseil ? conseil(niveau) : nomNiveau(niveau));
}

void afficherLeds() {
  digitalWrite(PIN_LED_BLEUE, (mesureValide && niveau == NIVEAU_AUCUN) ? HIGH : LOW);
  digitalWrite(PIN_LED_ORANGE, (mesureValide && niveau == NIVEAU_RISQUE) ? HIGH : LOW);
  digitalWrite(PIN_LED_ROUGE, (mesureValide && niveau >= NIVEAU_GEL) ? HIGH : LOW);
}

void lancerBips(unsigned long maintenantMs, int nombre) {
  bipsRestants = nombre; bipActif = true; dernierChangementBipMs = maintenantMs; tone(PIN_BUZZER, 1200);
}

void gererBips(unsigned long maintenantMs) {
  if (bipsRestants <= 0 || maintenantMs - dernierChangementBipMs < 250) return;
  dernierChangementBipMs = maintenantMs;
  if (bipActif) { noTone(PIN_BUZZER); bipActif = false; bipsRestants = bipsRestants - 1; }
  else { tone(PIN_BUZZER, 1200); bipActif = true; }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED_BLEUE, OUTPUT);
  pinMode(PIN_LED_ORANGE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  capteur.begin();
  ecran.init();
  ecran.backlight();
  afficherEcran();
  Serial.println("Detecteur de gel pret.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : une mesure toutes les 2 secondes.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    float t = capteur.readTemperature();
    float h = capteur.readHumidity();
    if (!mesureValable(t, h)) {
      if (!erreurCapteur) Serial.println("ERREUR : le capteur DHT ne repond pas.");
      erreurCapteur = true;
      mesureValide = false;
    } else {
      // 3. TRAITEMENT : point de rosée, puis niveau de risque.
      erreurCapteur = false;
      temperatureC = t;
      humidite = h;
      pointRoseeC = calculerPointRosee(t, h);
      int ancienNiveau = niveau;
      bool premiere = !mesureValide;
      niveau = calculerNiveau(t, h);
      mesureValide = true;
      // 4. RÉSULTAT : un signal sonore seulement quand le danger AUGMENTE.
      if ((niveau > ancienNiveau || premiere) && niveau == NIVEAU_VERGLAS) lancerBips(maintenantMs, 3);
      else if ((niveau > ancienNiveau || premiere) && niveau == NIVEAU_GEL) lancerBips(maintenantMs, 1);
      Serial.print("T = "); Serial.print(t, 1); Serial.print(" C | humidite = "); Serial.print(h, 0);
      Serial.print(" % | point de rosee = "); Serial.print(pointRoseeC, 1); Serial.print(" C | ");
      Serial.print(nomNiveau(niveau)); Serial.print(" : "); Serial.println(conseil(niveau));
      if (t <= 0.0 && pointRoseeC >= t - 1.0 && humidite >= 90.0) Serial.println("  -> Gelee blanche probable (l'eau se depose en givre).");
    }
    redessiner = true;
  }

  if (maintenantMs - dernierChangementMs >= ALTERNANCE_MS) {
    dernierChangementMs = maintenantMs;
    afficherConseil = !afficherConseil;
    redessiner = true;
  }
  gererBips(maintenantMs);
  if (redessiner) {
    redessiner = false;
    afficherLeds();
    afficherEcran();
  }
}
