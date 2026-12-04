// ============================================================
//  TP 41 - Le Radar de Vitesse à 2 Barrières
//  Carte : Arduino Uno
//  Matériel : 2 capteurs infrarouges "barrière" (module d'obstacle IR à sortie numérique),
//             1 bouton, écran LCD I2C, un ruban pour marquer le sol
//
//  Principe : on place deux barrières infrarouges en travers d'un couloir, à 2 mètres l'une
//  de l'autre. Quand quelqu'un passe, il coupe la première barrière : le chronomètre démarre.
//  Il coupe la deuxième : le chronomètre s'arrête.        vitesse = distance / temps
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_BARRIERE_A = 2;      // sortie du capteur IR : LOW quand le faisceau est coupé
const int PIN_BARRIERE_B = 3;
const int PIN_BOUTON_RAZ = 4;      // remet les records à zéro (INPUT_PULLUP)

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float DISTANCE_BARRIERES_M = 2.00;          // distance entre les 2 barrières (À MESURER au mètre ruban !)
const unsigned long DELAI_MAX_US = 5000000UL;     // si la 2e barrière n'est pas coupée en 5 s : on abandonne
const unsigned long DELAI_MIN_US = 10000UL;       // moins de 10 ms entre les 2 barrières : impossible (c'est un parasite)
const float VITESSE_MAX_KMH = 150.0;              // au-dessus : mesure invalide
const unsigned long PAUSE_APRES_MESURE_MS = 800;  // on attend 0,8 s avant de pouvoir mesurer le suivant
const unsigned long ANTI_REBOND_US = 20000UL;     // un faisceau coupé pendant moins de 20 ms n'est pas compté
const unsigned long ANTI_REBOND_BOUTON_MS = 300;

// Les états du radar
const int ETAT_ATTENTE = 0;        // personne : on attend la 1re barrière
const int ETAT_MESURE = 1;         // la 1re barrière est coupée : le chrono tourne
const int ETAT_PAUSE = 2;          // juste après une mesure

// ---------- 3. Variables ----------
int etat = ETAT_ATTENTE;
int barrierePremiere = 0;          // 1 = A coupée en premier, 2 = B coupée en premier
unsigned long debutUs = 0;         // instant où la 1re barrière a été coupée
unsigned long finPauseMs = 0;
int precedentA = HIGH, precedentB = HIGH;
unsigned long dernierBordAUs = 0, dernierBordBUs = 0;
float derniereVitesseKmh = 0.0;
float vitesseMaxKmh = 0.0;
float sommeVitesses = 0.0;
int nbPassages = 0;
bool sensAller = true;
const char* messageErreur = "";
unsigned long debutMessageMs = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// VITESSE = DISTANCE / TEMPS.  Le chronomètre compte en microsecondes (1 s = 1 000 000 µs).
// Résultat en mètres par seconde (m/s).
float vitesseMetresParSeconde(float distanceM, unsigned long dureeUs) {
  if (dureeUs == 0) return 0.0;
  return distanceM / (dureeUs / 1000000.0);
}

// Pour convertir des m/s en km/h : 1 m/s = 3,6 km/h   (3600 s dans une heure, 1000 m dans un km).
float msVersKmh(float ms) {
  return ms * 3.6;
}

// Une mesure est plausible si le temps n'est ni trop court (parasite) ni trop long, et la vitesse raisonnable.
bool mesurePlausible(unsigned long dureeUs, float vitesseKmh) {
  return dureeUs >= DELAI_MIN_US && dureeUs <= DELAI_MAX_US && vitesseKmh <= VITESSE_MAX_KMH;
}

// Moyenne des vitesses déjà mesurées.
float vitesseMoyenne(float somme, int nombre) {
  if (nombre <= 0) return 0.0;
  return somme / nombre;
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

void afficherEcran(unsigned long maintenantMs) {
  char texte[24];
  if (messageErreur[0] != '\0' && maintenantMs - debutMessageMs < 2500) {
    ecrireLigne(0, messageErreur);
    ecrireLigne(1, "Recommence !");
    return;
  }
  messageErreur = "";
  if (nbPassages == 0) {
    ecrireLigne(0, "Radar pret");
    snprintf(texte, sizeof(texte), "Distance %d.%d m", (int)DISTANCE_BARRIERES_M, (int)(DISTANCE_BARRIERES_M * 10 + 0.5) % 10);
    ecrireLigne(1, texte);
    return;
  }
  int dixiemes = (int)(derniereVitesseKmh * 10 + 0.5);
  snprintf(texte, sizeof(texte), "%d.%d km/h %s", dixiemes / 10, dixiemes % 10, sensAller ? ">>" : "<<");
  ecrireLigne(0, texte);
  int maxDix = (int)(vitesseMaxKmh * 10 + 0.5);
  snprintf(texte, sizeof(texte), "Max %d.%d N=%d", maxDix / 10, maxDix % 10, nbPassages);
  ecrireLigne(1, texte);
}

void signaler(const char* texte, unsigned long maintenantMs) {
  messageErreur = texte;
  debutMessageMs = maintenantMs;
  redessiner = true;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BARRIERE_A, INPUT_PULLUP);
  pinMode(PIN_BARRIERE_B, INPUT_PULLUP);
  pinMode(PIN_BOUTON_RAZ, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  afficherEcran(millis());
  Serial.println("Radar de vitesse pret.");
}

void loop() {
  unsigned long maintenantMs = millis();
  unsigned long maintenantUs = micros();         // micros() : le temps en microsecondes depuis le démarrage

  // Bouton : remet les records à zéro.
  int bouton = digitalRead(PIN_BOUTON_RAZ);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_BOUTON_MS) {
    dernierAppuiMs = maintenantMs;
    nbPassages = 0; vitesseMaxKmh = 0; sommeVitesses = 0; derniereVitesseKmh = 0;
    redessiner = true;
    Serial.println("Records remis a zero.");
  }
  boutonPrecedent = bouton;

  // On cherche le MOMENT où un faisceau est coupé : passage de HIGH à LOW (front descendant).
  int a = digitalRead(PIN_BARRIERE_A);
  int b = digitalRead(PIN_BARRIERE_B);
  bool coupureA = (a == LOW && precedentA == HIGH && maintenantUs - dernierBordAUs >= ANTI_REBOND_US);
  bool coupureB = (b == LOW && precedentB == HIGH && maintenantUs - dernierBordBUs >= ANTI_REBOND_US);
  if (coupureA) dernierBordAUs = maintenantUs;
  if (coupureB) dernierBordBUs = maintenantUs;
  precedentA = a;
  precedentB = b;

  if (etat == ETAT_PAUSE && maintenantMs >= finPauseMs) etat = ETAT_ATTENTE;

  if (etat == ETAT_ATTENTE) {
    // 1. ATTENTE puis 2. ACTION : la 1re barrière est coupée : le chrono démarre !
    if (coupureA || coupureB) {
      barrierePremiere = coupureA ? 1 : 2;
      debutUs = maintenantUs;
      etat = ETAT_MESURE;
    }

  } else if (etat == ETAT_MESURE) {
    unsigned long dureeUs = maintenantUs - debutUs;
    bool secondeCoupee = (barrierePremiere == 1) ? coupureB : coupureA;
    if (secondeCoupee) {
      // 3. TRAITEMENT : vitesse = distance / temps.
      float vitesseKmh = msVersKmh(vitesseMetresParSeconde(DISTANCE_BARRIERES_M, dureeUs));
      if (!mesurePlausible(dureeUs, vitesseKmh)) {
        signaler(vitesseKmh > VITESSE_MAX_KMH ? "Mesure invalide" : "Parasite ?", maintenantMs);
        etat = ETAT_ATTENTE;
      } else {
        // 4. RÉSULTAT
        derniereVitesseKmh = vitesseKmh;
        sensAller = (barrierePremiere == 1);
        nbPassages = nbPassages + 1;
        sommeVitesses = sommeVitesses + vitesseKmh;
        if (vitesseKmh > vitesseMaxKmh) vitesseMaxKmh = vitesseKmh;
        Serial.print("Passage "); Serial.print(nbPassages); Serial.print(" : ");
        Serial.print(DISTANCE_BARRIERES_M, 2); Serial.print(" m en "); Serial.print(dureeUs / 1000.0, 1); Serial.print(" ms = ");
        Serial.print(vitesseMetresParSeconde(DISTANCE_BARRIERES_M, dureeUs), 2); Serial.print(" m/s = "); Serial.print(vitesseKmh, 1);
        Serial.print(" km/h ("); Serial.print(sensAller ? "A vers B" : "B vers A"); Serial.print(") | moyenne ");
        Serial.print(vitesseMoyenne(sommeVitesses, nbPassages), 1); Serial.println(" km/h");
        finPauseMs = maintenantMs + PAUSE_APRES_MESURE_MS;
        etat = ETAT_PAUSE;
        redessiner = true;
      }
    } else if (dureeUs > DELAI_MAX_US) {
      signaler("Pas de 2e barriere", maintenantMs);       // on a coupé la 1re mais jamais la 2e
      etat = ETAT_ATTENTE;
    }
  }

  if (redessiner) {
    redessiner = false;
    afficherEcran(maintenantMs);
  }
  if (messageErreur[0] != '\0' && maintenantMs - debutMessageMs >= 2500) {
    messageErreur = "";
    afficherEcran(maintenantMs);
  }
}
