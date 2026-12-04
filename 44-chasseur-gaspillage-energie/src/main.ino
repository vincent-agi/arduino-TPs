// ============================================================
//  TP 44 - Le Chasseur de Gaspillage d'Énergie
//  Carte : Arduino Uno
//  Matériel : détecteur de mouvement PIR (HC-SR501), photorésistance (LDR) + résistance de
//             10 kohms, 2 LED (verte, rouge) + 2 résistances de 220 ohms, 1 buzzer,
//             1 bouton, écran LCD I2C
//
//  Principe : une salle vide avec la lumière allumée, c'est de l'électricité GASPILLÉE !
//  Le capteur de mouvement (PIR) sent si quelqu'un est là, la photorésistance voit si la
//  lumière est allumée. S'il n'y a personne depuis 5 minutes mais que la lumière brille,
//  l'Arduino chronomètre le gaspillage, calcule les kilowattheures, les euros et le CO2
//  perdus, et rappelle d'éteindre !
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_PIR = 2;               // HIGH quand un mouvement est détecté
const int PIN_LUMIERE = A0;          // photorésistance : plus de lumière = valeur plus HAUTE
const int PIN_LED_VERTE = 4;         // tout va bien
const int PIN_LED_ROUGE = 5;         // gaspillage en cours !
const int PIN_BUZZER = 8;
const int PIN_BOUTON_RAZ = 3;        // remet les compteurs à zéro (INPUT_PULLUP)

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
// FACTEUR_TEMPS : pour la démonstration en classe, on peut ACCÉLÉRER le temps !
//   1 = temps réel     60 = 1 seconde de classe compte pour 1 minute
const unsigned long FACTEUR_TEMPS = 1;

const int SEUIL_LUMIERE_ALLUMEE = 550;            // au-dessus : la lumière est allumée (À RÉGLER selon la salle)
const int MARGE_HYSTERESIS = 60;                  // pour passer à "éteinte", on descend 60 plus bas
const unsigned long DELAI_CLASSE_VIDE_MS = 300000UL;   // 5 minutes sans mouvement : la classe est considérée vide
const unsigned long CHAUFFE_PIR_MS = 30000UL;     // le PIR a besoin de ~ 30 s pour se stabiliser au démarrage
const unsigned long RAPPEL_MS = 60000UL;          // un rappel sonore toutes les 60 s de gaspillage
const unsigned long PERIODE_MESURE_MS = 200;
const unsigned long ALTERNANCE_MS = 3000;
const unsigned long ANTI_REBOND_MS = 300;
const int NB_LECTURES = 8;

const float PUISSANCE_LUMIERES_W = 144.0;         // 4 tubes de 36 W (À ADAPTER à ta salle !)
const float PRIX_KWH_EUROS = 0.20;                // prix moyen du kilowattheure
const float CO2_G_PAR_KWH = 60.0;                 // en France : ~ 60 g de CO2 par kWh produit

// ---------- 3. Variables ----------
bool lumiereAllumee = false;
bool classeVide = false;
unsigned long derniereDetectionMs = 0;
unsigned long debutMs = 0;
unsigned long derniereMesureMs = 0;
double gaspillageMinutes = 0.0;          // minutes "virtuelles" gaspillées (lumière allumée ET classe vide)
unsigned long dernierRappelMs = 0;
int bipsRestants = 0;
bool bipActif = false;
unsigned long dernierChangementBipMs = 0;
unsigned long dernierChangementMs = 0;
int page = 0;
int valeurLumiere = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// ÉNERGIE (en kilowattheures, kWh) = puissance (en kilowatts) x durée (en heures)
//     E = P x t        144 W pendant 1 h = 0,144 kW x 1 h = 0,144 kWh
float energieKwh(float puissanceW, double minutes) {
  return puissanceW / 1000.0 * (minutes / 60.0);
}

// COÛT en euros = énergie x prix du kWh
float coutEuros(float kwh, float prixKwh) {
  return kwh * prixKwh;
}

// CO2 rejeté (en grammes) = énergie x quantité de CO2 par kWh
float co2Grammes(float kwh, float gParKwh) {
  return kwh * gParKwh;
}

// Minutes virtuelles écoulées pendant "dureeMs" millisecondes réelles (avec l'accélération de la démo).
double minutesVirtuelles(unsigned long dureeMs) {
  return (double)dureeMs * FACTEUR_TEMPS / 60000.0;
}

// La lumière est-elle allumée ? (avec hystérésis, pour éviter les clignotements autour du seuil)
bool lumiereEstAllumee(int valeur, bool etaitAllumee) {
  if (etaitAllumee) return valeur > SEUIL_LUMIERE_ALLUMEE - MARGE_HYSTERESIS;
  return valeur > SEUIL_LUMIERE_ALLUMEE;
}

// La classe est vide si aucun mouvement depuis plus de 5 minutes.
// (Avec FACTEUR_TEMPS = 60, 5 minutes "virtuelles" ne durent que 5 secondes réelles.)
bool classeEstVide(unsigned long maintenantMs, unsigned long derniereDetection) {
  return (maintenantMs - derniereDetection) * FACTEUR_TEMPS >= DELAI_CLASSE_VIDE_MS;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lireLumiere() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_LUMIERE);
  return somme / NB_LECTURES;
}

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEcran(unsigned long maintenantMs) {
  char texte[24];
  float kwh = energieKwh(PUISSANCE_LUMIERES_W, gaspillageMinutes);
  if (maintenantMs - debutMs < CHAUFFE_PIR_MS) {
    ecrireLigne(0, "Chauffe du PIR");
    snprintf(texte, sizeof(texte), "Patiente %lu s", (CHAUFFE_PIR_MS - (maintenantMs - debutMs)) / 1000 + 1);
    ecrireLigne(1, texte);
    return;
  }
  if (page == 0) {
    ecrireLigne(0, lumiereAllumee ? "Lumiere: allumee" : "Lumiere: eteinte");
    ecrireLigne(1, classeVide ? "Classe: vide" : "Classe: occupee");
  } else if (page == 1) {
    snprintf(texte, sizeof(texte), "Gaspi: %lu min", (unsigned long)gaspillageMinutes);
    ecrireLigne(0, texte);
    int cwh = (int)(kwh * 100 + 0.5);                       // centièmes de kWh
    snprintf(texte, sizeof(texte), "%d.%02d kWh", cwh / 100, cwh % 100);
    ecrireLigne(1, texte);
  } else {
    int centimes = (int)(coutEuros(kwh, PRIX_KWH_EUROS) * 100 + 0.5);
    snprintf(texte, sizeof(texte), "Cout: %d.%02d EUR", centimes / 100, centimes % 100);
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "CO2: %d g", (int)(co2Grammes(kwh, CO2_G_PAR_KWH) + 0.5));
    ecrireLigne(1, texte);
  }
}

void lancerBips(unsigned long maintenantMs, int nombre) {
  bipsRestants = nombre; bipActif = true; dernierChangementBipMs = maintenantMs; tone(PIN_BUZZER, 1500);
}

void gererBips(unsigned long maintenantMs) {
  if (bipsRestants <= 0 || maintenantMs - dernierChangementBipMs < 200) return;
  dernierChangementBipMs = maintenantMs;
  if (bipActif) { noTone(PIN_BUZZER); bipActif = false; bipsRestants = bipsRestants - 1; }
  else { tone(PIN_BUZZER, 1500); bipActif = true; }
}

void remettreAZero(unsigned long maintenantMs) {
  gaspillageMinutes = 0.0;
  dernierRappelMs = maintenantMs;
  redessiner = true;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BOUTON_RAZ, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  debutMs = millis();
  derniereDetectionMs = debutMs;                 // au démarrage, on suppose qu'il y a quelqu'un
  derniereMesureMs = debutMs;
  dernierRappelMs = debutMs;
  Serial.println("Chasseur de gaspillage pret. Le PIR chauffe 30 s...");
}

void loop() {
  unsigned long maintenantMs = millis();
  bool chauffe = (maintenantMs - debutMs) < CHAUFFE_PIR_MS;

  int bouton = digitalRead(PIN_BOUTON_RAZ);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    remettreAZero(maintenantMs);
    Serial.println("Compteurs remis a zero.");
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE puis 2. ACTION : le PIR signale-t-il un mouvement ? (on ignore les 30 premières secondes)
  if (!chauffe && digitalRead(PIN_PIR) == HIGH) derniereDetectionMs = maintenantMs;

  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    unsigned long dureeMs = maintenantMs - derniereMesureMs;
    derniereMesureMs = maintenantMs;

    // 3. TRAITEMENT : lumière ? classe vide ? alors on gaspille !
    valeurLumiere = lireLumiere();
    lumiereAllumee = lumiereEstAllumee(valeurLumiere, lumiereAllumee);
    bool videAvant = classeVide;
    classeVide = !chauffe && classeEstVide(maintenantMs, derniereDetectionMs);
    bool gaspillage = lumiereAllumee && classeVide;

    if (gaspillage) {
      gaspillageMinutes = gaspillageMinutes + minutesVirtuelles(dureeMs);
      // 4. RÉSULTAT : un rappel sonore toutes les 60 secondes de gaspillage.
      if ((maintenantMs - dernierRappelMs) * FACTEUR_TEMPS >= RAPPEL_MS) {
        dernierRappelMs = maintenantMs;
        lancerBips(maintenantMs, 2);
        Serial.println("La classe est vide et la lumiere est allumee : eteins la lumiere !");
      }
    } else {
      dernierRappelMs = maintenantMs;              // le compte à rebours du rappel repart quand on ne gaspille pas
    }
    if (classeVide != videAvant) Serial.println(classeVide ? "Classe vide (aucun mouvement depuis 5 min)." : "Quelqu'un est revenu.");
    redessiner = true;
  }

  // LED : rouge qui clignote en cas de gaspillage, sinon verte.
  bool gaspillageEnCours = lumiereAllumee && classeVide;
  bool clignote = ((maintenantMs / 400) % 2) == 0;
  digitalWrite(PIN_LED_ROUGE, (gaspillageEnCours && clignote) ? HIGH : LOW);
  digitalWrite(PIN_LED_VERTE, gaspillageEnCours ? LOW : HIGH);

  gererBips(maintenantMs);
  if (maintenantMs - dernierChangementMs >= ALTERNANCE_MS) {
    dernierChangementMs = maintenantMs;
    page = (page + 1) % 3;
    redessiner = true;
  }
  if (redessiner) {
    redessiner = false;
    afficherEcran(maintenantMs);
  }
}
