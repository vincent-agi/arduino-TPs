// ============================================================
//  TP 19 - Le Tournesol Robotique (phototropisme)
//  Carte : Arduino Uno
//  Matériel : 2 photorésistances (LDR) + 2 résistances de 10 kohms,
//             1 micro-servomoteur SG90, 1 séparateur en carton
//
//  Principe : un tournesol TOURNE sa fleur vers la lumière : c'est le
//  PHOTOTROPISME. Notre robot fait pareil : deux photorésistances,
//  séparées par un carton, comparent la lumière à GAUCHE et à DROITE.
//  Si un côté reçoit plus de lumière, le servomoteur tourne la fleur
//  de ce côté, jusqu'à ce que les deux côtés soient égaux.
//
//  Bibliothèque : "Servo" (fournie avec l'IDE Arduino)
// ============================================================

#include <Servo.h>

// ---------- 1. Les broches ----------
const int PIN_LDR_GAUCHE = A0;
const int PIN_LDR_DROITE = A1;
const int PIN_SERVO = 9;                  // broche PWM (repérée par ~)
Servo servoFleur;                         // l'objet qui pilote le servomoteur

// ---------- 2. Les réglages ----------
const int ANGLE_MIN = 10;                 // on évite les butées (0 et 180) qui forcent le moteur
const int ANGLE_MAX = 170;
const int ANGLE_EST = 10;                 // l'est (le matin) : le tournesol se retourne là pendant la nuit
const int ANGLE_CENTRE = 90;

const int ZONE_MORTE = 30;                // sous cet écart, la lumière est "égale" : on ne bouge pas
const int DIVISEUR_VITESSE = 25;          // plus l'écart est grand, plus le servo tourne vite
const int PAS_MAX_DEGRES = 3;             // jamais plus de 3° à la fois : un mouvement doux
const int NIVEAU_NUIT = 120;              // si les 2 capteurs lisent moins que ça : c'est la nuit
const unsigned long PERIODE_MOUVEMENT_MS = 40;
const unsigned long DELAI_RETOUR_EST_MS = 8000;   // 8 s de nuit avant le retour vers l'est (accéléré pour la démo)
const int NB_LECTURES = 8;

// ---------- 3. Variables ----------
int angleActuel = ANGLE_CENTRE;           // position du servomoteur en degrés
unsigned long dernierMouvementMs = 0;
unsigned long debutNuitMs = 0;
bool nuit = false;
int valeurGauche = 0;
int valeurDroite = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// L'écart de lumière : positif si la DROITE est plus lumineuse que la GAUCHE.
// (Avec le montage décrit dans le README : plus il y a de lumière, plus la valeur lue est HAUTE.)
int ecartLumiere(int gauche, int droite) {
  return droite - gauche;
}

// De combien de degrés faut-il tourner ? (le "pas")
//  - écart dans la zone morte : 0 (on reste immobile)
//  - sinon : proportionnel à l'écart, mais limité à 3° maximum.
// C'est un PETIT ASSERVISSEMENT PROPORTIONNEL : plus on est loin de l'objectif, plus on bouge vite.
int calculerPas(int ecart) {
  if (ecart > -ZONE_MORTE && ecart < ZONE_MORTE) return 0;
  int pas = ecart / DIVISEUR_VITESSE;
  if (pas == 0) pas = (ecart > 0) ? 1 : -1;            // au moins 1° quand on bouge
  if (pas > PAS_MAX_DEGRES) pas = PAS_MAX_DEGRES;
  if (pas < -PAS_MAX_DEGRES) pas = -PAS_MAX_DEGRES;
  return pas;
}

// Applique le pas à l'angle, en restant entre les deux butées.
int nouvelAngle(int angle, int pas) {
  int resultat = angle + pas;
  if (resultat < ANGLE_MIN) resultat = ANGLE_MIN;
  if (resultat > ANGLE_MAX) resultat = ANGLE_MAX;
  return resultat;
}

// Fait-il nuit ? (les deux capteurs reçoivent très peu de lumière)
bool faitNuit(int gauche, int droite) {
  return gauche < NIVEAU_NUIT && droite < NIVEAU_NUIT;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

// Lecture moyennée de 8 mesures pour lisser le bruit.
int lireLdr(int broche) {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(broche);
  return somme / NB_LECTURES;
}

void deplacerServo(int angle) {
  angleActuel = angle;
  servoFleur.write(angleActuel);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  servoFleur.attach(PIN_SERVO);
  deplacerServo(ANGLE_CENTRE);
  Serial.println("Tournesol robotique pret. Eclaire-le avec une lampe !");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE : un petit mouvement toutes les 40 ms (sans delay()).
  if (maintenantMs - dernierMouvementMs < PERIODE_MOUVEMENT_MS) return;
  dernierMouvementMs = maintenantMs;

  // 2. ACTION : on lit la lumière à gauche et à droite.
  valeurGauche = lireLdr(PIN_LDR_GAUCHE);
  valeurDroite = lireLdr(PIN_LDR_DROITE);

  // 3. TRAITEMENT
  if (faitNuit(valeurGauche, valeurDroite)) {
    // La nuit, le tournesol ne peut pas suivre le soleil : il se retourne vers l'EST
    // pour être prêt à accueillir le soleil levant. Il attend un peu avant de le faire.
    if (!nuit) {
      nuit = true;
      debutNuitMs = maintenantMs;
      Serial.println("Il fait nuit...");
    }
    if (maintenantMs - debutNuitMs >= DELAI_RETOUR_EST_MS && angleActuel != ANGLE_EST) {
      // L'est est la butée basse : on tourne doucement dans ce sens (3° à la fois).
      deplacerServo(nouvelAngle(angleActuel, -PAS_MAX_DEGRES));
    }
    return;
  }
  if (nuit) {
    nuit = false;
    Serial.println("Le jour se leve !");
  }

  int ecart = ecartLumiere(valeurGauche, valeurDroite);
  int pas = calculerPas(ecart);

  // 4. RÉSULTAT : le servo tourne la fleur vers la lumière.
  if (pas != 0) {
    deplacerServo(nouvelAngle(angleActuel, pas));
  }
}
