// ============================================================
//  TP 34 - L'Indice de Chaleur et l'Alerte Canicule
//  Carte : Arduino Uno
//  Matériel : capteur DHT22 (température + humidité), 3 LED (verte, orange, rouge)
//             + 3 résistances de 220 ohms, 1 buzzer, écran LCD I2C
//
//  Principe : il fait 32 °C, mais est-ce qu'on a vraiment chaud comme à 32 °C ?
//  Quand l'air est HUMIDE, la sueur s'évapore mal : le corps ne se refroidit plus bien
//  et on se sent comme s'il faisait bien plus chaud. Cette température RESSENTIE s'appelle
//  l'indice de chaleur. Plus elle est haute, plus il faut faire attention à son corps !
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
const int PIN_LED_VERTE = 4;
const int PIN_LED_ORANGE = 5;
const int PIN_LED_ROUGE = 6;
const int PIN_BUZZER = 8;

DHT capteur(PIN_DHT, TYPE_CAPTEUR);
const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const unsigned long PERIODE_MESURE_MS = 2000;     // le DHT22 a besoin de 2 s entre deux mesures
const unsigned long ALTERNANCE_MS = 3000;

// Niveaux de risque selon la température ressentie
const int NIVEAU_NORMAL = 0;      // moins de 27 °C
const int NIVEAU_PRUDENCE = 1;    // 27 à 32 °C
const int NIVEAU_VIGILANCE = 2;   // 32 à 41 °C
const int NIVEAU_DANGER = 3;      // 41 °C et plus
const float SEUIL_PRUDENCE_C = 27.0;
const float SEUIL_VIGILANCE_C = 32.0;
const float SEUIL_DANGER_C = 41.0;

// ---------- 3. Variables ----------
float temperatureC = 0.0, humidite = 0.0, ressentiC = 0.0;
int niveau = NIVEAU_NORMAL;
bool mesureValide = false;
bool erreurCapteur = false;
unsigned long derniereMesureMs = 0, dernierChangementMs = 0;
bool afficherConseil = false;
int bipsRestants = 0;
bool bipActif = false;
unsigned long dernierChangementBipMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

float celsiusVersFahrenheit(float c) { return c * 9.0 / 5.0 + 32.0; }
float fahrenheitVersCelsius(float f) { return (f - 32.0) * 5.0 / 9.0; }

// INDICE DE CHALEUR (formule de Rothfusz, utilisée par les services météo américains) :
// c'est une formule de degré 2 en température T (en °F) et en humidité H (en %).
// Elle n'a de sens qu'à partir d'environ 27 °C : en dessous, il n'y a pas de "chaleur étouffante".
float indiceChaleurC(float temperatureCelsius, float humiditePourcent) {
  float t = celsiusVersFahrenheit(temperatureCelsius);
  float h = humiditePourcent;
  // Formule simplifiée pour les températures modérées.
  float simple = 0.5 * (t + 61.0 + (t - 68.0) * 1.2 + h * 0.094);
  if ((simple + t) / 2.0 < 80.0) return fahrenheitVersCelsius(simple < t ? t : simple);
  float indice = -42.379 + 2.04901523 * t + 10.14333127 * h - 0.22475541 * t * h
                 - 0.00683783 * t * t - 0.05481717 * h * h + 0.00122874 * t * t * h
                 + 0.00085282 * t * h * h - 0.00000199 * t * t * h * h;
  // Petites corrections de la formule pour l'air très sec ou très humide.
  if (h < 13.0 && t >= 80.0 && t <= 112.0) indice = indice - ((13.0 - h) / 4.0) * sqrt((17.0 - fabs(t - 95.0)) / 17.0);
  if (h > 85.0 && t >= 80.0 && t <= 87.0) indice = indice + ((h - 85.0) / 10.0) * ((87.0 - t) / 5.0);
  return fahrenheitVersCelsius(indice);
}

int calculerNiveau(float ressenti) {
  if (ressenti >= SEUIL_DANGER_C) return NIVEAU_DANGER;
  if (ressenti >= SEUIL_VIGILANCE_C) return NIVEAU_VIGILANCE;
  if (ressenti >= SEUIL_PRUDENCE_C) return NIVEAU_PRUDENCE;
  return NIVEAU_NORMAL;
}

const char* nomNiveau(int n) {
  if (n == NIVEAU_NORMAL) return "Normal";
  if (n == NIVEAU_PRUDENCE) return "Prudence";
  if (n == NIVEAU_VIGILANCE) return "Vigilance";
  return "DANGER";
}

const char* conseil(int n) {
  if (n == NIVEAU_NORMAL) return "Rien a signaler";
  if (n == NIVEAU_PRUDENCE) return "Bois de l'eau";
  if (n == NIVEAU_VIGILANCE) return "Evite l'effort";
  return "Reste a l'ombre!";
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

void afficherEcran() {
  char texte[24];
  if (erreurCapteur) {
    ecrireLigne(0, "Capteur DHT ?");
    ecrireLigne(1, "Verifie le cable");
    return;
  }
  if (!mesureValide) {
    ecrireLigne(0, "Mesure en cours");
    ecrireLigne(1, "");
    return;
  }
  snprintf(texte, sizeof(texte), "%dC %d%% res:%dC", (int)(temperatureC + (temperatureC >= 0 ? 0.5 : -0.5)), (int)(humidite + 0.5), (int)(ressentiC + (ressentiC >= 0 ? 0.5 : -0.5)));
  ecrireLigne(0, texte);
  ecrireLigne(1, afficherConseil ? conseil(niveau) : nomNiveau(niveau));
}

void afficherLeds() {
  digitalWrite(PIN_LED_VERTE, (mesureValide && niveau == NIVEAU_NORMAL) ? HIGH : LOW);
  digitalWrite(PIN_LED_ORANGE, (mesureValide && (niveau == NIVEAU_PRUDENCE || niveau == NIVEAU_VIGILANCE)) ? HIGH : LOW);
  digitalWrite(PIN_LED_ROUGE, (mesureValide && niveau == NIVEAU_DANGER) ? HIGH : LOW);
}

void lancerBips(unsigned long maintenantMs, int nombre) {
  bipsRestants = nombre;
  bipActif = true;
  dernierChangementBipMs = maintenantMs;
  tone(PIN_BUZZER, 1800);
}

void gererBips(unsigned long maintenantMs) {
  if (bipsRestants <= 0 || maintenantMs - dernierChangementBipMs < 200) return;
  dernierChangementBipMs = maintenantMs;
  if (bipActif) { noTone(PIN_BUZZER); bipActif = false; bipsRestants = bipsRestants - 1; }
  else { tone(PIN_BUZZER, 1800); bipActif = true; }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_ORANGE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  capteur.begin();
  ecran.init();
  ecran.backlight();
  afficherEcran();
  Serial.println("Indice de chaleur pret.");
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
      // 3. TRAITEMENT : température ressentie, puis niveau.
      erreurCapteur = false;
      temperatureC = t;
      humidite = h;
      ressentiC = indiceChaleurC(t, h);
      int ancienNiveau = niveau;
      niveau = calculerNiveau(ressentiC);
      bool premiereMesure = !mesureValide;
      mesureValide = true;
      // 4. RÉSULTAT : des bips seulement quand on ENTRE en vigilance ou en danger.
      if (niveau > ancienNiveau || (premiereMesure && niveau >= NIVEAU_VIGILANCE)) {
        if (niveau == NIVEAU_DANGER) lancerBips(maintenantMs, 3);
        else if (niveau == NIVEAU_VIGILANCE) lancerBips(maintenantMs, 1);
      }
      Serial.print("T = "); Serial.print(t, 1); Serial.print(" C | humidite = "); Serial.print(h, 0);
      Serial.print(" % | ressenti = "); Serial.print(ressentiC, 1); Serial.print(" C | "); Serial.print(nomNiveau(niveau));
      Serial.print(" : "); Serial.println(conseil(niveau));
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
