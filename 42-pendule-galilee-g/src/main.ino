// ============================================================
//  TP 42 - Le Pendule de Galilée (mesurer g avec une balançoire)
//  Carte : Arduino Uno
//  Matériel : 1 barrière infrarouge (module d'obstacle IR, sortie numérique), 1 potentiomètre
//             10 kohms (longueur du fil), 1 bouton, écran LCD I2C,
//             un pendule : fil + boule lourde (écrou, bille de plomb)
//
//  Principe : un pendule qui oscille met toujours le même temps (la PÉRIODE T), quelle que
//  soit l'amplitude du balancement (pour de petits angles) : c'est ce qu'a découvert Galilée !
//  La période ne dépend que de la longueur L du fil et de la pesanteur g :
//        T = 2 x PI x racine( L / g )        donc        g = 4 x PI² x L / T²
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_BARRIERE = 2;           // LOW quand la boule coupe le faisceau (placée tout en bas de la trajectoire)
const int PIN_POTENTIOMETRE = A0;     // règle la longueur L du pendule
const int PIN_BOUTON_RAZ = 3;         // recommence les mesures (INPUT_PULLUP)

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float G_REFERENCE = 9.81;
const float LONGUEUR_MIN_M = 0.20;
const float LONGUEUR_MAX_M = 2.00;
const unsigned long PAUSE_ENTRE_PASSAGES_US = 100000UL;   // la boule ne repasse pas 2 fois en 0,1 s : anti-rebond
const unsigned long PERIODE_MIN_US = 300000UL;            // période plausible : de 0,3 s...
const unsigned long PERIODE_MAX_US = 6000000UL;           // ... à 6 s
const unsigned long ARRET_SANS_PASSAGE_MS = 8000;         // si la boule ne passe plus pendant 8 s : le pendule s'est arrêté
const int NB_PERIODES_MOYENNE = 5;                        // on fait la moyenne des 5 dernières périodes
const int ZONE_MORTE = 3;
const unsigned long ANTI_REBOND_BOUTON_MS = 300;

// ---------- 3. Variables ----------
int precedent = HIGH;
unsigned long passagesUs[3];                // les 3 derniers passages de la boule devant la barrière
int nbPassages = 0;                         // combien de passages enregistrés depuis le début
unsigned long dernierPassageUs = 0;
unsigned long dernierPassageMs = 0;
unsigned long periodesUs[NB_PERIODES_MOYENNE];
int nbPeriodes = 0;
int indexPeriode = 0;
float longueurM = 1.0;
int brutStable = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0, dernierAffichageMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Potentiomètre -> longueur du pendule : de 20 cm à 2 m, par pas de 1 cm.
float potentiometreVersLongueur(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  int centimetres = 20 + (int)((long)brut * 181 / 1024);      // 20 à 200
  return centimetres / 100.0;
}

// PÉRIODE THÉORIQUE d'un pendule simple :  T = 2 x PI x racine(L / g)
float periodeTheorique(float longueur, float g) {
  return 2.0 * PI * sqrt(longueur / g);
}

// On isole g dans la formule :  T² = 4 PI² L / g   donc   g = 4 x PI² x L / T²
float calculerG(float longueur, float periodeSecondes) {
  if (periodeSecondes <= 0.0) return 0.0;
  return 4.0 * PI * PI * longueur / (periodeSecondes * periodeSecondes);
}

// La boule passe DEUX fois devant la barrière par période (à l'aller, puis au retour) :
// la PÉRIODE est donc le temps entre un passage et celui d'il y a 2 passages.
unsigned long periodeEntrePassages(unsigned long passageActuelUs, unsigned long passageIlYaDeuxUs) {
  return passageActuelUs - passageIlYaDeuxUs;
}

bool periodePlausible(unsigned long periodeUs) {
  return periodeUs >= PERIODE_MIN_US && periodeUs <= PERIODE_MAX_US;
}

float moyennePeriodesSecondes(const unsigned long valeursUs[], int nombre) {
  if (nombre <= 0) return 0.0;
  double somme = 0.0;
  for (int i = 0; i < nombre; i++) somme = somme + valeursUs[i];
  return (float)(somme / nombre / 1000000.0);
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
  int cm = (int)(longueurM * 100 + 0.5);
  if (nbPeriodes == 0) {
    snprintf(texte, sizeof(texte), "L=%d.%02d m", cm / 100, cm % 100);
    ecrireLigne(0, texte);
    ecrireLigne(1, "Lache le pendule");
    return;
  }
  float T = moyennePeriodesSecondes(periodesUs, nbPeriodes);
  int milli = (int)(T * 1000 + 0.5);
  snprintf(texte, sizeof(texte), "L=%d.%02dm T=%d.%03ds", cm / 100, cm % 100, milli / 1000, milli % 1000);
  ecrireLigne(0, texte);
  int g100 = (int)(calculerG(longueurM, T) * 100 + 0.5);
  snprintf(texte, sizeof(texte), "g=%d.%02d m/s2 n=%d", g100 / 100, g100 % 100, nbPeriodes);
  ecrireLigne(1, texte);
}

void recommencer() {
  nbPassages = 0; nbPeriodes = 0; indexPeriode = 0;
  redessiner = true;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BARRIERE, INPUT_PULLUP);
  pinMode(PIN_BOUTON_RAZ, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  brutStable = analogRead(PIN_POTENTIOMETRE);
  longueurM = potentiometreVersLongueur(brutStable);
  afficherEcran();
  Serial.println("Pendule de Galilee : regle la longueur, lache le pendule (petit angle) et attends !");
}

void loop() {
  unsigned long maintenantMs = millis();
  unsigned long maintenantUs = micros();

  int bouton = digitalRead(PIN_BOUTON_RAZ);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_BOUTON_MS) {
    dernierAppuiMs = maintenantMs;
    recommencer();
  }
  boutonPrecedent = bouton;

  // La longueur suit le potentiomètre (avec une zone morte). Si elle change, les anciennes mesures ne valent plus rien.
  int brut = analogRead(PIN_POTENTIOMETRE);
  int ecart = brut - brutStable;
  if (ecart < 0) ecart = -ecart;
  if (ecart > ZONE_MORTE) {
    brutStable = brut;
    float nouvelle = potentiometreVersLongueur(brutStable);
    if (nouvelle != longueurM) { longueurM = nouvelle; recommencer(); }
  }

  // 1. ATTENTE puis 2. ACTION : la boule coupe le faisceau (front descendant HIGH -> LOW).
  int etat = digitalRead(PIN_BARRIERE);
  if (etat == LOW && precedent == HIGH && (nbPassages == 0 || maintenantUs - dernierPassageUs >= PAUSE_ENTRE_PASSAGES_US)) {
    dernierPassageUs = maintenantUs;
    dernierPassageMs = maintenantMs;
    // On garde les 3 derniers passages : [0] = le plus ancien, [2] = le plus récent.
    passagesUs[0] = passagesUs[1];
    passagesUs[1] = passagesUs[2];
    passagesUs[2] = maintenantUs;
    nbPassages = nbPassages + 1;

    // 3. TRAITEMENT : à partir du 3e passage, on a une période complète.
    if (nbPassages >= 3) {
      unsigned long periode = periodeEntrePassages(passagesUs[2], passagesUs[0]);
      if (periodePlausible(periode)) {
        periodesUs[indexPeriode] = periode;
        indexPeriode = (indexPeriode + 1) % NB_PERIODES_MOYENNE;
        if (nbPeriodes < NB_PERIODES_MOYENNE) nbPeriodes = nbPeriodes + 1;
        // 4. RÉSULTAT
        float T = moyennePeriodesSecondes(periodesUs, nbPeriodes);
        Serial.print("T = "); Serial.print(periode / 1000000.0, 3); Serial.print(" s (moyenne "); Serial.print(T, 3);
        Serial.print(" s) | L = "); Serial.print(longueurM, 2); Serial.print(" m | g = "); Serial.print(calculerG(longueurM, T), 2);
        Serial.print(" m/s2 (theorie : T = "); Serial.print(periodeTheorique(longueurM, G_REFERENCE), 3); Serial.println(" s)");
        redessiner = true;
      }
    }
  }
  precedent = etat;

  // Le pendule s'est arrêté ? On oublie les passages (mais on garde la dernière mesure affichée).
  if (nbPassages > 0 && maintenantMs - dernierPassageMs > ARRET_SANS_PASSAGE_MS) nbPassages = 0;

  if (redessiner && maintenantMs - dernierAffichageMs >= 100) {
    redessiner = false;
    dernierAffichageMs = maintenantMs;
    afficherEcran();
  }
}
