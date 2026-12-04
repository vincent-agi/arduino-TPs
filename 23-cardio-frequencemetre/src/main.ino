// ============================================================
//  TP 23 - Le Cardio-Fréquencemètre
//  Carte : Arduino Uno (ou MKR WiFi 1010)
//  Matériel : Pulse Sensor (capteur de pouls optique), 1 LED rouge
//             + 1 résistance de 220 ohms, 1 bouton, écran LCD 16x2 I2C
//
//  Principe : à chaque battement, le cœur envoie une vague de sang dans
//  le bout du doigt. Le capteur éclaire la peau avec une LED verte et mesure
//  la lumière réfléchie : plus il y a de sang, plus il absorbe de lumière.
//  Le signal monte et descend au rythme du cœur. L'Arduino repère chaque
//  pic, mesure le temps entre deux pics (IBI) et calcule les BPM
//  (battements par minute) :   BPM = 60 000 / IBI (en ms)
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
//  (aucune bibliothèque pour le capteur : la détection est écrite ici !)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_PULSE = A0;          // sortie signal du Pulse Sensor
const int PIN_LED = 5;             // clignote à chaque battement
const int PIN_BOUTON_MODE = 2;     // INPUT_PULLUP : bascule Repos / Effort

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const int AGE_ANS = 13;                           // ton âge : sert à calculer ta fréquence cardiaque maximale
const unsigned long PERIODE_ECHANTILLON_MS = 2;   // on lit le signal toutes les 2 ms (500 fois par seconde)
const unsigned long DUREE_LED_MS = 80;
const unsigned long ANTI_REBOND_MS = 300;
const unsigned long DELAI_SANS_SIGNAL_MS = 2500;  // sans battement pendant 2,5 s : doigt retiré
const unsigned long PAUSE_MINIMALE_MS = 250;      // 2 battements ne peuvent pas être plus proches (max 240 BPM)
const int NB_IBI_MOYENNE = 5;                     // moyenne des 5 derniers intervalles
const int BPM_MIN = 35;
const int BPM_MAX = 230;
const int MARGE_BRUIT = 8;                        // le signal doit dépasser le seuil de 8 pour compter (évite les faux battements dus au bruit)

// ---------- 3. Variables ----------
// Détection de pic (algorithme du Pulse Sensor)
int signalBrut = 512;
int pic = 512;                      // plus haute valeur de la vague en cours
int creux = 512;                    // plus basse valeur
int seuil = 512;                    // au-dessus du seuil : on est dans un battement
bool impulsion = false;             // true pendant un battement
unsigned long dernierBattementMs = 0;
unsigned long ibiMs = 600;          // intervalle entre 2 battements (inter-beat interval)
int tableauIbi[NB_IBI_MOYENNE];
int nbIbi = 0;                      // combien d'intervalles on a déjà
int indexIbi = 0;
bool premierBattement = true;       // le tout premier battement ne donne pas d'intervalle

int bpm = 0;                        // 0 = pas de mesure
unsigned long derniereEchantillonMs = 0;
unsigned long debutLedMs = 0;
bool ledAllumee = false;

// Repos / Effort
const int MODE_REPOS = 0;
const int MODE_EFFORT = 1;
int modeActuel = MODE_REPOS;
long sommeBpm[2] = {0, 0};          // pour calculer la moyenne de chaque mode
long nbMesuresBpm[2] = {0, 0};
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
unsigned long dernierAffichageMs = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// BPM = battements par minute. Si un battement dure 800 ms, il y en a 60 000 / 800 = 75 en une minute.
int bpmDepuisIbi(unsigned long ibi) {
  if (ibi == 0) return 0;
  return (int)(60000UL / ibi);
}

// Moyenne des derniers intervalles (la moyenne lisse les petites irrégularités).
unsigned long moyenneIbi(const int valeurs[], int nombre) {
  if (nombre <= 0) return 0;
  long somme = 0;
  for (int i = 0; i < nombre; i++) somme = somme + valeurs[i];
  return somme / nombre;
}

// Un BPM est plausible entre 35 et 230.
bool bpmPlausible(int valeur) {
  return valeur >= BPM_MIN && valeur <= BPM_MAX;
}

// Fréquence cardiaque maximale théorique : 220 - âge. (Formule simple, c'est une estimation !)
int frequenceCardiaqueMax(int age) {
  return 220 - age;
}

// Pourcentage de ta fréquence maximale : bpm / FCmax x 100.
int pourcentageFcMax(int valeurBpm, int age) {
  int fcMax = frequenceCardiaqueMax(age);
  if (fcMax <= 0) return 0;
  return (int)((long)valeurBpm * 100 / fcMax);
}

// Zone d'effort selon le pourcentage de FCmax.
const char* zoneEffort(int pourcentage) {
  if (pourcentage < 50) return "Repos";
  if (pourcentage < 70) return "Moderee";
  if (pourcentage < 85) return "Intense";
  return "Maximale";
}

// Moyenne des BPM mesurés dans un mode.
int moyenneBpmDuMode(int mode) {
  if (nbMesuresBpm[mode] == 0) return 0;
  return (int)(sommeBpm[mode] / nbMesuresBpm[mode]);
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
  const char* nomMode = (modeActuel == MODE_REPOS) ? "Repos" : "Effort";
  if (bpm == 0) {
    snprintf(texte, sizeof(texte), "BPM: --  %s", nomMode);
    ecrireLigne(0, texte);
    ecrireLigne(1, "Pose le doigt");
  } else {
    snprintf(texte, sizeof(texte), "BPM:%3d  %s", bpm, nomMode);
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "%d%% %s", pourcentageFcMax(bpm, AGE_ANS), zoneEffort(pourcentageFcMax(bpm, AGE_ANS)));   // % de ta FCmax
    ecrireLigne(1, texte);
  }
}

void remettreAZeroDetection() {
  pic = 512; creux = 512; seuil = 512;
  impulsion = false;
  premierBattement = true;
  nbIbi = 0; indexIbi = 0;
  bpm = 0;
}

// Appelé à chaque nouveau battement détecté.
void nouveauBattement(unsigned long maintenantMs) {
  unsigned long nouvelIbi = maintenantMs - dernierBattementMs;
  dernierBattementMs = maintenantMs;

  // La LED s'allume : un "tic" pour chaque battement.
  digitalWrite(PIN_LED, HIGH);
  ledAllumee = true;
  debutLedMs = maintenantMs;

  if (premierBattement) {          // le 1er battement sert seulement de repère de départ
    premierBattement = false;
    return;
  }
  if (!bpmPlausible(bpmDepuisIbi(nouvelIbi))) return;   // intervalle absurde (parasite) : on l'ignore

  ibiMs = nouvelIbi;
  tableauIbi[indexIbi] = (int)nouvelIbi;
  indexIbi = (indexIbi + 1) % NB_IBI_MOYENNE;
  if (nbIbi < NB_IBI_MOYENNE) nbIbi = nbIbi + 1;

  if (nbIbi >= 3) {                // il faut au moins 3 intervalles pour une moyenne fiable
    bpm = bpmDepuisIbi(moyenneIbi(tableauIbi, nbIbi));
    sommeBpm[modeActuel] = sommeBpm[modeActuel] + bpm;
    nbMesuresBpm[modeActuel] = nbMesuresBpm[modeActuel] + 1;
  }
}

// DÉTECTION DE PIC : on suit en permanence le pic (P) et le creux (T) du signal ;
// le seuil est au milieu. Un battement commence quand le signal MONTE au-dessus du seuil
// (et au moins 250 ms après le précédent), et se termine quand il redescend en dessous.
// MARGE_BRUIT : le signal doit dépasser le seuil de quelques unités, sinon un petit "bruit"
// électrique pourrait déclencher un faux battement (comme une porte qui claque dans le vent).
void traiterEchantillon(int valeur, unsigned long maintenantMs) {
  unsigned long ecoule = maintenantMs - dernierBattementMs;

  if (valeur < seuil && ecoule > (ibiMs / 5) * 3) {
    if (valeur < creux) creux = valeur;                    // on cherche le creux
  }
  if (valeur > seuil && valeur > pic) {
    pic = valeur;                                          // on cherche le pic
  }

  if (ecoule > PAUSE_MINIMALE_MS) {
    if (valeur > seuil + MARGE_BRUIT && !impulsion && ecoule > (ibiMs / 5) * 3) {
      impulsion = true;
      nouveauBattement(maintenantMs);
    }
  }

  if (valeur < seuil - MARGE_BRUIT && impulsion) {
    // Fin du battement : on recalcule le seuil au milieu entre le pic et le creux.
    impulsion = false;
    int amplitude = pic - creux;
    seuil = amplitude / 2 + creux;
    pic = seuil;
    creux = seuil;
  }

  if (ecoule > DELAI_SANS_SIGNAL_MS) {
    // Plus de battement depuis longtemps : on repart de zéro.
    remettreAZeroDetection();
    dernierBattementMs = maintenantMs;
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BOUTON_MODE, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  dernierBattementMs = millis();
  afficherEcran();
  Serial.println("Cardio-frequencemetre : pose le doigt sur le capteur.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton : bascule Repos <-> Effort (appuyé = LOW).
  int bouton = digitalRead(PIN_BOUTON_MODE);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    Serial.print("Mode ");
    Serial.print(modeActuel == MODE_REPOS ? "Repos" : "Effort");
    Serial.print(" : moyenne ");
    Serial.print(moyenneBpmDuMode(modeActuel));
    Serial.println(" BPM");
    modeActuel = (modeActuel == MODE_REPOS) ? MODE_EFFORT : MODE_REPOS;
    if (moyenneBpmDuMode(MODE_REPOS) > 0 && moyenneBpmDuMode(MODE_EFFORT) > 0) {
      Serial.print("Difference effort - repos : ");
      Serial.print(moyenneBpmDuMode(MODE_EFFORT) - moyenneBpmDuMode(MODE_REPOS));
      Serial.println(" BPM");
    }
    afficherEcran();
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE puis 2. ACTION : un échantillon toutes les 2 ms.
  if (maintenantMs - derniereEchantillonMs >= PERIODE_ECHANTILLON_MS) {
    derniereEchantillonMs = maintenantMs;
    signalBrut = analogRead(PIN_PULSE);
    // 3. TRAITEMENT : détection des battements.
    traiterEchantillon(signalBrut, maintenantMs);
  }

  // 4. RÉSULTAT : LED d'un battement, écran 2 fois par seconde.
  if (ledAllumee && maintenantMs - debutLedMs >= DUREE_LED_MS) {
    digitalWrite(PIN_LED, LOW);
    ledAllumee = false;
  }
  if (maintenantMs - dernierAffichageMs >= 500) {
    dernierAffichageMs = maintenantMs;
    afficherEcran();
  }
}
