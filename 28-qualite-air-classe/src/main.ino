// ============================================================
//  TP 28 - La Qualité de l'Air de la Classe (feu tricolore)
//  Carte : Arduino Uno
//  Matériel : capteur de gaz MQ-135, 3 LED (verte, orange, rouge) + 3 résistances
//             de 220 ohms, 1 buzzer, 1 bouton, écran LCD I2C
//
//  Principe : dans une classe fermée, 30 élèves rejettent du gaz carbonique (CO2)
//  et la qualité de l'air baisse : fatigue, maux de tête, concentration en chute.
//  Le capteur MQ-135 réagit à ces gaz. Feu VERT : l'air est bon. ORANGE :
//  il va falloir aérer. ROUGE : OUVRE LA FENÊTRE ! L'écran dit aussi depuis
//  combien de temps on n'a pas aéré.
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_CAPTEUR_GAZ = A0;
const int PIN_LED_VERTE = 4;
const int PIN_LED_ORANGE = 5;
const int PIN_LED_ROUGE = 6;
const int PIN_BUZZER = 8;
const int PIN_BOUTON_CALIBRATION = 2;     // INPUT_PULLUP : appuie à l'AIR LIBRE (fenêtre ouverte) pour calibrer

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float RESISTANCE_CHARGE_KOHMS = 10.0;        // résistance de charge du module (souvent 10 kohms)
const unsigned long DUREE_CHAUFFE_MS = 20000;      // le capteur chauffe 20 s (idéalement plus !)
const unsigned long DUREE_CALIBRATION_MS = 5000;   // les 5 dernières secondes mesurent l'air propre
const unsigned long PERIODE_MESURE_MS = 200;
const unsigned long PERIODE_AFFICHAGE_MS = 500;
const unsigned long ANTI_REBOND_MS = 300;
const int NB_LECTURES = 10;
const int BRUT_CAPTEUR_ABSENT = 3;

// Indice de confinement : 0 % = air propre (comme dehors), 100 % = air très chargé.
const float INDICE_ORANGE = 25.0;                  // au-dessus : orange
const float INDICE_ROUGE = 50.0;                   // au-dessus : rouge
const float MARGE_HYSTERESIS = 4.0;                // pour changer de couleur vers le mieux, on gagne 4 points de plus
const unsigned long MINUTES_RECOMMANDEES = 60;     // on conseille d'aérer au moins une fois par heure

const int NIVEAU_VERT = 0;
const int NIVEAU_ORANGE = 1;
const int NIVEAU_ROUGE = 2;

const int ETAT_CHAUFFE = 0;
const int ETAT_MESURE = 1;
const int ETAT_ERREUR = 2;

// ---------- 3. Variables ----------
int etat = ETAT_CHAUFFE;
unsigned long debutEtatMs = 0;
float resistanceAirR0 = 0.0;
float sommeRs = 0.0;
int nbEchantillons = 0;

float indiceConfinement = 0.0;
int niveau = NIVEAU_VERT;
unsigned long dernierRenouvellementMs = 0;   // dernière fois que l'air était bon (feu vert) : "dernière aération"
int bipsRestants = 0;
bool bipActif = false;
unsigned long dernierChangementBipMs = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
unsigned long derniereMesureMs = 0;
unsigned long dernierAffichageMs = 0;
int dernierBrut = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Résistance du capteur (kilo-ohms) : pont diviseur avec la résistance de charge.
//   Rs = RL x (1023 - brut) / brut
float brutVersResistanceKohms(int brut) {
  if (brut <= 0) return -1.0;
  if (brut >= 1023) return 0.0;
  return RESISTANCE_CHARGE_KOHMS * (1023.0 - brut) / brut;
}

// Rapport Rs / R0 : 1 dans l'air propre, plus petit quand il y a du gaz.
float calculerRapport(float rs, float r0) {
  if (r0 <= 0.0 || rs < 0.0) return 1.0;
  return rs / r0;
}

// Indice de confinement en % : (1 - rapport) x 100, coincé entre 0 et 100.
float calculerIndice(float rapport) {
  float indice = (1.0 - rapport) * 100.0;
  if (indice < 0.0) indice = 0.0;
  if (indice > 100.0) indice = 100.0;
  return indice;
}

// Couleur du feu. Avec HYSTÉRÉSIS : pour redescendre d'une couleur, l'indice doit baisser de 4 points de plus,
// sinon le feu clignoterait quand l'indice hésite autour d'un seuil.
int calculerNiveau(float indice, int niveauPrecedent) {
  float seuilRouge = INDICE_ROUGE;
  float seuilOrange = INDICE_ORANGE;
  if (niveauPrecedent == NIVEAU_ROUGE) seuilRouge = INDICE_ROUGE - MARGE_HYSTERESIS;
  if (niveauPrecedent >= NIVEAU_ORANGE) seuilOrange = INDICE_ORANGE - MARGE_HYSTERESIS;
  if (indice >= seuilRouge) return NIVEAU_ROUGE;
  if (indice >= seuilOrange) return NIVEAU_ORANGE;
  return NIVEAU_VERT;
}

const char* nomNiveau(int n) {
  if (n == NIVEAU_VERT) return "OK";
  if (n == NIVEAU_ORANGE) return "MOYEN";
  return "MAUVAIS";
}

// Minutes écoulées depuis la dernière aération.
unsigned long minutesDepuis(unsigned long instantMs, unsigned long maintenantMs) {
  return (maintenantMs - instantMs) / 60000UL;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lireBrutMoyenne() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_CAPTEUR_GAZ);
  return somme / NB_LECTURES;
}

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherLeds(unsigned long maintenantMs) {
  bool clignote = ((maintenantMs / 500) % 2) == 0;
  bool vert = false, orange = false, rouge = false;
  if (etat == ETAT_CHAUFFE) vert = clignote;                 // pendant la chauffe : la verte clignote
  else if (etat == ETAT_ERREUR) { vert = clignote; orange = clignote; rouge = clignote; }
  else if (niveau == NIVEAU_VERT) vert = true;
  else if (niveau == NIVEAU_ORANGE) orange = true;
  else rouge = true;
  digitalWrite(PIN_LED_VERTE, vert ? HIGH : LOW);
  digitalWrite(PIN_LED_ORANGE, orange ? HIGH : LOW);
  digitalWrite(PIN_LED_ROUGE, rouge ? HIGH : LOW);
}

void afficherEcran(unsigned long maintenantMs) {
  char texte[24];
  if (etat == ETAT_CHAUFFE) {
    ecrireLigne(0, "Chauffe capteur");
    snprintf(texte, sizeof(texte), "Patiente %lu s", (DUREE_CHAUFFE_MS - (maintenantMs - debutEtatMs)) / 1000 + 1);
    ecrireLigne(1, texte);
  } else if (etat == ETAT_ERREUR) {
    ecrireLigne(0, "ERREUR capteur");
    ecrireLigne(1, "Verifie le cable");
  } else {
    snprintf(texte, sizeof(texte), "Air %3d%% %s", (int)(indiceConfinement + 0.5), nomNiveau(niveau));
    ecrireLigne(0, texte);
    if (niveau == NIVEAU_ROUGE) {
      ecrireLigne(1, "OUVRE LA FENETRE");
    } else if (minutesDepuis(dernierRenouvellementMs, maintenantMs) >= MINUTES_RECOMMANDEES && niveau != NIVEAU_VERT) {
      ecrireLigne(1, "Aere maintenant!");
    } else {
      snprintf(texte, sizeof(texte), "Aere il y a %lum", minutesDepuis(dernierRenouvellementMs, maintenantMs));
      ecrireLigne(1, texte);
    }
  }
}

void commencerChauffe(unsigned long maintenantMs) {
  etat = ETAT_CHAUFFE;
  debutEtatMs = maintenantMs;
  sommeRs = 0.0;
  nbEchantillons = 0;
  niveau = NIVEAU_VERT;
  Serial.println("Chauffe du capteur : garde-le a l'air frais (fenetre ouverte).");
}

void lancerBips(unsigned long maintenantMs, int nombre) {
  bipsRestants = nombre;
  bipActif = true;
  dernierChangementBipMs = maintenantMs;
  tone(PIN_BUZZER, 1400);
}

void gererBips(unsigned long maintenantMs) {
  if (bipsRestants <= 0 || maintenantMs - dernierChangementBipMs < 150) return;
  dernierChangementBipMs = maintenantMs;
  if (bipActif) { noTone(PIN_BUZZER); bipActif = false; bipsRestants = bipsRestants - 1; }
  else { tone(PIN_BUZZER, 1400); bipActif = true; }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_ORANGE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BOUTON_CALIBRATION, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  commencerChauffe(millis());
  dernierRenouvellementMs = millis();
}

void loop() {
  unsigned long maintenantMs = millis();
  unsigned long ecouleMs = maintenantMs - debutEtatMs;

  int bouton = digitalRead(PIN_BOUTON_CALIBRATION);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    commencerChauffe(maintenantMs);
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE puis 2. ACTION : une mesure toutes les 200 ms.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    dernierBrut = lireBrutMoyenne();

    if (dernierBrut <= BRUT_CAPTEUR_ABSENT) {
      if (etat != ETAT_ERREUR) Serial.println("ERREUR : capteur MQ-135 introuvable (VCC, GND, A0 ?).");
      etat = ETAT_ERREUR;
    } else if (etat == ETAT_ERREUR) {
      commencerChauffe(maintenantMs);
    } else if (etat == ETAT_CHAUFFE) {
      if (ecouleMs >= DUREE_CHAUFFE_MS - DUREE_CALIBRATION_MS) {      // les 5 dernières secondes : on apprend R0
        float rs = brutVersResistanceKohms(dernierBrut);
        if (rs > 0.0) { sommeRs = sommeRs + rs; nbEchantillons = nbEchantillons + 1; }
      }
      if (ecouleMs >= DUREE_CHAUFFE_MS && nbEchantillons > 0) {
        resistanceAirR0 = sommeRs / nbEchantillons;
        etat = ETAT_MESURE;
        niveau = NIVEAU_VERT;
        dernierRenouvellementMs = maintenantMs;                      // l'air de départ est considéré comme frais
        Serial.print("Pret ! R0 = ");
        Serial.print(resistanceAirR0, 1);
        Serial.println(" kohms (air frais).");
      }
    } else {
      // 3. TRAITEMENT : brut -> Rs -> rapport -> indice -> couleur du feu.
      indiceConfinement = calculerIndice(calculerRapport(brutVersResistanceKohms(dernierBrut), resistanceAirR0));
      int ancienNiveau = niveau;
      niveau = calculerNiveau(indiceConfinement, niveau);
      if (niveau == NIVEAU_VERT) {
        dernierRenouvellementMs = maintenantMs;                      // air bon = "comme si on venait d'aérer"
      }
      // 4. RÉSULTAT : bips quand on passe au rouge, message quand on revient au vert.
      if (niveau == NIVEAU_ROUGE && ancienNiveau != NIVEAU_ROUGE) {
        lancerBips(maintenantMs, 2);
        Serial.println("AIR MAUVAIS : ouvre la fenetre !");
      }
      if (niveau == NIVEAU_VERT && ancienNiveau != NIVEAU_VERT) {
        Serial.println("Air de nouveau bon. Merci d'avoir aere !");
      }
    }
  }

  gererBips(maintenantMs);
  afficherLeds(maintenantMs);
  if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    afficherEcran(maintenantMs);
  }
}
