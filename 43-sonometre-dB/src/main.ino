// ============================================================
//  TP 43 - Le Sonomètre (mesurer le bruit en décibels)
//  Carte : Arduino Uno
//  Matériel : module micro à amplificateur MAX4466 (sortie analogique), 3 LED (verte, orange,
//             rouge) + 3 résistances de 220 ohms, 1 bouton, écran LCD I2C
//
//  Principe : un micro transforme le son en une petite tension qui oscille autour de 2,5 V.
//  Plus le son est fort, plus l'oscillation est GRANDE. L'Arduino mesure l'amplitude (valeur
//  efficace, ou "RMS") et la convertit en DÉCIBELS (dB), une échelle LOGARITHMIQUE :
//  +10 dB = un son 10 fois plus puissant ; +3 dB = 2 fois plus puissant.
//  Au-dessus de 85 dB, l'oreille est en danger si on y reste longtemps !
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_MICRO = A0;
const int PIN_LED_VERTE = 4;
const int PIN_LED_ORANGE = 5;
const int PIN_LED_ROUGE = 6;
const int PIN_BOUTON = 2;             // INPUT_PULLUP : calibre, ou remet le maximum à zéro (appui long)

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const int CENTRE_MICRO = 512;                       // au silence, le MAX4466 donne une tension au milieu : valeur ~ 512
const unsigned long DUREE_FENETRE_MS = 100;         // on mesure l'amplitude pendant 100 ms
const int NB_FENETRES_PAR_SECONDE = 10;
const int NB_SECONDES_LEQ = 60;                     // niveau moyen sur 60 secondes
const float DECIBELS_PLANCHER = 30.0;               // en dessous : on affiche "30 dB" (bruit de fond du micro)
const float DECALAGE_DB_PAR_DEFAUT = 35.0;          // 20 x log10(rms) + 35 : rms = 10 -> 55 dB (À CALIBRER avec un vrai sonomètre !)
const float NIVEAU_CALIBRATION_DB = 60.0;           // on calibre avec un son de 60 dB (appli de sonomètre sur téléphone)
const float SEUIL_NORMAL = 40.0, SEUIL_BRUYANT = 60.0, SEUIL_TRES_BRUYANT = 70.0, SEUIL_DANGER = 85.0;
const unsigned long ANTI_REBOND_MS = 300;
const unsigned long APPUI_LONG_MS = 1500;
const unsigned long PERIODE_AFFICHAGE_MS = 300;

// ---------- 3. Variables ----------
float decalageDb = DECALAGE_DB_PAR_DEFAUT;
long nbEchantillons = 0;
long sommeEcarts = 0;                 // somme des (valeur - 512)
long sommeCarres = 0;                 // somme des (valeur - 512)²
unsigned long debutFenetreMs = 0;
float niveauDb = DECIBELS_PLANCHER;
float maxDb = DECIBELS_PLANCHER;
float niveauxSeconde[NB_SECONDES_LEQ];   // un niveau (dB) par seconde, sur les 60 dernières secondes
int nbSecondes = 0;
int indexSeconde = 0;
float energieSeconde = 0.0;           // somme des énergies des fenêtres de la seconde en cours
int nbFenetresSeconde = 0;
float dernierRms = 0.0;
int boutonPrecedent = HIGH;
unsigned long debutAppuiMs = 0, dernierAffichageMs = 0;
bool appuiEnCours = false;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// VALEUR EFFICACE (RMS = Root Mean Square) : l'amplitude "moyenne" d'un signal qui oscille.
//   1) on élève chaque écart au carré (pour que les valeurs négatives comptent aussi) ;
//   2) on fait la MOYENNE ; 3) on prend la RACINE CARRÉE.
// On enlève aussi la moyenne des écarts (variance = moyenne des carrés - carré de la moyenne) pour ignorer
// un petit décalage constant du micro : cela s'appelle l'ÉCART-TYPE.
float valeurEfficace(long sommeDesCarres, long sommeDesEcarts, long nombre) {
  if (nombre <= 0) return 0.0;
  double moyenneCarres = (double)sommeDesCarres / nombre;
  double moyenne = (double)sommeDesEcarts / nombre;
  double variance = moyenneCarres - moyenne * moyenne;
  if (variance < 0) variance = 0;
  return sqrt(variance);
}

// DÉCIBELS : échelle logarithmique. Si l'amplitude est multipliée par 10, on ajoute 20 dB.
//        niveau (dB) = 20 x log10( amplitude ) + décalage      (le décalage s'obtient par la calibration)
float rmsVersDecibels(float rms, float decalage) {
  if (rms < 1.0) rms = 1.0;                         // log10(0) n'existe pas : on plafonne vers le bas
  float db = 20.0 * log10(rms) + decalage;
  if (db < DECIBELS_PLANCHER) db = DECIBELS_PLANCHER;
  return db;
}

// CALIBRATION : on connaît le niveau d'un son de référence (par ex. 60 dB mesurés avec un téléphone).
// On ajuste le décalage pour que le sonomètre affiche la même chose :  décalage = niveau connu - 20 x log10(rms mesuré)
float calculerDecalage(float rms, float niveauConnuDb) {
  if (rms < 1.0) rms = 1.0;
  return niveauConnuDb - 20.0 * log10(rms);
}

// ÉNERGIE : les décibels ne s'ADDITIONNENT pas ! 60 dB + 60 dB = 63 dB (le double d'énergie = +3 dB).
// Pour faire une moyenne, on repasse par les énergies :  énergie = 10^(dB / 10)
float decibelsVersEnergie(float db) {
  return pow(10.0, db / 10.0);
}
float energieVersDecibels(float energie) {
  if (energie <= 0.0) return DECIBELS_PLANCHER;
  return 10.0 * log10(energie);
}

// NIVEAU ÉQUIVALENT Leq : le niveau constant qui aurait la même énergie sonore que le bruit mesuré.
float niveauMoyenLeq(const float niveaux[], int nombre) {
  if (nombre <= 0) return DECIBELS_PLANCHER;
  float somme = 0.0;
  for (int i = 0; i < nombre; i++) somme = somme + decibelsVersEnergie(niveaux[i]);
  return energieVersDecibels(somme / nombre);
}

const char* nomNiveau(float db) {
  if (db < SEUIL_NORMAL) return "Calme";
  if (db < SEUIL_BRUYANT) return "Normal";
  if (db < SEUIL_TRES_BRUYANT) return "Bruyant";
  if (db < SEUIL_DANGER) return "Tres fort";
  return "DANGER";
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
  snprintf(texte, sizeof(texte), "%d dB %s", (int)(niveauDb + 0.5), nomNiveau(niveauDb));
  ecrireLigne(0, texte);
  snprintf(texte, sizeof(texte), "Leq%d Max%d", (int)(niveauMoyenLeq(niveauxSeconde, nbSecondes) + 0.5), (int)(maxDb + 0.5));
  ecrireLigne(1, texte);
}

void afficherLeds() {
  digitalWrite(PIN_LED_VERTE, niveauDb < SEUIL_TRES_BRUYANT ? HIGH : LOW);
  digitalWrite(PIN_LED_ORANGE, (niveauDb >= SEUIL_TRES_BRUYANT && niveauDb < SEUIL_DANGER) ? HIGH : LOW);
  digitalWrite(PIN_LED_ROUGE, niveauDb >= SEUIL_DANGER ? HIGH : LOW);
}

void remettreMaxAZero() {
  maxDb = DECIBELS_PLANCHER;
  nbSecondes = 0; indexSeconde = 0; energieSeconde = 0.0; nbFenetresSeconde = 0;
  redessiner = true;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_ORANGE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  debutFenetreMs = millis();
  afficherLeds();
  afficherEcran();
  Serial.println("Sonometre pret. Pour calibrer : un son de 60 dB (appli telephone) + appui court sur le bouton.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton : appui COURT = calibration à 60 dB ; appui LONG (1,5 s) = remise à zéro du maximum et du Leq.
  int bouton = digitalRead(PIN_BOUTON);
  if (bouton == LOW && boutonPrecedent == HIGH) { appuiEnCours = true; debutAppuiMs = maintenantMs; }
  if (bouton == HIGH && boutonPrecedent == LOW && appuiEnCours) {
    appuiEnCours = false;
    unsigned long duree = maintenantMs - debutAppuiMs;
    if (duree >= APPUI_LONG_MS) {
      remettreMaxAZero();
      Serial.println("Maximum et Leq remis a zero.");
    } else if (duree >= ANTI_REBOND_MS / 6) {
      decalageDb = calculerDecalage(dernierRms, NIVEAU_CALIBRATION_DB);
      Serial.print("Calibration : decalage = "); Serial.print(decalageDb, 1); Serial.println(" dB");
    }
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE puis 2. ACTION : à chaque tour de loop() on prend UN échantillon (des milliers par seconde !).
  int valeur = analogRead(PIN_MICRO);
  long ecart = valeur - CENTRE_MICRO;
  sommeEcarts = sommeEcarts + ecart;
  sommeCarres = sommeCarres + ecart * ecart;
  nbEchantillons = nbEchantillons + 1;

  // 3. TRAITEMENT : toutes les 100 ms, on calcule la valeur efficace puis le niveau en décibels.
  if (maintenantMs - debutFenetreMs >= DUREE_FENETRE_MS) {
    dernierRms = valeurEfficace(sommeCarres, sommeEcarts, nbEchantillons);
    niveauDb = rmsVersDecibels(dernierRms, decalageDb);
    if (niveauDb > maxDb) maxDb = niveauDb;
    nbEchantillons = 0; sommeEcarts = 0; sommeCarres = 0;
    debutFenetreMs = maintenantMs;

    // Toutes les 10 fenêtres (1 seconde), on range le niveau moyen de la seconde pour calculer le Leq sur 60 s.
    energieSeconde = energieSeconde + decibelsVersEnergie(niveauDb);
    nbFenetresSeconde = nbFenetresSeconde + 1;
    if (nbFenetresSeconde >= NB_FENETRES_PAR_SECONDE) {
      niveauxSeconde[indexSeconde] = energieVersDecibels(energieSeconde / nbFenetresSeconde);
      indexSeconde = (indexSeconde + 1) % NB_SECONDES_LEQ;
      if (nbSecondes < NB_SECONDES_LEQ) nbSecondes = nbSecondes + 1;
      energieSeconde = 0.0; nbFenetresSeconde = 0;
    }
    afficherLeds();
  }

  // 4. RÉSULTAT : écran rafraîchi 3 fois par seconde.
  if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    afficherEcran();
    Serial.print((int)(niveauDb + 0.5)); Serial.print(" dB ("); Serial.print(nomNiveau(niveauDb)); Serial.print(") | rms "); Serial.println(dernierRms, 1);
  }
}
