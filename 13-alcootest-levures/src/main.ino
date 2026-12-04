// ============================================================
//  TP 13 - L'Alcootest à Levures (détecteur de fermentation)
//  Carte : Arduino Uno
//  Matériel : capteur de gaz MQ-135 (CO2, ou MQ-3 pour l'alcool),
//             4 LED + 4 résistances 220 ohms, 1 bouton
//
//  Principe : les levures "mangent" le sucre et rejettent du gaz
//  carbonique (CO2) et de l'alcool : c'est la FERMENTATION.
//    sucre  --(levures)-->  alcool + gaz carbonique (CO2)
//  Le capteur de gaz change de résistance en présence de ces gaz.
//  Plus la barre de 4 LED est remplie, plus la fermentation est active !
//
//  Aucune bibliothèque nécessaire.
// ============================================================

// ---------- 1. Les broches ----------
const int PIN_CAPTEUR_GAZ = A0;
const int PIN_BOUTON_CALIBRATION = 2;     // INPUT_PULLUP : l'autre patte au GND
const int NB_LEDS = 4;
const int PINS_LEDS[NB_LEDS] = {4, 5, 6, 7};   // la "barre" de LED : de la 1re (faible) à la 4e (forte)

// ---------- 2. Les réglages ----------
// Résistance de charge du module capteur (en kilo-ohms). Souvent 10 kohms sur les modules MQ-135 / MQ-3 :
// regarde la valeur marquée sur ton module (ex. "103" = 10 kohms).
const float RESISTANCE_CHARGE_KOHMS = 10.0;

const unsigned long DUREE_CHAUFFE_MS = 30000;      // le capteur doit chauffer 30 s (idéalement beaucoup plus !)
const unsigned long DUREE_CALIBRATION_MS = 5000;   // ... et les 5 dernières secondes servent à mesurer l'air propre
const unsigned long PERIODE_MESURE_MS = 100;
const unsigned long PERIODE_AFFICHAGE_MS = 2000;
const unsigned long ANTI_REBOND_MS = 300;
const int NB_LECTURES = 10;                        // 10 lectures moyennées à chaque mesure

// Seuils du rapport Rs/R0 (1 = air propre ; plus le rapport baisse, plus il y a de gaz)
const float RAPPORT_NIVEAU_1 = 0.85;
const float RAPPORT_NIVEAU_2 = 0.65;
const float RAPPORT_NIVEAU_3 = 0.45;
const float RAPPORT_NIVEAU_4 = 0.25;

const int BRUT_CAPTEUR_ABSENT = 3;                 // valeur quasi nulle : capteur débranché ou non alimenté

// Les états du programme
const int ETAT_CHAUFFE = 0;
const int ETAT_MESURE = 1;
const int ETAT_ERREUR = 2;

// ---------- 3. Variables ----------
int etat = ETAT_CHAUFFE;
unsigned long debutEtatMs = 0;
float resistanceAirR0 = 0.0;           // R0 : résistance du capteur dans l'air propre (kilo-ohms)
float sommeRs = 0.0;
int nbEchantillons = 0;

float rapportActuel = 1.0;
float indiceActuel = 0.0;
float indiceMax = 0.0;
int niveauActuel = 0;
int dernierBrut = 0;

unsigned long derniereMesureMs = 0;
unsigned long dernierAffichageMs = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
bool erreurSignalee = false;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Calcule la résistance Rs du capteur (en kilo-ohms) à partir de la valeur lue (0 à 1023).
// Le capteur et la résistance de charge forment un PONT DIVISEUR de tension :
//      5 V ──[ capteur Rs ]──┬──[ charge RL ]── GND
//                            └── A0
//    Vout = 5 x RL / (Rs + RL)   et   brut = 1023 x Vout / 5
// On retourne la formule pour trouver Rs :   Rs = RL x (1023 - brut) / brut
// Retourne -1 si la lecture est impossible (brut = 0).
float brutVersResistanceKohms(int brut) {
  if (brut <= 0) return -1.0;
  if (brut >= 1023) return 0.0;
  return RESISTANCE_CHARGE_KOHMS * (1023.0 - brut) / brut;
}

// Rapport Rs / R0 : 1,0 dans l'air propre, plus petit en présence de gaz.
float calculerRapport(float rs, float r0) {
  if (r0 <= 0.0 || rs < 0.0) return 1.0;
  return rs / r0;
}

// Niveau de 0 (air propre) à 4 (beaucoup de gaz) = nombre de LED à allumer.
int niveauDepuisRapport(float rapport) {
  if (rapport < RAPPORT_NIVEAU_4) return 4;
  if (rapport < RAPPORT_NIVEAU_3) return 3;
  if (rapport < RAPPORT_NIVEAU_2) return 2;
  if (rapport < RAPPORT_NIVEAU_1) return 1;
  return 0;
}

// "Indice de gaz" en pourcentage : 0 % = air propre, 100 % = capteur saturé.
// C'est un indicateur RELATIF (pas une vraie concentration en ppm).
float indiceGazPourcent(float rapport) {
  float indice = (1.0 - rapport) * 100.0;
  if (indice < 0.0) indice = 0.0;
  if (indice > 100.0) indice = 100.0;
  return indice;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lireBrutMoyenne() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_CAPTEUR_GAZ);
  return somme / NB_LECTURES;
}

void ecrireLeds(bool etats[NB_LEDS]) {
  for (int i = 0; i < NB_LEDS; i++) digitalWrite(PINS_LEDS[i], etats[i] ? HIGH : LOW);
}

// Allume les N premières LED (comme une barre de progression).
void afficherBarre(int nbAllumees) {
  bool etats[NB_LEDS];
  for (int i = 0; i < NB_LEDS; i++) etats[i] = (i < nbAllumees);
  ecrireLeds(etats);
}

// Pendant la chauffe : la 1re LED clignote doucement. En erreur : toutes clignotent.
void afficherAttente(unsigned long maintenantMs, bool toutesLesLeds) {
  bool allumee = ((maintenantMs / 500) % 2) == 0;    // change toutes les 500 ms
  bool etats[NB_LEDS];
  for (int i = 0; i < NB_LEDS; i++) etats[i] = allumee && (toutesLesLeds || i == 0);
  ecrireLeds(etats);
}

void commencerChauffe(unsigned long maintenantMs) {
  etat = ETAT_CHAUFFE;
  debutEtatMs = maintenantMs;
  sommeRs = 0.0;
  nbEchantillons = 0;
  indiceMax = 0.0;
  Serial.println("Chauffe du capteur... garde-le dans l'air propre (loin des levures).");
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  for (int i = 0; i < NB_LEDS; i++) pinMode(PINS_LEDS[i], OUTPUT);
  pinMode(PIN_BOUTON_CALIBRATION, INPUT_PULLUP);
  commencerChauffe(millis());
}

void loop() {
  unsigned long maintenantMs = millis();
  unsigned long ecouleMs = maintenantMs - debutEtatMs;

  // Bouton : recommence la calibration (à faire dans l'air propre).
  int bouton = digitalRead(PIN_BOUTON_CALIBRATION);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    commencerChauffe(maintenantMs);
    erreurSignalee = false;
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE : une mesure tous les 100 ms.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;

    // 2. ACTION : on lit le capteur.
    dernierBrut = lireBrutMoyenne();

    if (dernierBrut <= BRUT_CAPTEUR_ABSENT) {
      // Capteur absent ou mal branché : on le signale une fois.
      if (etat != ETAT_ERREUR && !erreurSignalee) {
        Serial.println("ERREUR : capteur de gaz introuvable. Verifie VCC, GND et A0 !");
        erreurSignalee = true;
      }
      etat = ETAT_ERREUR;
    } else if (etat == ETAT_ERREUR) {
      commencerChauffe(maintenantMs);             // le capteur est revenu : on recommence proprement
      erreurSignalee = false;
    } else if (etat == ETAT_CHAUFFE) {
      // Pendant les 5 dernières secondes de chauffe, on apprend R0 (l'air propre).
      if (ecouleMs >= DUREE_CHAUFFE_MS - DUREE_CALIBRATION_MS) {
        float rs = brutVersResistanceKohms(dernierBrut);
        if (rs > 0.0) {
          sommeRs = sommeRs + rs;
          nbEchantillons = nbEchantillons + 1;
        }
      }
      if (ecouleMs >= DUREE_CHAUFFE_MS && nbEchantillons > 0) {
        resistanceAirR0 = sommeRs / nbEchantillons;
        etat = ETAT_MESURE;
        debutEtatMs = maintenantMs;
        Serial.print("Pret ! R0 (air propre) = ");
        Serial.print(resistanceAirR0, 1);
        Serial.println(" kohms. Approche les levures !");
        Serial.println("temps_s,indice_gaz_pourcent");
      }
    } else {
      // 3. TRAITEMENT : brut -> Rs -> rapport Rs/R0 -> niveau et indice.
      float rs = brutVersResistanceKohms(dernierBrut);
      rapportActuel = calculerRapport(rs, resistanceAirR0);
      niveauActuel = niveauDepuisRapport(rapportActuel);
      indiceActuel = indiceGazPourcent(rapportActuel);
      if (indiceActuel > indiceMax) indiceMax = indiceActuel;
    }
  }

  // 4. RÉSULTAT : les LED.
  if (etat == ETAT_CHAUFFE) {
    afficherAttente(maintenantMs, false);
  } else if (etat == ETAT_ERREUR) {
    afficherAttente(maintenantMs, true);
  } else {
    afficherBarre(niveauActuel);
    // Une ligne toutes les 2 s : tu peux copier-coller dans un tableur pour tracer la courbe !
    if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
      dernierAffichageMs = maintenantMs;
      Serial.print(ecouleMs / 1000);
      Serial.print(",");
      Serial.println(indiceActuel, 0);
    }
  }
}
