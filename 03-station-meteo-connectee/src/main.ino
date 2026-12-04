// ============================================================
//  TP 03 - La Station Météo Connectée
//  Carte : Arduino MKR WiFi 1010
//  Matériel : capteur DHT22 (ou DHT11), résistance 10 kohms
//
//  Principe : le capteur mesure la température et l'humidité.
//  L'Arduino calcule la moyenne des dernières mesures et le
//  "point de rosée", puis envoie tout sur Internet grâce à
//  Arduino IoT Cloud : tu peux regarder la météo de ta classe
//  depuis ton téléphone !
//
//  Bibliothèques à installer (Outils > Gérer les bibliothèques) :
//    - "DHT sensor library" (Adafruit)  + "Adafruit Unified Sensor"
//    - "ArduinoIoTCloud" + "Arduino_ConnectionHandler"
//      (s'installent aussi avec l'Arduino Cloud Agent / Create Agent)
// ============================================================

#include <DHT.h>
#include <ArduinoIoTCloud.h>
#include <Arduino_ConnectionHandler.h>
#include <math.h>

// ---------- 1. Tes identifiants (À REMPLIR !) ----------
// Le Wi-Fi de la salle :
const char WIFI_NOM[] = "NOM_DU_WIFI";
const char WIFI_MOT_DE_PASSE[] = "MOT_DE_PASSE_WIFI";
// Ces deux codes te sont donnés par Arduino IoT Cloud quand tu
// ajoutes ta carte (cloud.arduino.cc > Devices > Add Device).
// NE PARTAGE JAMAIS la clé secrète !
const char DEVICE_LOGIN_NAME[] = "IDENTIFIANT_DE_LA_CARTE";
const char DEVICE_KEY[] = "CLE_SECRETE_DE_LA_CARTE";

// ---------- 2. Les broches ----------
const int PIN_DHT = 2;            // fil DATA du capteur
#define TYPE_CAPTEUR DHT22        // mets DHT11 si tu as le capteur bleu

// ---------- 3. Les réglages ----------
const unsigned long PERIODE_MESURE_MS = 2000;   // le DHT22 a besoin de 2 s entre 2 mesures
const int NB_MESURES_MOYENNE = 5;               // moyenne des 5 dernières mesures
const float TEMPERATURE_GEL_C = 0.0;            // en dessous : alerte gel
const float TEMPERATURE_CANICULE_C = 30.0;      // au-dessus : alerte chaleur

DHT capteur(PIN_DHT, TYPE_CAPTEUR);

// ---------- 4. Les variables envoyées sur le Cloud ----------
// Ces variables sont "surveillées" par le Cloud : quand elles changent,
// le Cloud les reçoit et les affiche sur ton tableau de bord.
float temperature = 0.0;        // température instantanée en °C
float temperatureMoyenne = 0.0; // moyenne glissante en °C
float humidite = 0.0;           // humidité de l'air en %
float pointRosee = 0.0;         // température de condensation en °C
bool alerteGel = false;         // true s'il gèle

// ---------- 5. Autres variables ----------
float dernieresMesures[NB_MESURES_MOYENNE];   // mémoire des dernières températures
int nbMesuresStockees = 0;                    // combien on en a déjà
int prochaineCase = 0;                        // où ranger la prochaine
int nbErreursLecture = 0;                     // compteur de ratés du capteur
unsigned long derniereMesureMs = 0;

// Connexion Wi-Fi utilisée par le Cloud
WiFiConnectionHandler ArduinoIoTPreferredConnection(WIFI_NOM, WIFI_MOT_DE_PASSE);

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Range une température dans la mémoire (qui garde les 5 dernières).
// Quand le tableau est plein, la plus ancienne valeur est écrasée.
void ajouterMesure(float tempC) {
  dernieresMesures[prochaineCase] = tempC;
  prochaineCase = (prochaineCase + 1) % NB_MESURES_MOYENNE;   // revient à 0 après la dernière case
  if (nbMesuresStockees < NB_MESURES_MOYENNE) {
    nbMesuresStockees = nbMesuresStockees + 1;
  }
}

// Moyenne = (somme des valeurs) / (nombre de valeurs)
float calculerMoyenne() {
  if (nbMesuresStockees == 0) return 0.0;
  float somme = 0.0;
  for (int i = 0; i < nbMesuresStockees; i++) {
    somme = somme + dernieresMesures[i];
  }
  return somme / nbMesuresStockees;
}

// Point de rosée = température à laquelle l'air devient saturé en vapeur
// d'eau : la buée apparaît (comme sur un verre d'eau glacée).
// Formule de Magnus (a et b sont des constantes mesurées par les physiciens) :
//    gamma = ln(humidité / 100) + a x T / (b + T)
//    pointRosée = b x gamma / (a - gamma)
float calculerPointRosee(float tempC, float humiditePourcent) {
  const float a = 17.62;
  const float b = 243.12;
  if (humiditePourcent < 1.0) humiditePourcent = 1.0;   // ln(0) est impossible
  float gamma = log(humiditePourcent / 100.0) + a * tempC / (b + tempC);
  return b * gamma / (a - gamma);
}

// Une phrase pour décrire le confort (sans accent pour le Moniteur Série).
const char* decrireConfort(float tempC, float humiditePourcent) {
  if (tempC <= TEMPERATURE_GEL_C) return "Il gele !";
  if (tempC >= TEMPERATURE_CANICULE_C) return "Il fait tres chaud";
  if (humiditePourcent < 30.0) return "Air sec";
  if (humiditePourcent > 70.0) return "Air humide";
  return "Confortable";
}

// Une mesure est valable si le capteur a répondu (pas "NaN" = Not a Number).
bool mesureValable(float tempC, float humiditePourcent) {
  return !isnan(tempC) && !isnan(humiditePourcent);
}

// ============================================================
//  FONCTIONS "MATÉRIEL" ET "CLOUD"
// ============================================================

// Déclare au Cloud les variables à surveiller.
// READ = le Cloud peut lire la variable, mais pas la modifier.
// 10 * SECONDS = envoi au maximum toutes les 10 secondes.
void declarerProprietesCloud() {
  ArduinoCloud.setBoardId(DEVICE_LOGIN_NAME);
  ArduinoCloud.setSecretDeviceKey(DEVICE_KEY);
  ArduinoCloud.addProperty(temperature, READ, 10 * SECONDS, NULL);
  ArduinoCloud.addProperty(temperatureMoyenne, READ, 10 * SECONDS, NULL);
  ArduinoCloud.addProperty(humidite, READ, 10 * SECONDS, NULL);
  ArduinoCloud.addProperty(pointRosee, READ, 10 * SECONDS, NULL);
  ArduinoCloud.addProperty(alerteGel, READ, 10 * SECONDS, NULL);
}

// Fait une mesure et met à jour les variables du Cloud.
void faireUneMesure() {
  float tempLue = capteur.readTemperature();    // en degrés Celsius
  float humLue = capteur.readHumidity();        // en pourcentage

  // Capteur débranché ou raté ? On garde les anciennes valeurs.
  if (!mesureValable(tempLue, humLue)) {
    nbErreursLecture = nbErreursLecture + 1;
    Serial.println("Erreur de lecture du capteur DHT, verifie le cablage !");
    return;
  }

  temperature = tempLue;
  humidite = humLue;
  ajouterMesure(temperature);
  temperatureMoyenne = calculerMoyenne();
  pointRosee = calculerPointRosee(temperature, humidite);
  alerteGel = (temperature <= TEMPERATURE_GEL_C);

  Serial.print("Temperature : ");
  Serial.print(temperature, 1);
  Serial.print(" C (moyenne ");
  Serial.print(temperatureMoyenne, 1);
  Serial.print(" C) | Humidite : ");
  Serial.print(humidite, 0);
  Serial.print(" % | Point de rosee : ");
  Serial.print(pointRosee, 1);
  Serial.print(" C | ");
  Serial.println(decrireConfort(temperature, humidite));
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  delay(1500);          // laisse le temps d'ouvrir le Moniteur Série

  capteur.begin();

  declarerProprietesCloud();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);   // lance la connexion
  ArduinoCloud.printDebugInfo();
}

void loop() {
  // 1. ATTENTE : cette ligne maintient la connexion avec Internet.
  //    Elle doit être appelée le plus souvent possible : jamais de delay() long !
  ArduinoCloud.update();

  // 2. ACTION + 3. TRAITEMENT + 4. RÉSULTAT : toutes les 2 secondes.
  unsigned long maintenantMs = millis();
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    faireUneMesure();
  }
}
