// ============================================================
//  TP 29 - L'Anémomètre à Coupelles
//  Carte : Arduino Uno
//  Matériel : 3 coupelles (gobelets) sur une croix, 1 aimant, 1 capteur à effet Hall
//             (A3144), 1 bouton, écran LCD I2C
//
//  Principe : le vent fait tourner les coupelles. À chaque tour, l'aimant passe
//  devant le capteur de Hall : un petit "clic" électrique. On compte les tours en
//  3 secondes, on en déduit la vitesse de rotation, puis la vitesse du vent,
//  et son niveau sur l'ÉCHELLE DE BEAUFORT (de 0 à 12).
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_HALL = 2;            // capteur à effet Hall A3144 : INPUT_PULLUP, LOW quand l'aimant passe devant
const int PIN_BOUTON_RAZ = 3;      // remet la vitesse maximale à zéro

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages (À MESURER sur TON anémomètre !) ----------
const float RAYON_COUPELLES_M = 0.07;       // distance entre l'axe et le CENTRE d'une coupelle (en mètres)
// Les coupelles tournent plus LENTEMENT que le vent (elles le freinent). Pour une croix à 3 coupelles,
// le vent est environ 2,5 fois plus rapide que le centre des coupelles. (À étalonner avec un vrai anémomètre !)
const float FACTEUR_COUPELLES = 2.5;
const unsigned long FENETRE_MESURE_MS = 3000;       // on compte les tours pendant 3 secondes
const unsigned long PAUSE_ENTRE_IMPULSIONS_MS = 5;  // anti-rebond : 2 tours ne peuvent pas être à moins de 5 ms
const unsigned long ANTI_REBOND_BOUTON_MS = 300;

// ---------- 3. Variables ----------
unsigned long debutFenetreMs = 0;
int impulsionsFenetre = 0;
int hallPrecedent = HIGH;
unsigned long derniereImpulsionMs = 0;
float ventKmh = 0.0;
float ventMaxKmh = 0.0;
int niveauBeaufort = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
long toursTotal = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Tours par seconde = nombre de tours / durée de la fenêtre (en secondes). C'est une FRÉQUENCE (en hertz).
float toursParSeconde(int nbTours, unsigned long fenetreMs) {
  if (fenetreMs == 0) return 0.0;
  return nbTours / (fenetreMs / 1000.0);
}

// Vitesse du centre des coupelles = distance parcourue en 1 tour / durée d'un tour.
// Une coupelle décrit un cercle de périmètre 2 x PI x rayon, et fait "f" tours par seconde :
//        v = 2 x PI x rayon x f      (en mètres par seconde)
float vitesseCoupellesMs(float frequenceToursParSeconde, float rayonM) {
  return 2.0 * PI * rayonM * frequenceToursParSeconde;
}

// Vitesse du vent en km/h : on corrige avec le facteur, puis 1 m/s = 3,6 km/h.
float ventKmhDepuisTours(int nbTours, unsigned long fenetreMs) {
  float v = vitesseCoupellesMs(toursParSeconde(nbTours, fenetreMs), RAYON_COUPELLES_M);
  return v * FACTEUR_COUPELLES * 3.6;
}

// ÉCHELLE DE BEAUFORT : on classe le vent de 0 (calme) à 12 (ouragan) d'après sa vitesse en km/h.
int echelleBeaufort(float kmh) {
  if (kmh < 1.0) return 0;
  if (kmh < 6.0) return 1;
  if (kmh < 12.0) return 2;
  if (kmh < 20.0) return 3;
  if (kmh < 29.0) return 4;
  if (kmh < 39.0) return 5;
  if (kmh < 50.0) return 6;
  if (kmh < 62.0) return 7;
  if (kmh < 75.0) return 8;
  if (kmh < 89.0) return 9;
  if (kmh < 103.0) return 10;
  if (kmh < 118.0) return 11;
  return 12;
}

// Nom du niveau (12 caractères maximum pour tenir sur l'écran avec le "B4 " devant).
const char* nomBeaufort(int niveau) {
  const char* noms[13] = {"Calme", "Quasi calme", "Legere brise", "Petite brise", "Jolie brise", "Bonne brise",
                          "Vent frais", "Grand frais", "Coup de vent", "Fort coup", "Tempete", "Violente tmp", "Ouragan"};
  if (niveau < 0) niveau = 0;
  if (niveau > 12) niveau = 12;
  return noms[niveau];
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
  snprintf(texte, sizeof(texte), "%dkm/h max %d", (int)(ventKmh + 0.5), (int)(ventMaxKmh + 0.5));
  ecrireLigne(0, texte);
  snprintf(texte, sizeof(texte), "B%d %s", niveauBeaufort, nomBeaufort(niveauBeaufort));
  ecrireLigne(1, texte);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_HALL, INPUT_PULLUP);
  pinMode(PIN_BOUTON_RAZ, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  debutFenetreMs = millis();
  afficherEcran();
  Serial.println("Anemometre pret. Souffle sur les coupelles !");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : le capteur passe à LOW quand l'aimant est devant (un tour de plus !).
  int hall = digitalRead(PIN_HALL);
  if (hall == LOW && hallPrecedent == HIGH && maintenantMs - derniereImpulsionMs >= PAUSE_ENTRE_IMPULSIONS_MS) {
    derniereImpulsionMs = maintenantMs;
    impulsionsFenetre = impulsionsFenetre + 1;
    toursTotal = toursTotal + 1;
  }
  hallPrecedent = hall;

  // Bouton : remet la vitesse maximale à zéro.
  int bouton = digitalRead(PIN_BOUTON_RAZ);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_BOUTON_MS) {
    dernierAppuiMs = maintenantMs;
    ventMaxKmh = 0.0;
    afficherEcran();
  }
  boutonPrecedent = bouton;

  // 3. TRAITEMENT : toutes les 3 secondes, on calcule la vitesse du vent.
  if (maintenantMs - debutFenetreMs >= FENETRE_MESURE_MS) {
    ventKmh = ventKmhDepuisTours(impulsionsFenetre, maintenantMs - debutFenetreMs);
    if (ventKmh > ventMaxKmh) ventMaxKmh = ventKmh;
    niveauBeaufort = echelleBeaufort(ventKmh);

    // 4. RÉSULTAT
    afficherEcran();
    Serial.print("Tours : ");
    Serial.print(impulsionsFenetre);
    Serial.print(" en 3 s | vent : ");
    Serial.print(ventKmh, 1);
    Serial.print(" km/h | Beaufort ");
    Serial.print(niveauBeaufort);
    Serial.print(" (");
    Serial.print(nomBeaufort(niveauBeaufort));
    Serial.println(")");

    impulsionsFenetre = 0;
    debutFenetreMs = maintenantMs;
  }
}
