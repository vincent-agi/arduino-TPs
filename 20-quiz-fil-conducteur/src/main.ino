// ============================================================
//  TP 20 - Le Quiz du Fil Conducteur
//  Carte : Arduino Uno
//  Matériel : 5 "cartes réponse" (chacune cache une résistance différente :
//             1 k, 2,2 k, 4,7 k, 10 k, 22 kohms), 1 résistance fixe de 10 kohms,
//             1 prise à 2 trous (douilles) pour brancher les cartes,
//             écran LCD 16x2 I2C, 1 buzzer
//
//  Principe : l'écran pose une question. L'élève répond en branchant
//  la carte réponse (1, 2, 3, 4) dans la prise : le circuit se FERME
//  et l'Arduino reconnaît la carte grâce à la valeur de sa résistance
//  (pont diviseur de tension). La carte 5 sert à "passer".
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>
#include <string.h>

// ---------- 1. Les broches ----------
const int PIN_PRISE = A0;           // mesure la tension du pont diviseur
const int PIN_BUZZER = 8;

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les cartes réponse ----------
const float RESISTANCE_FIXE_OHMS = 10000.0;      // la résistance fixe de 10 kohms
const int NB_CARTES = 5;
// La résistance cachée dans chaque carte (carte 1 à carte 5), en ohms.
const float RESISTANCES_CARTES[NB_CARTES] = {1000.0, 2200.0, 4700.0, 10000.0, 22000.0};

const int BRUT_PAS_DE_CARTE = 950;               // prise ouverte : la tension monte à ~5 V -> valeur proche de 1023
const int BRUT_COURT_CIRCUIT = 15;               // prise en court-circuit : valeur proche de 0
const unsigned long DUREE_STABLE_MS = 150;       // la carte doit être stable 150 ms avant d'être lue
const unsigned long DUREE_MESSAGE_MS = 1800;

// ---------- 3. Les questions ----------
const int NB_QUESTIONS = 5;
// Chaque question tient sur 2 lignes de 16 caractères maximum.
// La réponse est le numéro de la carte (1 à 4).
const char* QUESTIONS_LIGNE1[NB_QUESTIONS] = {"Qui conduit ?", "Pile: bornes ?", "Planete rouge", "Pattes insecte", "Capitale FR ?"};
const char* QUESTIONS_LIGNE2[NB_QUESTIONS] = {"1Bois 2Fer 3Pvc", "1:1 2:2 3:3 4:4", "1Mars 2Venus", "1:2 2:4 3:6 4:8", "1Nice 2Paris"};
const int BONNES_REPONSES[NB_QUESTIONS] = {2, 2, 1, 3, 2};

// ---------- 4. États ----------
const int ETAT_QUESTION = 0;         // on attend une carte
const int ETAT_MESSAGE = 1;          // Bravo ! / Raté (la carte peut rester branchée, on attend)
const int ETAT_FIN = 3;              // score final
int etat = ETAT_QUESTION;
unsigned long debutEtatMs = 0;

int questionActuelle = 0;
int score = 0;
int carteStable = 0;                 // carte reconnue ET stable depuis 150 ms (0 = aucune)
int carteCandidate = 0;              // carte vue au dernier tour (pas encore forcément stable)
unsigned long debutCandidateMs = 0;  // depuis quand on voit cette carte
bool attendreRetrait = false;        // true : on attend que la carte soit retirée avant de continuer
bool derniereReponseJuste = false;

// Mélodies : liste de (fréquence en Hz, durée en ms). 0 Hz = silence.
const int NB_NOTES_MAX = 4;
int melodieFrequences[NB_NOTES_MAX];
unsigned long melodieDurees[NB_NOTES_MAX];
int melodieTaille = 0;
int melodieIndex = 0;
unsigned long debutNoteMs = 0;
bool melodieEnCours = false;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// PONT DIVISEUR :  5 V ──[ 10 kohms fixe ]──┬──[ carte Rx ]── GND
//                                           └── A0
// brut = 1023 x Rx / (Rfixe + Rx)  : plus Rx est grande, plus la valeur lue est GRANDE.
// Rx = 1 k -> 93    2,2 k -> 184    4,7 k -> 327    10 k -> 512    22 k -> 703
int brutAttendu(int numeroCarte) {
  float rx = RESISTANCES_CARTES[numeroCarte - 1];
  return (int)(1023.0 * rx / (RESISTANCE_FIXE_OHMS + rx) + 0.5);
}

// Reconnaît la carte : on choisit celle dont la valeur attendue est la PLUS PROCHE de la mesure.
// Renvoie 0 s'il n'y a pas de carte (prise ouverte) ou en cas de court-circuit.
// Les résistances ont 5 % d'erreur : prendre "la plus proche" tolère ce petit écart.
int reconnaitreCarte(int brut) {
  if (brut >= BRUT_PAS_DE_CARTE) return 0;
  if (brut <= BRUT_COURT_CIRCUIT) return 0;
  int meilleureCarte = 1;
  int plusPetitEcart = 9999;
  for (int carte = 1; carte <= NB_CARTES; carte++) {
    int ecart = brut - brutAttendu(carte);
    if (ecart < 0) ecart = -ecart;                 // valeur absolue
    if (ecart < plusPetitEcart) {
      plusPetitEcart = ecart;
      meilleureCarte = carte;
    }
  }
  return meilleureCarte;
}

// Phrase d'appréciation selon le score final.
const char* messageFinal(int bonnesReponses) {
  if (bonnesReponses == NB_QUESTIONS) return "Champion !";
  if (bonnesReponses >= 3) return "Bien joue !";
  if (bonnesReponses >= 1) return "Courage !";
  return "Reessaie !";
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

// Lance une petite mélodie sans bloquer le programme.
void lancerMelodie(const int frequences[], const unsigned long durees[], int taille) {
  for (int i = 0; i < taille; i++) { melodieFrequences[i] = frequences[i]; melodieDurees[i] = durees[i]; }
  melodieTaille = taille;
  melodieIndex = 0;
  melodieEnCours = true;
  debutNoteMs = millis();
  if (melodieFrequences[0] > 0) tone(PIN_BUZZER, melodieFrequences[0]); else noTone(PIN_BUZZER);
}

void gererMelodie(unsigned long maintenantMs) {
  if (!melodieEnCours) return;
  if (maintenantMs - debutNoteMs >= melodieDurees[melodieIndex]) {
    melodieIndex = melodieIndex + 1;
    if (melodieIndex >= melodieTaille) {
      noTone(PIN_BUZZER);
      melodieEnCours = false;
      return;
    }
    debutNoteMs = maintenantMs;
    if (melodieFrequences[melodieIndex] > 0) tone(PIN_BUZZER, melodieFrequences[melodieIndex]); else noTone(PIN_BUZZER);
  }
}

void jouerBonneReponse() {
  const int f[] = {880, 1320};  const unsigned long d[] = {120, 200};
  lancerMelodie(f, d, 2);
}
void jouerMauvaiseReponse() {
  const int f[] = {300, 200};  const unsigned long d[] = {200, 300};
  lancerMelodie(f, d, 2);
}

void afficherQuestion() {
  char texte[24];
  snprintf(texte, sizeof(texte), "%d.%s", questionActuelle + 1, QUESTIONS_LIGNE1[questionActuelle]);
  ecrireLigne(0, texte);
  ecrireLigne(1, QUESTIONS_LIGNE2[questionActuelle]);
}

void changerEtat(int nouvelEtat, unsigned long maintenantMs) {
  etat = nouvelEtat;
  debutEtatMs = maintenantMs;
}

void passerALaSuite(unsigned long maintenantMs) {
  questionActuelle = questionActuelle + 1;
  if (questionActuelle >= NB_QUESTIONS) {
    char texte[24];
    snprintf(texte, sizeof(texte), "Score : %d/%d", score, NB_QUESTIONS);
    ecrireLigne(0, texte);
    ecrireLigne(1, messageFinal(score));
    Serial.println(texte);
    changerEtat(ETAT_FIN, maintenantMs);
  } else {
    afficherQuestion();
    changerEtat(ETAT_QUESTION, maintenantMs);
  }
}

void recommencer(unsigned long maintenantMs) {
  questionActuelle = 0;
  score = 0;
  afficherQuestion();
  changerEtat(ETAT_QUESTION, maintenantMs);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BUZZER, OUTPUT);
  ecran.init();
  ecran.backlight();
  ecrireLigne(0, "Quiz du fil");
  ecrireLigne(1, "conducteur !");
  recommencer(millis());
}

void loop() {
  unsigned long maintenantMs = millis();
  gererMelodie(maintenantMs);

  // On lit la prise : quelle carte est branchée ? (0 = aucune)
  int carteVue = reconnaitreCarte(analogRead(PIN_PRISE));

  // ANTI-FAUX-CONTACT : la carte doit rester la même pendant 150 ms avant d'être validée.
  if (carteVue != carteCandidate) {
    carteCandidate = carteVue;
    debutCandidateMs = maintenantMs;
  }
  if (maintenantMs - debutCandidateMs >= DUREE_STABLE_MS) carteStable = carteCandidate;

  // Après une réponse, on ignore tout tant que la carte n'a pas été retirée.
  if (attendreRetrait) {
    if (carteStable == 0) attendreRetrait = false;
    return;
  }

  if (etat == ETAT_QUESTION) {
    // 1. ATTENTE puis 2. ACTION : une carte est branchée.
    if (carteStable != 0) {
      if (carteStable == 5) {
        // Carte 5 = "je passe la question" (aucun point).
        derniereReponseJuste = false;
        ecrireLigne(1, "On passe !");
        Serial.println("Question passee.");
      } else {
        // 3. TRAITEMENT : est-ce la bonne réponse ?
        derniereReponseJuste = (carteStable == BONNES_REPONSES[questionActuelle]);
        if (derniereReponseJuste) {
          score = score + 1;
          ecrireLigne(1, "Bravo !");
          jouerBonneReponse();
        } else {
          ecrireLigne(1, "Rate...");
          jouerMauvaiseReponse();
        }
        Serial.print("Carte ");
        Serial.print(carteStable);
        Serial.println(derniereReponseJuste ? " : juste" : " : faux");
      }
      changerEtat(ETAT_MESSAGE, maintenantMs);
    }

  } else if (etat == ETAT_MESSAGE) {
    // 4. RÉSULTAT : le message reste 1,8 s à l'écran, puis question suivante (ou score final).
    if (maintenantMs - debutEtatMs >= DUREE_MESSAGE_MS) {
      passerALaSuite(maintenantMs);
      attendreRetrait = (carteStable != 0);          // la carte est peut-être encore branchée : on attend qu'elle parte
    }

  } else {   // ETAT_FIN
    // Brancher une carte relance une partie.
    if (carteStable != 0 && maintenantMs - debutEtatMs >= 1000) {
      recommencer(maintenantMs);
      attendreRetrait = true;
    }
  }
}
