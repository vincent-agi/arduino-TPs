// ============================================================
//  TP 16 - Le Testeur de Crème Solaire UV
//  Carte : Arduino Uno (ou MKR WiFi 1010 : voir TENSION_REFERENCE_V)
//  Matériel : capteur UV GUVA-S12SD, 2 LED (verte, rouge) + 2 résistances
//             de 220 ohms, 1 bouton, écran LCD 16x2 I2C
//
//  Principe : le capteur GUVA-S12SD détecte les rayons ULTRAVIOLETS (UV),
//  invisibles, responsables des coups de soleil. Il donne une tension :
//  chaque 0,1 V = 1 point d'INDICE UV. On mesure d'abord les UV SANS
//  protection, puis à travers un film plastique enduit de crème solaire :
//  le rapport entre les deux est le facteur de protection (SPF).
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_CAPTEUR_UV = A0;
const int PIN_LED_VERTE = 4;        // faible danger
const int PIN_LED_ROUGE = 5;        // protège-toi !
const int PIN_BOUTON = 2;           // INPUT_PULLUP : l'autre patte au GND

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float TENSION_REFERENCE_V = 5.0;      // 5 V sur Uno ; mets 3.3 sur MKR WiFi 1010
const float RESOLUTION_ANALOGIQUE = 1023.0; // analogRead donne un nombre de 0 à 1023
const float VOLTS_PAR_INDICE_UV = 0.1;      // selon le constructeur : 0,1 V = indice UV 1
const float INDICE_PROTECTION = 3.0;        // à partir de l'indice 3, il faut se protéger
const float INDICE_MIN_REFERENCE = 1.0;     // pas assez d'UV pour comparer en dessous
const float SPF_MAX = 99.0;
const int NB_LECTURES = 20;                 // moyenne de 20 lectures
const unsigned long PERIODE_MESURE_MS = 250;
const unsigned long ANTI_REBOND_MS = 300;
const unsigned long DUREE_MESSAGE_MS = 2000;

// Les états du testeur
const int ETAT_INDICE = 0;          // on mesure l'indice UV en direct
const int ETAT_CREME = 1;           // on mesure à travers la crème solaire
const int ETAT_PAS_ASSEZ_UV = 2;    // message : pas assez d'UV pour tester

// ---------- 3. Variables ----------
int etat = ETAT_INDICE;
float indiceUv = 0.0;               // indice UV actuel
float indiceReference = 0.0;        // indice UV SANS crème (mémorisé)
unsigned long derniereMesureMs = 0;
unsigned long debutMessageMs = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Valeur brute (0-1023) -> tension en volts.  C'est un produit en croix :
//    tension = brut x tensionRéférence / 1023
float brutVersTension(float brut) {
  return brut * TENSION_REFERENCE_V / RESOLUTION_ANALOGIQUE;
}

// Tension -> indice UV :  indice = tension / 0,1 V
float tensionVersIndiceUv(float tensionVolts) {
  float indice = tensionVolts / VOLTS_PAR_INDICE_UV;
  if (indice < 0.0) indice = 0.0;
  return indice;
}

// Niveau de risque (norme de l'OMS) : 0 faible, 1 modéré, 2 élevé, 3 très élevé, 4 extrême.
int niveauRisque(float indice) {
  if (indice < 3.0) return 0;
  if (indice < 6.0) return 1;
  if (indice < 8.0) return 2;
  if (indice < 11.0) return 3;
  return 4;
}

const char* nomRisque(int niveau) {
  if (niveau == 0) return "Faible";
  if (niveau == 1) return "Modere";
  if (niveau == 2) return "Eleve";
  if (niveau == 3) return "T.eleve";      // très élevé, abrégé pour tenir sur l'écran
  return "Extreme";
}

// Temps (en minutes) avant un coup de soleil pour une peau claire SANS protection.
// Règle approchée : environ 167 minutes divisées par l'indice UV.
// Indice 8 -> 167 / 8 = 21 minutes. Ça passe vite !
int minutesAvantCoupDeSoleil(float indice) {
  if (indice < 0.5) return 999;           // quasiment pas d'UV
  float minutes = 167.0 / indice;
  if (minutes > 999.0) minutes = 999.0;
  return (int)minutes;
}

// SPF (facteur de protection solaire) mesuré = UV sans crème / UV avec crème.
// Exemple : 8 sans crème, 0,4 avec crème -> SPF = 20 : la crème laisse passer 1/20 des UV.
float calculerSpf(float indiceSansCreme, float indiceAvecCreme) {
  if (indiceSansCreme <= 0.0) return 1.0;
  if (indiceAvecCreme <= 0.05) return SPF_MAX;     // quasi aucun UV passe : on plafonne
  float spf = indiceSansCreme / indiceAvecCreme;
  if (spf < 1.0) spf = 1.0;
  if (spf > SPF_MAX) spf = SPF_MAX;
  return spf;
}

// Pourcentage d'UV bloqués par la crème :  (1 - 1/SPF) x 100.  SPF 30 -> 96,7 %.
float pourcentageBloque(float spf) {
  if (spf < 1.0) return 0.0;
  return (1.0 - 1.0 / spf) * 100.0;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

float lireIndiceUv() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_CAPTEUR_UV);
  float brutMoyen = (float)somme / NB_LECTURES;
  return tensionVersIndiceUv(brutVersTension(brutMoyen));
}

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEcran() {
  char texte[24];
  int dixiemes = (int)(indiceUv * 10 + 0.5);               // 7,5 -> 75 -> "7.5"
  if (etat == ETAT_PAS_ASSEZ_UV) {
    ecrireLigne(0, "Pas assez d'UV");
    ecrireLigne(1, "Sors au soleil !");
  } else if (etat == ETAT_INDICE) {
    snprintf(texte, sizeof(texte), "Indice UV: %d.%d", dixiemes / 10, dixiemes % 10);
    ecrireLigne(0, texte);
    int minutes = minutesAvantCoupDeSoleil(indiceUv);
    if (minutes >= 999) {
      snprintf(texte, sizeof(texte), "%s", nomRisque(niveauRisque(indiceUv)));
    } else {
      snprintf(texte, sizeof(texte), "%s ~%d min", nomRisque(niveauRisque(indiceUv)), minutes);
    }
    ecrireLigne(1, texte);
  } else {
    float spf = calculerSpf(indiceReference, indiceUv);
    int spfEntier = (int)(spf + 0.5);
    int bloque = (int)(pourcentageBloque(spf) + 0.5);
    snprintf(texte, sizeof(texte), "Creme: SPF %d", spfEntier);
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "UV bloques %d%%", bloque);
    ecrireLigne(1, texte);
  }
}

void afficherLeds() {
  // La LED indique si l'exposition ACTUELLE est dangereuse (avec ou sans crème).
  bool danger = (indiceUv >= INDICE_PROTECTION);
  digitalWrite(PIN_LED_ROUGE, danger ? HIGH : LOW);
  digitalWrite(PIN_LED_VERTE, danger ? LOW : HIGH);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_BOUTON, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  indiceUv = lireIndiceUv();
  afficherLeds();
  afficherEcran();
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton : appuyé = LOW.
  int bouton = digitalRead(PIN_BOUTON);
  bool appui = (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS);
  if (appui) dernierAppuiMs = maintenantMs;
  boutonPrecedent = bouton;

  if (appui) {
    if (etat == ETAT_INDICE) {
      // On mémorise l'indice SANS crème, à condition qu'il y ait assez d'UV.
      if (indiceUv >= INDICE_MIN_REFERENCE) {
        indiceReference = indiceUv;
        etat = ETAT_CREME;
        Serial.print("Reference sans creme : indice ");
        Serial.println(indiceReference, 1);
        Serial.println("Place maintenant le film avec la creme devant le capteur.");
      } else {
        etat = ETAT_PAS_ASSEZ_UV;
        debutMessageMs = maintenantMs;
      }
    } else {
      etat = ETAT_INDICE;                // on revient à la mesure directe
    }
    afficherEcran();
  }

  if (etat == ETAT_PAS_ASSEZ_UV && maintenantMs - debutMessageMs >= DUREE_MESSAGE_MS) {
    etat = ETAT_INDICE;
  }

  // 1. ATTENTE : une mesure toutes les 250 ms.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    // 2. ACTION + 3. TRAITEMENT
    indiceUv = lireIndiceUv();
    // 4. RÉSULTAT
    afficherLeds();
    afficherEcran();
    if (etat == ETAT_CREME) {
      Serial.print("Indice avec creme : ");
      Serial.print(indiceUv, 2);
      Serial.print(" -> SPF mesure ~ ");
      Serial.println(calculerSpf(indiceReference, indiceUv), 1);
    } else {
      Serial.print("Indice UV : ");
      Serial.println(indiceUv, 1);
    }
  }
}
