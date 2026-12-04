// ============================================================
//  TP 21 - L'Inspecteur de la Chaîne du Froid
//  Carte : Arduino Uno (ou MKR WiFi 1010)
//  Matériel : sonde de température étanche DS18B20, résistance de
//             4,7 kohms (pull-up), 2 LED (bleue, rouge) + 2 résistances 220 ohms
//
//  Principe : les aliments se conservent au FROID (4 °C ou moins) car les
//  BACTÉRIES se multiplient très vite à température ambiante. L'inspecteur
//  mesure la température d'un aliment et chronomètre le temps passé "hors du
//  froid". Si le total dépasse 2 heures : la chaîne du froid est ROMPUE !
//
//  Bibliothèques à installer : "OneWire" et "DallasTemperature"
// ============================================================

#include <OneWire.h>
#include <DallasTemperature.h>
#include <math.h>

// ---------- 1. Les broches ----------
const int PIN_SONDE = 2;           // fil de données de la sonde (+ résistance 4,7 kohms vers 5 V)
const int PIN_LED_BLEUE = 4;       // tout va bien : au froid
const int PIN_LED_ROUGE = 5;       // alerte !

OneWire busOneWire(PIN_SONDE);
DallasTemperature capteurs(&busOneWire);

// ---------- 2. Les réglages ----------
const float TEMPERATURE_MAX_FROID_C = 4.0;     // limite légale pour la plupart des denrées réfrigérées
const float TEMPERATURE_ZONE_DANGER_HAUTE_C = 60.0;   // au-dessus de 60 °C la plupart des bactéries meurent
const float LIMITE_CUMUL_MINUTES = 120.0;      // 2 heures cumulées hors du froid maximum

// FACTEUR_TEMPS : pour la démonstration en classe, on peut ACCÉLÉRER le temps !
//   1  = temps réel      60 = 1 seconde de classe compte pour 1 minute
const unsigned long FACTEUR_TEMPS = 1;

const unsigned long PERIODE_MESURE_MS = 2000;      // une mesure toutes les 2 s
const unsigned long TEMPS_CONVERSION_MS = 800;     // la sonde a besoin de 750 ms pour mesurer en 12 bits
const unsigned long PERIODE_AFFICHAGE_MS = 10000;
const unsigned long PERIODE_PENTE_MS = 60000;      // la pente (°C par minute) est calculée chaque minute
const unsigned long PERIODE_CLIGNOTEMENT_MS = 250;

// Les statuts de la chaîne du froid
const int STATUT_OK = 0;           // au froid
const int STATUT_ALERTE = 1;       // hors du froid, le temps compte
const int STATUT_ROMPUE = 2;       // plus de 2 h cumulées hors du froid
const int STATUT_ERREUR = 3;       // sonde introuvable

// ---------- 3. Variables ----------
float temperatureC = 0.0;
bool temperatureConnue = false;
bool conversionEnCours = false;
unsigned long debutConversionMs = 0;
unsigned long derniereMesureMs = 0;
unsigned long dernierEchantillonMs = 0;
unsigned long dernierAffichageMs = 0;

double cumulHorsFroidMinutes = 0.0;    // temps cumulé au-dessus de 4 °C (en minutes "virtuelles")
double nbDoublementsBacteries = 0.0;   // combien de fois la population a doublé
int statut = STATUT_OK;
int nbErreursSonde = 0;
float temperatureMin = 100.0;
float temperatureMax = -100.0;

float temperaturePrecedentePente = 0.0;
unsigned long dernierePenteMs = 0;
float penteCParMinute = 0.0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// L'aliment est-il HORS du froid ?
bool estHorsFroid(float tempC) {
  return tempC > TEMPERATURE_MAX_FROID_C;
}

// Temps (en minutes) que met une population de bactéries pour DOUBLER, selon la température.
// Valeurs PÉDAGOGIQUES approximatives (elles dépendent de la bactérie !) :
//   au froid (≤ 4 °C) : quasiment pas de multiplication -> on renvoie 0 (= pas de croissance)
//   plus il fait chaud, plus c'est rapide... jusqu'à ~37 °C, la température du corps.
//   au-dessus de 60 °C : les bactéries meurent -> 0
float tempsDoublementMinutes(float tempC) {
  if (tempC <= TEMPERATURE_MAX_FROID_C) return 0.0;
  if (tempC < 10.0) return 180.0;
  if (tempC < 20.0) return 90.0;
  if (tempC < 30.0) return 40.0;
  if (tempC < 45.0) return 20.0;
  if (tempC <= TEMPERATURE_ZONE_DANGER_HAUTE_C) return 40.0;
  return 0.0;
}

// Si la population DOUBLE n fois, elle est multipliée par 2^n (puissance de 2).
// Exemple : 3 doublements -> 2 x 2 x 2 = 8 fois plus de bactéries.
double facteurMultiplication(double nbDoublements) {
  return pow(2.0, nbDoublements);
}

// Statut de la chaîne du froid.
int calculerStatut(float tempC, double cumulMinutes) {
  if (cumulMinutes >= LIMITE_CUMUL_MINUTES) return STATUT_ROMPUE;
  if (estHorsFroid(tempC)) return STATUT_ALERTE;
  return STATUT_OK;
}

// Conversion : millisecondes -> minutes (1 min = 60 000 ms), multipliée par le facteur d'accélération.
double millisecondesVersMinutes(unsigned long ms) {
  return (double)ms * FACTEUR_TEMPS / 60000.0;
}

// Pente (°C par minute) : (nouvelle - ancienne) / durée.
// Un aliment bien isolé a une pente faible (INERTIE THERMIQUE).
float calculerPente(float ancienneTemp, float nouvelleTemp, unsigned long dureeMs) {
  if (dureeMs == 0) return 0.0;
  return (nouvelleTemp - ancienneTemp) / (dureeMs / 60000.0);
}

// Une température plausible pour un DS18B20 (-55 à +125 °C ; -127 = erreur de lecture).
bool temperatureValable(float tempC) {
  return tempC > -55.0 && tempC <= 125.0;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

void afficherLeds(unsigned long maintenantMs) {
  bool clignote = ((maintenantMs / PERIODE_CLIGNOTEMENT_MS) % 2) == 0;
  bool bleue = false, rouge = false;
  if (statut == STATUT_OK) {
    bleue = true;
  } else if (statut == STATUT_ALERTE) {
    rouge = true;
  } else if (statut == STATUT_ROMPUE) {
    rouge = clignote;                          // rouge qui clignote : chaîne rompue !
  } else {
    bleue = clignote;                          // erreur : bleu et rouge clignotent en alternance
    rouge = !clignote;
  }
  digitalWrite(PIN_LED_BLEUE, bleue ? HIGH : LOW);
  digitalWrite(PIN_LED_ROUGE, rouge ? HIGH : LOW);
}

void afficherSerie() {
  Serial.print("T = ");
  Serial.print(temperatureC, 1);
  Serial.print(" C | hors du froid : ");
  Serial.print(cumulHorsFroidMinutes, 0);
  Serial.print(" min | bacteries x");
  Serial.print(facteurMultiplication(nbDoublementsBacteries), 1);
  Serial.print(" | pente ");
  Serial.print(penteCParMinute, 2);
  Serial.print(" C/min | ");
  if (statut == STATUT_OK) Serial.println("CHAINE DU FROID OK");
  else if (statut == STATUT_ALERTE) Serial.println("ATTENTION : hors du froid !");
  else if (statut == STATUT_ROMPUE) Serial.println("CHAINE DU FROID ROMPUE : ne pas consommer !");
  else Serial.println("ERREUR SONDE");
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED_BLEUE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  capteurs.begin();
  capteurs.setWaitForConversion(false);        // ne bloque pas le programme pendant la mesure (750 ms)
  if (capteurs.getDeviceCount() == 0) {
    Serial.println("Sonde DS18B20 introuvable : verifie le cablage et la resistance de 4,7 kohms !");
  }
  Serial.println("Inspecteur de la chaine du froid pret.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : on demande une mesure toutes les 2 s...
  if (!conversionEnCours && maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    capteurs.requestTemperatures();
    conversionEnCours = true;
    debutConversionMs = maintenantMs;
    derniereMesureMs = maintenantMs;
  }

  // ... et on lit le résultat 800 ms plus tard.
  if (conversionEnCours && maintenantMs - debutConversionMs >= TEMPS_CONVERSION_MS) {
    conversionEnCours = false;
    float lecture = capteurs.getTempCByIndex(0);

    if (!temperatureValable(lecture)) {
      // Erreur de lecture : sonde débranchée ?
      nbErreursSonde = nbErreursSonde + 1;
      if (statut != STATUT_ERREUR) Serial.println("ERREUR : sonde DS18B20 introuvable !");
      statut = STATUT_ERREUR;
    } else {
      // 3. TRAITEMENT : on ajoute au cumul le temps écoulé depuis la dernière mesure, SI l'aliment était hors du froid.
      if (temperatureConnue && estHorsFroid(temperatureC)) {
        unsigned long dureeMs = maintenantMs - dernierEchantillonMs;
        double minutes = millisecondesVersMinutes(dureeMs);
        cumulHorsFroidMinutes = cumulHorsFroidMinutes + minutes;
        float doublement = tempsDoublementMinutes(temperatureC);
        if (doublement > 0.0) nbDoublementsBacteries = nbDoublementsBacteries + minutes / doublement;
      }
      dernierEchantillonMs = maintenantMs;
      temperatureC = lecture;
      if (!temperatureConnue) {
        temperaturePrecedentePente = lecture;
        dernierePenteMs = maintenantMs;
      }
      temperatureConnue = true;
      if (lecture < temperatureMin) temperatureMin = lecture;
      if (lecture > temperatureMax) temperatureMax = lecture;
      int ancienStatut = statut;
      statut = calculerStatut(temperatureC, cumulHorsFroidMinutes);
      if (statut == STATUT_ROMPUE && ancienStatut != STATUT_ROMPUE) {
        Serial.println("!!! CHAINE DU FROID ROMPUE : plus de 2 h hors du froid !!!");
      }
    }
  }

  // Pente de température chaque minute (inertie thermique).
  if (temperatureConnue && maintenantMs - dernierePenteMs >= PERIODE_PENTE_MS) {
    penteCParMinute = calculerPente(temperaturePrecedentePente, temperatureC, maintenantMs - dernierePenteMs);
    temperaturePrecedentePente = temperatureC;
    dernierePenteMs = maintenantMs;
  }

  // 4. RÉSULTAT : LED en continu, Moniteur Série toutes les 10 s.
  afficherLeds(maintenantMs);
  if (temperatureConnue && maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    afficherSerie();
  }
}
