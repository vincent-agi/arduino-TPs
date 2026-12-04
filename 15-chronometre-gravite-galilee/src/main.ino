// ============================================================
//  TP 15 - Le Chronomètre de Galilée (la chute libre)
//  Carte : Arduino Uno
//  Matériel : 1 bouton "de lâcher" (contact sur lequel repose la bille),
//             1 capteur piézoélectrique (disque de buzzer) + résistance 1 Mohm,
//             écran LCD 16x2 I2C
//
//  Principe : on pose une bille sur le bouton (elle l'enfonce). Quand
//  on la lâche, le bouton se relâche : le chronomètre DÉMARRE. Quand la
//  bille touche le sol, le disque piézo capte le choc : le chronomètre
//  S'ARRÊTE. Avec la hauteur de chute d et le temps t, on retrouve
//  l'accélération de la pesanteur g :    d = 1/2 x g x t²   donc   g = 2d / t²
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_BOUTON_LACHER = 2;     // INPUT_PULLUP : LOW = la bille est posée dessus, HIGH = elle est partie
const int PIN_PIEZO = A0;            // le disque piézo envoie une petite tension quand il reçoit un choc

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
// Hauteur de chute en mètres : de la BASE de la bille posée jusqu'au disque piézo. MESURE-LA au mètre !
const float HAUTEUR_CHUTE_M = 1.00;
const float G_REFERENCE = 9.81;                    // valeur de référence, en m/s²

const int SEUIL_IMPACT = 80;                       // choc détecté si la lecture dépasse 80 (sur 1023)
const unsigned long IGNORER_DEBUT_US = 50000UL;    // on ignore les vibrations des 50 premières ms (le lâcher lui-même)
const unsigned long TEMPS_MAX_US = 2000000UL;      // au-delà de 2 s : on abandonne
const unsigned long ANTI_REBOND_US = 20000UL;      // le bouton doit être stable 20 ms avant d'être "armé"

// Les états du chronomètre
const int ETAT_ATTENTE_BILLE = 0;    // on attend que la bille soit posée sur le bouton
const int ETAT_ARME = 1;             // bille posée : prêt à lâcher !
const int ETAT_CHUTE = 2;            // la bille tombe : le chrono tourne
const int ETAT_RESULTAT = 3;         // on affiche le résultat

// ---------- 3. Variables ----------
int etat = ETAT_ATTENTE_BILLE;
unsigned long debutChuteUs = 0;      // instant du lâcher (en microsecondes)
unsigned long tempsChuteUs = 0;      // durée de la chute (en microsecondes)
unsigned long debutPoseUs = 0;       // depuis quand la bille est posée (anti-rebond)
float gMesure = 0.0;
int nbEssais = 0;
float sommeG = 0.0;
bool chutePerdue = false;            // true si aucun impact n'a été détecté

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Convertit des microsecondes en secondes (1 s = 1 000 000 µs).
float microsecondesVersSecondes(unsigned long microsecondes) {
  return microsecondes / 1000000.0;
}

// CHUTE LIBRE (Galilée) : d = 1/2 x g x t²
// On isole g :  g = 2 x d / t²
float calculerG(float hauteurMetres, unsigned long tempsUs) {
  if (tempsUs == 0) return 0.0;                      // évite de diviser par zéro
  float t = microsecondesVersSecondes(tempsUs);
  return 2.0 * hauteurMetres / (t * t);
}

// Temps de chute THÉORIQUE avec g = 9,81 :  t = racine( 2 x d / g )
float tempsTheoriqueSecondes(float hauteurMetres) {
  return sqrt(2.0 * hauteurMetres / G_REFERENCE);
}

// Écart entre la valeur mesurée et la valeur de référence, en pourcentage.
float ecartPourcent(float valeurMesuree, float valeurReference) {
  return (valeurMesuree - valeurReference) / valeurReference * 100.0;
}

// Vitesse atteinte au sol : v = g x t  (en m/s)
float vitesseAuSol(float g, float tempsSecondes) {
  return g * tempsSecondes;
}

// Une mesure est plausible si g est entre 5 et 15 m/s² (sinon : bille accrochée, mauvais capteur...).
bool mesurePlausible(float g) {
  return g > 5.0 && g < 15.0;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);    // complète avec des espaces jusqu'à 16
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEtat() {
  char texte[24];
  if (etat == ETAT_ATTENTE_BILLE) {
    ecrireLigne(0, "Galilee: g=?");
    ecrireLigne(1, "Pose la bille");
  } else if (etat == ETAT_ARME) {
    ecrireLigne(0, "Pret ! Lache...");
    ecrireLigne(1, "d=1.00 m");
  } else if (etat == ETAT_CHUTE) {
    ecrireLigne(0, "Chute en cours");
    ecrireLigne(1, "");
  } else if (chutePerdue) {
    ecrireLigne(0, "Pas d'impact !");
    ecrireLigne(1, "Verifie le piezo");
  } else {
    // Pas de "float" dans snprintf sur Arduino Uno : on affiche des entiers.
    // t en dixièmes de ms : 451,7 ms -> 4517  -> "451.7"
    long tDixiemesMs = (long)(tempsChuteUs / 100);
    snprintf(texte, sizeof(texte), "t=%ld.%ld ms", tDixiemesMs / 10, tDixiemesMs % 10);
    ecrireLigne(0, texte);
    // g en centièmes : 9,84 -> 984 -> "9.84"
    int gCentiemes = (int)(gMesure * 100 + 0.5);
    snprintf(texte, sizeof(texte), "g=%d.%02d m/s2", gCentiemes / 100, gCentiemes % 100);
    ecrireLigne(1, texte);
  }
}

void changerEtat(int nouvelEtat) {
  etat = nouvelEtat;
  afficherEtat();
}

void afficherResultatSerie() {
  Serial.print("Essai ");
  Serial.print(nbEssais);
  Serial.print(" : t = ");
  Serial.print(microsecondesVersSecondes(tempsChuteUs), 4);
  Serial.print(" s | g = ");
  Serial.print(gMesure, 2);
  Serial.print(" m/s2 | ecart = ");
  Serial.print(ecartPourcent(gMesure, G_REFERENCE), 1);
  Serial.print(" % | vitesse au sol = ");
  Serial.print(vitesseAuSol(gMesure, microsecondesVersSecondes(tempsChuteUs)), 2);
  Serial.println(" m/s");
  Serial.print("   (temps theorique : ");
  Serial.print(tempsTheoriqueSecondes(HAUTEUR_CHUTE_M), 4);
  Serial.print(" s)  Moyenne de g sur ");
  Serial.print(nbEssais);
  Serial.print(" essai(s) : ");
  Serial.println(sommeG / nbEssais, 2);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON_LACHER, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  changerEtat(ETAT_ATTENTE_BILLE);
  Serial.print("Chronometre de Galilee. Hauteur de chute : ");
  Serial.print(HAUTEUR_CHUTE_M, 2);
  Serial.println(" m");
}

// loop() tourne en boucle SANS delay() : elle lit le capteur des milliers de fois par seconde,
// ce qui permet de mesurer le temps à 0,1 milliseconde près.
void loop() {
  unsigned long maintenantUs = micros();     // micros() = microsecondes depuis le démarrage
  bool billePosee = (digitalRead(PIN_BOUTON_LACHER) == LOW);

  if (etat == ETAT_ATTENTE_BILLE || etat == ETAT_RESULTAT) {
    // 1. ATTENTE : on attend que la bille soit posée (stable pendant 20 ms).
    if (!billePosee) {
      debutPoseUs = maintenantUs;
    } else if (maintenantUs - debutPoseUs >= ANTI_REBOND_US) {
      changerEtat(ETAT_ARME);
    }

  } else if (etat == ETAT_ARME) {
    // 2. ACTION : la bille est lâchée -> le bouton se relâche -> le chrono démarre !
    if (!billePosee) {
      debutChuteUs = maintenantUs;
      changerEtat(ETAT_CHUTE);
    }

  } else if (etat == ETAT_CHUTE) {
    unsigned long ecouleUs = maintenantUs - debutChuteUs;
    int choc = analogRead(PIN_PIEZO);

    if (ecouleUs >= IGNORER_DEBUT_US && choc >= SEUIL_IMPACT) {
      // 3. TRAITEMENT : impact ! On fige le temps et on calcule g.
      tempsChuteUs = ecouleUs;
      gMesure = calculerG(HAUTEUR_CHUTE_M, tempsChuteUs);
      chutePerdue = false;
      if (mesurePlausible(gMesure)) {
        nbEssais = nbEssais + 1;
        sommeG = sommeG + gMesure;
        afficherResultatSerie();
      } else {
        Serial.println("Mesure non plausible : on ne la compte pas.");
      }
      debutPoseUs = maintenantUs;
      changerEtat(ETAT_RESULTAT);            // 4. RÉSULTAT affiché
    } else if (ecouleUs >= TEMPS_MAX_US) {
      chutePerdue = true;
      Serial.println("Aucun impact detecte.");
      debutPoseUs = maintenantUs;
      changerEtat(ETAT_RESULTAT);
    }
  }
}
