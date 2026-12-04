// ============================================================
//  TP 22 - Le Testeur d'Oreille Acoustique
//  Carte : Arduino Uno
//  Matériel : potentiomètre 10 kohms, buzzer PASSIF, 1 bouton,
//             écran LCD 16x2 I2C
//
//  Principe : tourne le potentiomètre pour faire varier la FRÉQUENCE
//  du son (en hertz). Monte jusqu'à ne plus rien entendre : tu as
//  trouvé la limite de ton oreille ! L'oreille humaine entend de
//  20 Hz à 20 000 Hz, mais cette limite baisse avec l'âge.
//  Le programme affiche aussi la PÉRIODE T = 1 / f.
//
//  ATTENTION : il faut un buzzer PASSIF (sans électronique interne).
//  Un buzzer ACTIF ne joue qu'une seule note, toujours la même !
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_POTENTIOMETRE = A0;
const int PIN_BUZZER = 8;
const int PIN_BOUTON = 2;            // INPUT_PULLUP : l'autre patte au GND

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
// La fonction tone() de l'Uno ne sait pas jouer en dessous de 31 Hz : c'est la limite du matériel.
// (Un buzzer piézo est de toute façon très faible sous 300 Hz.)
const int FREQUENCE_MIN_HZ = 31;
const int FREQUENCE_MAX_HZ = 20000;  // la limite haute de l'oreille d'un jeune

const int ZONE_MORTE = 3;                          // le potentiomètre doit bouger de plus de 3 pour changer la valeur
const unsigned long PERIODE_LECTURE_MS = 20;
const unsigned long ANTI_REBOND_MS = 300;
const unsigned long DUREE_MESSAGE_MS = 3500;
const unsigned long REPOS_OREILLES_MS = 10000;     // sans mouvement pendant 10 s : le son s'arrête (on ménage les oreilles)
const int NB_LECTURES = 8;

// ---------- 3. Variables ----------
int brutStable = 0;                  // valeur "acceptée" du potentiomètre
int frequenceHz = FREQUENCE_MIN_HZ;  // fréquence demandée
int frequenceJoueeHz = 0;            // fréquence actuellement jouée (0 = silence)
int limiteHauteHz = 0;               // dernière limite enregistrée par le bouton
unsigned long derniereLectureMs = 0;
unsigned long dernierMouvementMs = 0;
unsigned long debutMessageMs = 0;
bool messageLimite = false;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
bool enRepos = false;
bool redessiner = false;             // true : l'écran doit être réécrit au prochain tour

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// La perception du son est LOGARITHMIQUE : monter d'une octave (x2 en fréquence) donne toujours
// la même impression de "même écart". Si on faisait varier f de façon linéaire avec le potentiomètre,
// presque tout le réglage serait dans les aigus ! On utilise donc une échelle LOGARITHMIQUE :
//     f = fmin x (fmax / fmin) ^ (position)      position va de 0 (butée gauche) à 1 (butée droite)
int potentiometreVersFrequence(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  float position = brut / 1023.0;
  float frequence = FREQUENCE_MIN_HZ * pow((float)FREQUENCE_MAX_HZ / FREQUENCE_MIN_HZ, position);
  return (int)(frequence + 0.5);
}

// PÉRIODE T = 1 / f   (en secondes).  On la veut en microsecondes (1 s = 1 000 000 µs).
// Exemple : f = 1000 Hz -> T = 0,001 s = 1000 µs = 1 ms.
long periodeMicrosecondes(int frequence) {
  if (frequence <= 0) return 0;
  return 1000000L / frequence;
}

// Grave, médium, aigu.
const char* categorieFrequence(int frequence) {
  if (frequence < 250) return "Grave";
  if (frequence < 2000) return "Medium";
  return "Aigu";
}

// Une appréciation de la limite de l'oreille (très approximative : la vraie mesure se fait chez l'audioprothésiste).
const char* appreciationLimite(int frequence) {
  if (frequence >= 18000) return "Oreille de jeune !";
  if (frequence >= 14000) return "Oreille normale";
  if (frequence >= 10000) return "Un peu fatiguee";
  return "Bruit ? Verifie";
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lirePotentiometre() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_POTENTIOMETRE);
  return somme / NB_LECTURES;
}

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEcran() {
  char texte[24];
  snprintf(texte, sizeof(texte), "%d Hz %s", frequenceHz, categorieFrequence(frequenceHz));
  ecrireLigne(0, texte);
  if (messageLimite) {
    snprintf(texte, sizeof(texte), "Limite:%d Hz", limiteHauteHz);
  } else if (enRepos) {
    snprintf(texte, sizeof(texte), "Son coupe: repos");
  } else {
    long periode = periodeMicrosecondes(frequenceHz);
    if (periode >= 1000) {
      snprintf(texte, sizeof(texte), "T=%ld.%02ld ms", periode / 1000, (periode % 1000) / 10);
    } else {
      snprintf(texte, sizeof(texte), "T=%ld us", periode);
    }
  }
  ecrireLigne(1, texte);
}

// Joue la fréquence demandée (ou coupe le son), seulement si ça change : on évite de relancer tone() pour rien.
void jouer(int frequence) {
  if (frequence == frequenceJoueeHz) return;
  frequenceJoueeHz = frequence;
  if (frequence > 0) tone(PIN_BUZZER, frequence);
  else noTone(PIN_BUZZER);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  brutStable = lirePotentiometre();
  frequenceHz = potentiometreVersFrequence(brutStable);
  dernierMouvementMs = millis();
  afficherEcran();
  jouer(frequenceHz);
  Serial.println("Testeur d'oreille : monte la frequence jusqu'a ne plus rien entendre, puis appuie !");
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton : enregistre la limite (appuyé = LOW).
  int bouton = digitalRead(PIN_BOUTON);
  bool appui = (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS);
  if (appui) dernierAppuiMs = maintenantMs;
  boutonPrecedent = bouton;

  if (appui) {
    limiteHauteHz = frequenceHz;
    messageLimite = true;
    debutMessageMs = maintenantMs;
    Serial.print("Limite enregistree : ");
    Serial.print(limiteHauteHz);
    Serial.print(" Hz  (periode T = ");
    Serial.print(periodeMicrosecondes(limiteHauteHz));
    Serial.print(" us) -> ");
    Serial.println(appreciationLimite(limiteHauteHz));
  }
  if (messageLimite && maintenantMs - debutMessageMs >= DUREE_MESSAGE_MS) {
    messageLimite = false;
    redessiner = true;                  // on remet la période à l'écran
  }

  // 1. ATTENTE puis 2. ACTION : lecture du potentiomètre toutes les 20 ms.
  if (maintenantMs - derniereLectureMs >= PERIODE_LECTURE_MS) {
    derniereLectureMs = maintenantMs;
    int brut = lirePotentiometre();

    // 3. TRAITEMENT : on ne réagit que si le potentiomètre a vraiment bougé (zone morte).
    int ecart = brut - brutStable;
    if (ecart < 0) ecart = -ecart;
    if (ecart > ZONE_MORTE) {
      brutStable = brut;
      dernierMouvementMs = maintenantMs;
      enRepos = false;
    }
    int nouvelleFrequence = potentiometreVersFrequence(brutStable);
    if (!enRepos && maintenantMs - dernierMouvementMs >= REPOS_OREILLES_MS) {
      enRepos = true;                     // personne n'a touché depuis 10 s : on ménage les oreilles
    }
    bool changement = (nouvelleFrequence != frequenceHz) || appui || redessiner;
    redessiner = false;
    frequenceHz = nouvelleFrequence;

    // 4. RÉSULTAT : le buzzer et l'écran.
    jouer(enRepos ? 0 : frequenceHz);
    if (changement || messageLimite || enRepos) afficherEcran();
  }
}
