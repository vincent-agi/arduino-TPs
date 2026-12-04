// ============================================================
//  TP 12 - Le Coffre-Fort à Équations
//  Carte : Arduino Uno
//  Matériel : potentiomètre 10 kohms, 1 bouton, servomoteur SG90,
//             écran LCD 16x2 I2C
//
//  Principe : l'écran affiche une équation, par exemple "3x+5=20".
//  Tourne le potentiomètre pour choisir la valeur de x, puis
//  appuie sur le bouton pour valider. Résous les 3 équations de
//  suite pour que le servomoteur ouvre le verrou du coffre !
//  Trois erreurs : le coffre se bloque 10 secondes.
//
//  Bibliothèques : "LiquidCrystal I2C" (Frank de Brabander)
//                  et "Servo" (fournie avec l'IDE Arduino)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------- 1. Les broches ----------
const int PIN_POTENTIOMETRE = A0;
const int PIN_BOUTON = 2;          // INPUT_PULLUP : l'autre patte au GND
const int PIN_SERVO = 9;           // broche PWM (repérée par ~)

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);
Servo verrou;                      // l'objet qui pilote le servomoteur

// ---------- 2. Les réglages ----------
const int ANGLE_FERME = 0;         // le verrou est fermé à 0 degré
const int ANGLE_OUVERT = 90;       // le verrou est ouvert à 90 degrés

const int VALEUR_MAX = 20;         // on choisit x entre 0 et 20
const int NB_EQUATIONS = 3;        // 3 équations à résoudre de suite
const int NB_ERREURS_MAX = 3;      // 3 erreurs -> blocage

const int ZONE_MORTE = 6;          // le potentiomètre doit bouger de plus de 6 unités pour changer la valeur
const unsigned long ANTI_REBOND_MS = 200;
const unsigned long DUREE_MESSAGE_MS = 1500;
const unsigned long DUREE_OUVERT_MS = 6000;
const unsigned long DUREE_BLOCAGE_MS = 10000;

// Les états du coffre
const int ETAT_JEU = 0;            // on résout une équation
const int ETAT_BRAVO = 1;          // bonne réponse
const int ETAT_FAUX = 2;           // mauvaise réponse
const int ETAT_OUVERT = 3;         // coffre ouvert !
const int ETAT_BLOQUE = 4;         // trop d'erreurs

// ---------- 3. Variables ----------
int etat = ETAT_JEU;
unsigned long debutEtatMs = 0;
int niveau = 1;                    // numéro de l'équation (1, 2 ou 3)
int nbErreurs = 0;

// L'équation en cours : a x + b = c   (la solution est x)
int coeffA = 1;
int termeB = 0;
int resultatC = 0;
int solution = 0;

int brutStable = 0;                // dernière valeur "acceptée" du potentiomètre
int valeurChoisie = 0;             // x choisi par le joueur
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
char derniereLigne[2][17] = {"", ""};   // ce qui est déjà écrit à l'écran (pour éviter de le réécrire)

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Transforme la valeur du potentiomètre (0 à 1023) en un nombre entier de 0 à 20.
// On coupe l'intervalle 0-1023 en 21 morceaux égaux (un par valeur possible) :
//    valeur = brut x 21 / 1024
// (Avec la fonction map(), la valeur 20 ne serait atteinte qu'en butée à fond.)
int potentiometreVersValeur(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  return (int)((long)brut * (VALEUR_MAX + 1) / 1024);
}

// Construit l'équation  a x + b = c  à partir de la solution voulue.
// On part de la SOLUTION et on calcule c : ainsi on est sûr que l'équation a une solution entière !
//   niveau 1 :  x + b = c       (a = 1)
//   niveau 2 :  a x = c         (b = 0)
//   niveau 3 :  a x + b = c
void construireEquation(int niveauChoisi, int a, int b, int x) {
  coeffA = a;
  termeB = b;
  solution = x;
  if (niveauChoisi == 1) coeffA = 1;
  if (niveauChoisi == 2) termeB = 0;
  resultatC = coeffA * solution + termeB;    // c = a x + b
}

// Tire une équation au hasard pour un niveau donné.
void tirerEquation(int niveauChoisi) {
  int a = random(2, 10);                     // coefficient de 2 à 9
  int b = random(1, 21);                     // terme de 1 à 20
  int x = random(1, VALEUR_MAX);             // solution de 1 à 19
  construireEquation(niveauChoisi, a, b, x);
}

// Écrit l'équation sous forme de texte, par exemple "3x+5=20".
void texteEquation(char* tampon, int taille) {
  if (coeffA == 1 && termeB != 0) {
    snprintf(tampon, taille, "x+%d=%d", termeB, resultatC);        // x + b = c
  } else if (termeB == 0) {
    snprintf(tampon, taille, "%dx=%d", coeffA, resultatC);         // a x = c
  } else {
    snprintf(tampon, taille, "%dx+%d=%d", coeffA, termeB, resultatC);
  }
}

// Vérification : la valeur choisie est-elle solution ? On teste en remplaçant x dans l'équation.
bool estBonneReponse(int x) {
  return (coeffA * x + termeB) == resultatC;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

// N'écrit sur l'écran que si le texte a changé (évite le clignotement).
void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);   // complète avec des espaces jusqu'à 16
  if (strcmp(tampon, derniereLigne[ligne]) == 0) return;
  strcpy(derniereLigne[ligne], tampon);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

// Lit le potentiomètre 8 fois et fait la moyenne (lisse le bruit électrique).
int lirePotentiometre() {
  long somme = 0;
  for (int i = 0; i < 8; i++) somme = somme + analogRead(PIN_POTENTIOMETRE);
  return somme / 8;
}

void changerEtat(int nouvelEtat, unsigned long maintenantMs) {
  etat = nouvelEtat;
  debutEtatMs = maintenantMs;
}

void commencerNiveau(int numero) {
  niveau = numero;
  tirerEquation(niveau);
  char texte[17];
  char equation[17];
  texteEquation(equation, sizeof(equation));
  snprintf(texte, sizeof(texte), "%d/%d  %s", niveau, NB_EQUATIONS, equation);
  ecrireLigne(0, texte);
  Serial.print("Equation ");
  Serial.print(niveau);
  Serial.print(" : ");
  Serial.println(equation);
}

void afficherJeu() {
  char texte[17];
  snprintf(texte, sizeof(texte), "x = %d", valeurChoisie);
  ecrireLigne(1, texte);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  verrou.attach(PIN_SERVO);
  verrou.write(ANGLE_FERME);
  ecran.init();
  ecran.backlight();
  randomSeed(analogRead(A1));               // broche libre : bruit électrique = vrai hasard
  brutStable = lirePotentiometre();
  nbErreurs = 0;
  changerEtat(ETAT_JEU, millis());
  commencerNiveau(1);
}

void loop() {
  unsigned long maintenantMs = millis();
  unsigned long ecouleMs = maintenantMs - debutEtatMs;

  // Détection d'un appui sur le bouton (appuyé = LOW avec INPUT_PULLUP).
  int bouton = digitalRead(PIN_BOUTON);
  bool appui = (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS);
  if (appui) dernierAppuiMs = maintenantMs;
  boutonPrecedent = bouton;

  if (etat == ETAT_JEU) {
    // 1. ATTENTE : le joueur tourne le potentiomètre.
    int brut = lirePotentiometre();
    int ecart = brut - brutStable;
    if (ecart < 0) ecart = -ecart;
    if (ecart > ZONE_MORTE) brutStable = brut;      // on ne change que si ça a vraiment bougé
    valeurChoisie = potentiometreVersValeur(brutStable);
    afficherJeu();

    if (appui) {
      // 2. ACTION + 3. TRAITEMENT : on vérifie la réponse.
      if (estBonneReponse(valeurChoisie)) {
        ecrireLigne(1, "Bravo !");
        changerEtat(ETAT_BRAVO, maintenantMs);
        Serial.println("Bonne reponse !");
      } else {
        nbErreurs = nbErreurs + 1;
        char texte[17];
        snprintf(texte, sizeof(texte), "Faux! Erreur %d/%d", nbErreurs, NB_ERREURS_MAX);
        ecrireLigne(1, texte);
        changerEtat(ETAT_FAUX, maintenantMs);
        Serial.println("Mauvaise reponse.");
      }
    }

  } else if (etat == ETAT_BRAVO) {
    // 4. RÉSULTAT : après un message, équation suivante... ou ouverture !
    if (ecouleMs >= DUREE_MESSAGE_MS) {
      if (niveau >= NB_EQUATIONS) {
        verrou.write(ANGLE_OUVERT);                  // le servomoteur tourne : le verrou s'ouvre
        ecrireLigne(0, "COFFRE OUVERT !");
        ecrireLigne(1, "Bravo champion");
        changerEtat(ETAT_OUVERT, maintenantMs);
        Serial.println("COFFRE OUVERT !");
      } else {
        commencerNiveau(niveau + 1);
        changerEtat(ETAT_JEU, maintenantMs);
      }
    }

  } else if (etat == ETAT_FAUX) {
    if (ecouleMs >= DUREE_MESSAGE_MS) {
      if (nbErreurs >= NB_ERREURS_MAX) {
        ecrireLigne(0, "COFFRE BLOQUE");
        changerEtat(ETAT_BLOQUE, maintenantMs);
        Serial.println("Trop d'erreurs : coffre bloque 10 s.");
      } else {
        changerEtat(ETAT_JEU, maintenantMs);
      }
    }

  } else if (etat == ETAT_OUVERT) {
    if (ecouleMs >= DUREE_OUVERT_MS) {
      verrou.write(ANGLE_FERME);                     // on referme et on recommence
      nbErreurs = 0;
      commencerNiveau(1);
      changerEtat(ETAT_JEU, maintenantMs);
    }

  } else {   // ETAT_BLOQUE
    unsigned long restantS = (DUREE_BLOCAGE_MS - ecouleMs) / 1000 + 1;
    if (ecouleMs < DUREE_BLOCAGE_MS) {
      char texte[17];
      snprintf(texte, sizeof(texte), "Attends %lu s", restantS);
      ecrireLigne(1, texte);
    } else {
      nbErreurs = 0;
      commencerNiveau(1);
      changerEtat(ETAT_JEU, maintenantMs);
    }
  }
}
