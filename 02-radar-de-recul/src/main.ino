// ============================================================
//  TP 02 - Le Radar de Recul
//  Carte : Arduino Uno
//  Matériel : capteur à ultrasons HC-SR04, 3 LED (verte, orange,
//             rouge) + 3 résistances 220 ohms, 1 buzzer piézo
//
//  Principe : le capteur envoie un "bip" ultrasonore inaudible.
//  L'écho revient après avoir rebondi sur un obstacle. Plus
//  l'obstacle est proche, plus l'écho revient vite !
//  Distance = vitesse du son x temps / 2  (aller-retour).
//  Les LED et le buzzer préviennent comme sur une voiture.
//
//  Aucune bibliothèque nécessaire.
// ============================================================

// ---------- 1. Les broches ----------
const int PIN_TRIG = 9;        // le capteur ÉMET quand on met cette broche à HIGH
const int PIN_ECHO = 10;       // le capteur RENVOIE la durée de l'écho ici
const int PIN_LED_VERTE = 4;
const int PIN_LED_ORANGE = 5;
const int PIN_LED_ROUGE = 6;
const int PIN_BUZZER = 7;

// ---------- 2. Les réglages ----------
// Vitesse du son dans l'air à 20 °C : 343 m/s = 0,0343 cm par microseconde.
const float VITESSE_SON_CM_PAR_US = 0.0343;

const float DISTANCE_LOIN_CM = 100.0;     // au-delà : tout est vert
const float DISTANCE_PROCHE_CM = 50.0;    // en dessous : orange
const float DISTANCE_DANGER_CM = 20.0;    // en dessous : rouge
const float DISTANCE_COLLISION_CM = 8.0;  // en dessous : bip continu

const unsigned long PERIODE_MESURE_MS = 60;     // une mesure toutes les 60 ms
const unsigned long DELAI_MAX_ECHO_US = 30000;  // 30 ms = environ 5 m, au-delà on abandonne
const int FREQUENCE_BIP_HZ = 2000;              // note du buzzer
const unsigned long DUREE_BIP_MS = 40;          // un bip dure 40 ms

// Niveaux d'alerte (un niveau = un état du radar)
const int NIVEAU_AUCUN = 0;      // pas d'obstacle détecté
const int NIVEAU_VERT = 1;       // obstacle loin
const int NIVEAU_ORANGE = 2;     // attention
const int NIVEAU_ROUGE = 3;      // danger
const int NIVEAU_COLLISION = 4;  // stop !

// ---------- 3. Variables qui évoluent ----------
unsigned long derniereMesureMs = 0;
unsigned long debutBipMs = 0;
unsigned long dernierBipMs = 0;
float distanceCm = -1.0;                 // -1 = pas de mesure valable
int niveauActuel = NIVEAU_AUCUN;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Transforme la durée de l'écho (en microsecondes) en distance (en cm).
// Formule : distance = vitesse x temps / 2
// On divise par 2 car le son fait l'ALLER (vers l'obstacle) et le RETOUR.
// Si le capteur ne reçoit rien, pulseIn() renvoie 0 : on renvoie -1.
float dureeVersDistanceCm(unsigned long dureeUs) {
  if (dureeUs == 0) return -1.0;
  return dureeUs * VITESSE_SON_CM_PAR_US / 2.0;
}

// Choisit le niveau d'alerte selon la distance.
int calculerNiveau(float distance) {
  if (distance < 0) return NIVEAU_AUCUN;
  if (distance < DISTANCE_COLLISION_CM) return NIVEAU_COLLISION;
  if (distance < DISTANCE_DANGER_CM) return NIVEAU_ROUGE;
  if (distance < DISTANCE_PROCHE_CM) return NIVEAU_ORANGE;
  return NIVEAU_VERT;
}

// Temps (ms) entre deux bips : plus c'est proche, plus ça bipe vite.
// Retourne 0 si le buzzer doit rester muet (obstacle loin ou absent).
unsigned long pauseEntreBipsMs(int niveau) {
  if (niveau == NIVEAU_ORANGE) return 600;
  if (niveau == NIVEAU_ROUGE) return 200;
  return 0;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

// Envoie une impulsion et mesure la durée de l'écho (en microsecondes).
float mesurerDistanceCm() {
  // On s'assure que TRIG est bas, puis on envoie 10 µs à HIGH : c'est le "top départ".
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // pulseIn mesure combien de temps ECHO reste à HIGH = durée de l'aller-retour.
  unsigned long dureeUs = pulseIn(PIN_ECHO, HIGH, DELAI_MAX_ECHO_US);
  return dureeVersDistanceCm(dureeUs);
}

// Allume la LED correspondant au niveau (une seule à la fois).
void afficherLed(int niveau) {
  digitalWrite(PIN_LED_VERTE, niveau == NIVEAU_VERT ? HIGH : LOW);
  digitalWrite(PIN_LED_ORANGE, niveau == NIVEAU_ORANGE ? HIGH : LOW);
  // En collision, la LED rouge reste allumée aussi.
  digitalWrite(PIN_LED_ROUGE, (niveau == NIVEAU_ROUGE || niveau == NIVEAU_COLLISION) ? HIGH : LOW);
}

// Gère le buzzer sans jamais bloquer le programme.
void gererBuzzer(unsigned long maintenantMs) {
  if (niveauActuel == NIVEAU_COLLISION) {
    tone(PIN_BUZZER, FREQUENCE_BIP_HZ);   // bip continu
    return;
  }

  unsigned long pauseMs = pauseEntreBipsMs(niveauActuel);
  if (pauseMs == 0) {
    noTone(PIN_BUZZER);                   // silence
    return;
  }

  // Un bip dure DUREE_BIP_MS, puis on se tait jusqu'au bip suivant.
  if (maintenantMs - dernierBipMs >= pauseMs) {
    tone(PIN_BUZZER, FREQUENCE_BIP_HZ);
    debutBipMs = maintenantMs;
    dernierBipMs = maintenantMs;
  } else if (maintenantMs - debutBipMs >= DUREE_BIP_MS) {
    noTone(PIN_BUZZER);
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_ORANGE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  Serial.println("Radar de recul pret !");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : une mesure toutes les 60 ms.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    distanceCm = mesurerDistanceCm();

    // 3. TRAITEMENT : quel niveau d'alerte ?
    niveauActuel = calculerNiveau(distanceCm);

    // 4. RÉSULTAT : LED + affichage sur l'ordinateur.
    afficherLed(niveauActuel);
    Serial.print("Distance : ");
    if (distanceCm < 0) {
      Serial.println("aucun obstacle");
    } else {
      Serial.print(distanceCm, 1);
      Serial.println(" cm");
    }
  }

  // Le buzzer est géré à chaque tour de loop() pour des bips bien réguliers.
  gererBuzzer(maintenantMs);
}
