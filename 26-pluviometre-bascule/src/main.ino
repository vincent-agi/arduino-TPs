// ============================================================
//  TP 26 - Le Pluviomètre à Bascule
//  Carte : Arduino Uno
//  Matériel : 1 entonnoir + 1 godet basculeur (auget) avec 1 aimant,
//             1 capteur reed (interrupteur magnétique), 1 bouton, écran LCD I2C
//
//  Principe : la pluie tombe dans l'entonnoir et remplit un petit godet à
//  bascule. Quand il contient 2 mL, il PENCHE, se vide, et l'aimant passe
//  devant le capteur reed qui se ferme : l'Arduino compte une "bascule".
//  Chaque bascule = un petit volume d'eau tombé sur la surface de l'entonnoir :
//        hauteur de pluie (mm) = volume (cm3) / surface (cm2) x 10
//  1 mm de pluie = 1 litre d'eau par mètre carré !
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_REED = 2;            // capteur reed : INPUT_PULLUP, LOW quand l'aimant est devant
const int PIN_BOUTON_RAZ = 3;      // remet les compteurs à zéro (INPUT_PULLUP, l'autre patte au GND)

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages (À MESURER sur TON pluviomètre !) ----------
const float DIAMETRE_ENTONNOIR_CM = 10.0;     // diamètre de l'ouverture de l'entonnoir
const float VOLUME_BASCULE_ML = 2.0;          // volume d'eau qui fait basculer le godet (1 mL = 1 cm3)
const unsigned long PAUSE_ENTRE_BASCULES_MS = 150;   // un godet ne peut pas basculer 2 fois en 150 ms (anti-rebond du reed)
const unsigned long ANTI_REBOND_BOUTON_MS = 300;
const int NB_MINUTES_HISTORIQUE = 60;         // on garde la pluie des 60 dernières minutes
const int NB_MINUTES_INTENSITE = 10;          // l'intensité se calcule sur les 10 dernières minutes
const unsigned long PERIODE_AFFICHAGE_MS = 500;

// Les 5 niveaux d'intensité (en mm par heure)
const int PLUIE_AUCUNE = 0;
const int PLUIE_FAIBLE = 1;
const int PLUIE_MODEREE = 2;
const int PLUIE_FORTE = 3;
const int PLUIE_VIOLENTE = 4;

// ---------- 3. Variables ----------
long nbBasculesTotal = 0;                     // nombre de bascules depuis le démarrage
int basculesParMinute[NB_MINUTES_HISTORIQUE]; // combien de bascules pendant chacune des 60 dernières minutes
int indexMinute = 0;                          // case de la minute en cours
unsigned long debutMinuteMs = 0;
int reedPrecedent = HIGH;
unsigned long derniereBasculeMs = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
unsigned long dernierAffichageMs = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Surface de l'ouverture : c'est un DISQUE.  S = PI x rayon²   (en cm²)
float surfaceEntonnoirCm2(float diametreCm) {
  float rayon = diametreCm / 2.0;
  return PI * rayon * rayon;
}

// Hauteur de pluie correspondant à UNE bascule (en mm).
//   volume (cm3) / surface (cm2) = hauteur en cm   ->  x 10 pour avoir des mm
float mmParBascule(float volumeMl, float diametreCm) {
  return volumeMl / surfaceEntonnoirCm2(diametreCm) * 10.0;
}

// Pluie totale en mm pour un nombre de bascules.
float pluieEnMm(long nbBascules) {
  return nbBascules * mmParBascule(VOLUME_BASCULE_ML, DIAMETRE_ENTONNOIR_CM);
}

// Intensité en mm par HEURE, calculée sur les 10 dernières minutes :
// si on a recueilli X mm en 10 min, en 60 min on en recueillerait 6 fois plus (proportionnalité).
float intensiteMmParHeure(int basculesSur10Minutes) {
  float mmSur10Min = pluieEnMm(basculesSur10Minutes);
  return mmSur10Min * (60.0 / NB_MINUTES_INTENSITE);
}

// Classement de la pluie (seuils usuels, en mm/h).
int niveauPluie(float mmParHeure) {
  if (mmParHeure <= 0.0) return PLUIE_AUCUNE;
  if (mmParHeure < 2.5) return PLUIE_FAIBLE;
  if (mmParHeure < 7.6) return PLUIE_MODEREE;
  if (mmParHeure < 50.0) return PLUIE_FORTE;
  return PLUIE_VIOLENTE;
}

const char* nomNiveauPluie(int niveau) {
  if (niveau == PLUIE_AUCUNE) return "Sec";
  if (niveau == PLUIE_FAIBLE) return "Faible";
  if (niveau == PLUIE_MODEREE) return "Moderee";
  if (niveau == PLUIE_FORTE) return "Forte";
  return "Violente";
}

// Somme des bascules des "n" dernières minutes (en remontant depuis la minute en cours).
int basculesSurLesDernieresMinutes(int n) {
  int somme = 0;
  for (int i = 0; i < n; i++) {
    int index = (indexMinute - i + NB_MINUTES_HISTORIQUE) % NB_MINUTES_HISTORIQUE;
    somme = somme + basculesParMinute[index];
  }
  return somme;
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
  int totalDixiemes = (int)(pluieEnMm(nbBasculesTotal) * 10 + 0.5);          // 12,7 mm -> 127
  snprintf(texte, sizeof(texte), "Total: %d.%d mm", totalDixiemes / 10, totalDixiemes % 10);
  ecrireLigne(0, texte);
  float intensite = intensiteMmParHeure(basculesSurLesDernieresMinutes(NB_MINUTES_INTENSITE));
  int intDixiemes = (int)(intensite * 10 + 0.5);
  if (intensite < 10.0) {
    snprintf(texte, sizeof(texte), "%d.%dmm/h %s", intDixiemes / 10, intDixiemes % 10, nomNiveauPluie(niveauPluie(intensite)));
  } else {
    // Au-delà de 10 mm/h on enlève la décimale pour que tout tienne sur les 16 colonnes.
    snprintf(texte, sizeof(texte), "%dmm/h %s", (int)(intensite + 0.5), nomNiveauPluie(niveauPluie(intensite)));
  }
  ecrireLigne(1, texte);
}

void remettreAZero() {
  nbBasculesTotal = 0;
  for (int i = 0; i < NB_MINUTES_HISTORIQUE; i++) basculesParMinute[i] = 0;
  indexMinute = 0;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_REED, INPUT_PULLUP);
  pinMode(PIN_BOUTON_RAZ, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  remettreAZero();
  debutMinuteMs = millis();
  afficherEcran();
  Serial.print("Pluviometre pret. 1 bascule = ");
  Serial.print(mmParBascule(VOLUME_BASCULE_ML, DIAMETRE_ENTONNOIR_CM), 3);
  Serial.println(" mm");
}

void loop() {
  unsigned long maintenantMs = millis();

  // Une nouvelle minute commence : on passe à la case suivante de l'historique (qu'on remet à zéro).
  while (maintenantMs - debutMinuteMs >= 60000UL) {
    debutMinuteMs = debutMinuteMs + 60000UL;
    indexMinute = (indexMinute + 1) % NB_MINUTES_HISTORIQUE;
    basculesParMinute[indexMinute] = 0;
  }

  // 1. ATTENTE puis 2. ACTION : le reed se ferme (LOW) quand l'aimant du godet passe devant.
  int reed = digitalRead(PIN_REED);
  if (reed == LOW && reedPrecedent == HIGH && maintenantMs - derniereBasculeMs >= PAUSE_ENTRE_BASCULES_MS) {
    derniereBasculeMs = maintenantMs;
    // 3. TRAITEMENT : une bascule de plus !
    nbBasculesTotal = nbBasculesTotal + 1;
    basculesParMinute[indexMinute] = basculesParMinute[indexMinute] + 1;
    Serial.print("Bascule ! Total : ");
    Serial.print(pluieEnMm(nbBasculesTotal), 2);
    Serial.println(" mm");
    dernierAffichageMs = 0;               // on rafraîchit l'écran tout de suite
  }
  reedPrecedent = reed;

  // Bouton de remise à zéro.
  int bouton = digitalRead(PIN_BOUTON_RAZ);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_BOUTON_MS) {
    dernierAppuiMs = maintenantMs;
    remettreAZero();
    debutMinuteMs = maintenantMs;
    Serial.println("Compteurs remis a zero.");
    dernierAffichageMs = 0;
  }
  boutonPrecedent = bouton;

  // 4. RÉSULTAT : écran rafraîchi 2 fois par seconde.
  if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    afficherEcran();
  }
}
