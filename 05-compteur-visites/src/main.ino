// ============================================================
//  TP 05 - Le Compteur de Visites
//  Carte : Arduino Uno (ou MKR WiFi 1010)
//  Matériel : capteur à ultrasons HC-SR04, écran LCD 16x2 I2C
//
//  Principe : le capteur surveille une porte (ou un couloir).
//  Quand quelqu'un passe devant, la distance mesurée devient
//  soudain beaucoup plus courte : c'est un passage ! L'Arduino
//  compte les visiteurs, calcule la moyenne par minute et
//  affiche tout sur l'écran.
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------- 1. Les broches ----------
const int PIN_TRIG = 9;
const int PIN_ECHO = 10;
const int PIN_BOUTON_RAZ = 2;      // bouton pour remettre le compteur à zéro (avec pull-down 10 kohms)

// L'écran LCD I2C : adresse 0x27 (parfois 0x3F), 16 colonnes, 2 lignes.
const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float VITESSE_SON_CM_PAR_US = 0.0343;     // 343 m/s exprimés en cm par microseconde
const unsigned long DELAI_MAX_ECHO_US = 20000;  // on abandonne après 20 ms (environ 3 m)
const unsigned long PERIODE_MESURE_MS = 50;     // 20 mesures par seconde
const float DISTANCE_MIN_CM = 2.0;              // en dessous : mesure absurde, on ignore
const float MARGE_DETECTION_CM = 30.0;          // quelqu'un est présent si la distance est 30 cm plus courte que la normale
const unsigned long DELAI_ANTI_DOUBLON_MS = 500;// après un passage, on ignore 0,5 s (même personne)
const unsigned long CALIBRATION_MS = 1500;      // au démarrage : on mesure la distance du mur "vide"
const unsigned long PERIODE_AFFICHAGE_MS = 250;

// ---------- 3. Variables ----------
float distanceReferenceCm = 0.0;     // distance quand il n'y a PERSONNE (le mur d'en face)
float sommeCalibration = 0.0;        // pour calculer la moyenne pendant la calibration
int nbMesuresCalibration = 0;
bool calibrationFinie = false;

bool personnePresente = false;       // true tant que quelqu'un est devant le capteur
int nbVisiteurs = 0;                 // le compteur !
unsigned long dernierPassageMs = 0;
unsigned long debutProgrammeMs = 0;
unsigned long derniereMesureMs = 0;
unsigned long dernierAffichageMs = 0;
float derniereDistanceCm = -1.0;

int boutonRazPrecedent = LOW;

// Mémoire de ce qui est déjà affiché (pour ne redessiner que si ça change)
bool messageCalibrationAffiche = false;
int dernierNbAffiche = -1;
int derniereMoyenneAffichee = -1;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Durée de l'écho (µs) -> distance (cm). Distance = vitesse x temps / 2 (aller-retour).
float dureeVersDistanceCm(unsigned long dureeUs) {
  if (dureeUs == 0) return -1.0;     // pas d'écho
  return dureeUs * VITESSE_SON_CM_PAR_US / 2.0;
}

// Quelqu'un est-il devant le capteur ?
// Oui si la mesure est valable ET beaucoup plus courte que la distance de référence.
bool quelquUnEstLa(float distanceCm, float referenceCm) {
  if (distanceCm < DISTANCE_MIN_CM) return false;     // mesure ratée (-1) ou absurde
  return distanceCm < (referenceCm - MARGE_DETECTION_CM);
}

// Moyenne de visiteurs par minute depuis le démarrage.
// Formule : visiteurs / (temps écoulé en minutes) = visiteurs x 60 000 / temps en ms
float moyenneParMinute(int visiteurs, unsigned long dureeMs) {
  if (dureeMs < 1000) return 0.0;    // trop tôt pour calculer (évite une division folle)
  return visiteurs * 60000.0 / dureeMs;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

float mesurerDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);       // impulsion de 10 microsecondes = "top départ"
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long dureeUs = pulseIn(PIN_ECHO, HIGH, DELAI_MAX_ECHO_US);
  return dureeVersDistanceCm(dureeUs);
}

// Efface une ligne de l'écran (16 espaces) puis replace le curseur au début.
void effacerLigne(int ligne) {
  ecran.setCursor(0, ligne);
  ecran.print("                ");
  ecran.setCursor(0, ligne);
}

// Affiche l'écran SEULEMENT si le contenu a changé : cela évite le clignotement.
void afficherEcran(unsigned long maintenantMs) {
  if (!calibrationFinie) {
    if (messageCalibrationAffiche) return;           // déjà affiché
    effacerLigne(0);
    ecran.print("Calibration...");
    effacerLigne(1);
    ecran.print("Ne bougez pas");
    messageCalibrationAffiche = true;
    return;
  }

  float moyenne = moyenneParMinute(nbVisiteurs, maintenantMs - debutProgrammeMs);
  int moyenneDixiemes = (int)(moyenne * 10);         // 12,3 /min -> 123 (pour comparer sans virgule)
  if (nbVisiteurs == dernierNbAffiche && moyenneDixiemes == derniereMoyenneAffichee) return;

  effacerLigne(0);
  ecran.print("Visiteurs: ");
  ecran.print(nbVisiteurs);
  effacerLigne(1);
  ecran.print("Moy: ");
  ecran.print(moyenne, 1);
  ecran.print("/min");
  dernierNbAffiche = nbVisiteurs;
  derniereMoyenneAffichee = moyenneDixiemes;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BOUTON_RAZ, INPUT);

  ecran.init();                        // démarre l'écran
  ecran.backlight();                   // allume le rétroéclairage
  debutProgrammeMs = millis();
  afficherEcran(debutProgrammeMs);
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton de remise à zéro : on réagit au MOMENT où il passe de LOW à HIGH.
  int boutonRaz = digitalRead(PIN_BOUTON_RAZ);
  if (boutonRaz == HIGH && boutonRazPrecedent == LOW) {
    nbVisiteurs = 0;
    debutProgrammeMs = maintenantMs;   // la moyenne repart de zéro aussi
  }
  boutonRazPrecedent = boutonRaz;

  // 1. ATTENTE puis 2. ACTION : une mesure toutes les 50 ms.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    float distanceCm = mesurerDistanceCm();
    derniereDistanceCm = distanceCm;

    if (!calibrationFinie) {
      // Phase de calibration : le couloir doit être VIDE.
      // On fait la moyenne des mesures valables pour connaître la distance du mur.
      if (distanceCm >= DISTANCE_MIN_CM) {
        sommeCalibration = sommeCalibration + distanceCm;
        nbMesuresCalibration = nbMesuresCalibration + 1;
      }
      if (maintenantMs - debutProgrammeMs >= CALIBRATION_MS && nbMesuresCalibration > 0) {
        distanceReferenceCm = sommeCalibration / nbMesuresCalibration;
        calibrationFinie = true;
        Serial.print("Distance de reference : ");
        Serial.print(distanceReferenceCm, 1);
        Serial.println(" cm");
      }
    } else {
      // 3. TRAITEMENT : quelqu'un est-il devant le capteur ?
      bool present = quelquUnEstLa(distanceCm, distanceReferenceCm);

      // On compte UN visiteur quand la personne ARRIVE (passage de "absent" à "présent"),
      // et on ignore les doublons pendant 0,5 s.
      if (present && !personnePresente &&
          maintenantMs - dernierPassageMs >= DELAI_ANTI_DOUBLON_MS) {
        nbVisiteurs = nbVisiteurs + 1;
        dernierPassageMs = maintenantMs;
        Serial.print("Visiteur numero ");
        Serial.println(nbVisiteurs);
      }
      personnePresente = present;
    }
  }

  // 4. RÉSULTAT : on rafraîchit l'écran 4 fois par seconde (pas plus : ça clignoterait).
  if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    afficherEcran(maintenantMs);
  }
}
