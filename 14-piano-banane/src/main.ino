// ============================================================
//  TP 14 - Le Piano Banane
//  Carte : Arduino Uno
//  Matériel : 6 fruits ou légumes (bananes, citrons, tomates...),
//             6 résistances de 1 mégohm (1 Mohm), 1 buzzer,
//             1 fil "de terre" relié au GND que tu tiens dans la main
//
//  Principe : les fruits CONDUISENT un peu l'électricité (leur jus
//  contient des sels). Quand tu tiens le fil de terre d'une main et
//  que tu touches un fruit de l'autre, ton corps ferme un circuit :
//  le courant passe de l'entrée de l'Arduino jusqu'au GND, à travers
//  le fruit et toi. L'Arduino le détecte et joue une note !
//  (Ce courant est minuscule : il est totalement sans danger.)
//
//  Aucune bibliothèque nécessaire.
// ============================================================

#include <math.h>

// ---------- 1. Les broches ----------
const int NB_TOUCHES = 6;
// Les 6 entrées analogiques A0 à A5 : une par fruit (do, ré, mi, fa, sol, la).
const int PINS_TOUCHES[NB_TOUCHES] = {A0, A1, A2, A3, A4, A5};
const int PIN_BUZZER = 8;

// ---------- 2. Les notes ----------
// Pour chaque touche : combien de demi-tons la note est-elle au-dessus (ou en dessous) du LA de référence ?
// Le LA 440 Hz est la note de référence des musiciens (le "la du diapason").
//            do   ré   mi   fa   sol  la
//            -9   -7   -5   -4   -2    0     (demi-tons par rapport au la)
const int DEMI_TONS_DEPUIS_LA[NB_TOUCHES] = {-9, -7, -5, -4, -2, 0};
const char* NOMS_NOTES[NB_TOUCHES] = {"Do", "Re", "Mi", "Fa", "Sol", "La"};
const float FREQUENCE_LA_HZ = 440.0;

// ---------- 3. Les réglages ----------
const int NB_LECTURES_CALIBRATION = 50;     // 50 lectures par fruit au démarrage (1 seconde)
const unsigned long PERIODE_LECTURE_MS = 20;
const int MARGE_TOUCHE = 150;               // le fruit est "touché" si la valeur chute de plus de 150...
const int MARGE_RELACHE = 75;               // ...et "relâché" quand elle remonte à moins de 75 sous la normale
const int BASE_MINIMALE = 600;              // une valeur "au repos" doit être élevée (proche de 1023)
const int BASE_PAR_DEFAUT = 1000;
const float COEFF_SUIVI = 0.01;             // la valeur normale suit lentement les dérives (humidité de l'air...)

// ---------- 4. Variables ----------
float valeurRepos[NB_TOUCHES];              // valeur normale (non touchée) de chaque entrée
bool touchee[NB_TOUCHES];                   // true si le fruit est touché en ce moment
long sommeCalibration[NB_TOUCHES];
int nbLecturesCalibration = 0;
bool calibrationFinie = false;
int toucheActive = -1;                      // numéro de la touche qui sonne (-1 = silence)
unsigned long derniereLectureMs = 0;
int dernierBrut[NB_TOUCHES];

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Fréquence d'une note (en Hz) à partir de son écart en demi-tons avec le LA 440.
// En musique, monter d'un demi-ton = multiplier la fréquence par 2^(1/12) (≈ 1,0595).
// 12 demi-tons = 1 octave = multiplier par 2 (2^(12/12) = 2).
//    fréquence = 440 x 2^(demi-tons / 12)
int frequenceNote(int demiTons) {
  float frequence = FREQUENCE_LA_HZ * pow(2.0, demiTons / 12.0);
  return (int)(frequence + 0.5);            // on arrondit à l'entier le plus proche
}

// Le fruit est-il touché ?
// Quand on le touche, la valeur lue CHUTE (le courant s'échappe vers le GND à travers nous).
// HYSTÉRÉSIS : on utilise 2 seuils différents (touche / relâche) pour éviter que la note
// ne "grésille" quand la valeur hésite autour d'un seuil unique.
bool estTouche(int brut, float valeurNormale, bool etaitTouche) {
  if (etaitTouche) {
    return brut < valeurNormale - MARGE_RELACHE;     // on reste "touché" tant qu'on n'est pas remonté assez
  }
  return brut < valeurNormale - MARGE_TOUCHE;        // on devient "touché" si on chute assez
}

// Quelle touche doit sonner ? Un buzzer ne joue qu'une note à la fois.
//   - Si une NOUVELLE touche vient d'être appuyée, c'est elle qui sonne.
//   - Sinon la touche active continue tant qu'elle est touchée.
//   - Sinon on prend la première touche encore appuyée, ou le silence (-1).
int choisirTouche(const bool maintenant[NB_TOUCHES], const bool avant[NB_TOUCHES], int activeActuelle) {
  for (int i = 0; i < NB_TOUCHES; i++) {
    if (maintenant[i] && !avant[i]) return i;               // nouvelle touche : elle prend la main
  }
  if (activeActuelle >= 0 && maintenant[activeActuelle]) return activeActuelle;
  for (int i = 0; i < NB_TOUCHES; i++) {
    if (maintenant[i]) return i;
  }
  return -1;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

// Lit une entrée analogique avec 2 précautions :
// 1) une lecture "à vide" : le convertisseur de l'Arduino est partagé entre toutes les entrées ;
//    avec une source à très haute résistance (1 Mohm), il garde un peu de la lecture précédente.
// 2) on moyenne 4 lectures pour lisser le bruit.
int lireTouche(int numero) {
  analogRead(PINS_TOUCHES[numero]);          // lecture à vide, jetée
  long somme = 0;
  for (int i = 0; i < 4; i++) somme = somme + analogRead(PINS_TOUCHES[numero]);
  return somme / 4;
}

void jouerNote(int touche) {
  if (touche >= 0) {
    tone(PIN_BUZZER, frequenceNote(DEMI_TONS_DEPUIS_LA[touche]));
  } else {
    noTone(PIN_BUZZER);
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BUZZER, OUTPUT);
  for (int i = 0; i < NB_TOUCHES; i++) {
    pinMode(PINS_TOUCHES[i], INPUT);
    valeurRepos[i] = BASE_PAR_DEFAUT;
    touchee[i] = false;
    sommeCalibration[i] = 0;
    dernierBrut[i] = 0;
  }
  Serial.println("Calibration : ne touche aucun fruit pendant 1 seconde...");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE : on lit les fruits toutes les 20 ms.
  if (maintenantMs - derniereLectureMs < PERIODE_LECTURE_MS) return;
  derniereLectureMs = maintenantMs;

  // 2. ACTION : lecture des 6 entrées.
  for (int i = 0; i < NB_TOUCHES; i++) dernierBrut[i] = lireTouche(i);

  if (!calibrationFinie) {
    // Au démarrage, on mesure la valeur "normale" de chaque fruit (quand personne ne le touche).
    for (int i = 0; i < NB_TOUCHES; i++) sommeCalibration[i] = sommeCalibration[i] + dernierBrut[i];
    nbLecturesCalibration = nbLecturesCalibration + 1;
    if (nbLecturesCalibration >= NB_LECTURES_CALIBRATION) {
      for (int i = 0; i < NB_TOUCHES; i++) {
        float moyenne = (float)sommeCalibration[i] / nbLecturesCalibration;
        if (moyenne < BASE_MINIMALE) {
          // Valeur anormalement basse : quelqu'un touchait ce fruit, ou il est mal branché.
          Serial.print("Attention : le fruit ");
          Serial.print(NOMS_NOTES[i]);
          Serial.println(" semble touche ou mal branche !");
          valeurRepos[i] = BASE_PAR_DEFAUT;
        } else {
          valeurRepos[i] = moyenne;
        }
      }
      calibrationFinie = true;
      Serial.println("Pret ! Tiens le fil de terre et touche les fruits.");
    }
    return;
  }

  // 3. TRAITEMENT : quels fruits sont touchés ?
  bool avant[NB_TOUCHES];
  for (int i = 0; i < NB_TOUCHES; i++) {
    avant[i] = touchee[i];
    touchee[i] = estTouche(dernierBrut[i], valeurRepos[i], avant[i]);
    // Quand le fruit n'est pas touché, la valeur normale suit lentement la mesure.
    if (!touchee[i]) valeurRepos[i] = valeurRepos[i] + COEFF_SUIVI * (dernierBrut[i] - valeurRepos[i]);
  }

  int nouvelleTouche = choisirTouche(touchee, avant, toucheActive);

  // 4. RÉSULTAT : on ne change le son que si la touche active a changé.
  if (nouvelleTouche != toucheActive) {
    toucheActive = nouvelleTouche;
    jouerNote(toucheActive);
    if (toucheActive >= 0) {
      Serial.print(NOMS_NOTES[toucheActive]);
      Serial.print(" : ");
      Serial.print(frequenceNote(DEMI_TONS_DEPUIS_LA[toucheActive]));
      Serial.println(" Hz");
    }
  }
}
