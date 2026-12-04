// ============================================================
//  TP 07 - Le Détecteur de Mensonges (détecteur de stress)
//  Carte : Arduino Uno
//  Matériel : 2 électrodes (papier alu ou pinces), 1 résistance
//             de 100 kohms, 3 LED (verte, orange, rouge) + 3 résistances
//             de 220 ohms, 1 buzzer
//
//  Principe : quand on stresse, on transpire un tout petit peu,
//  surtout au bout des doigts. L'eau salée de la sueur conduit
//  mieux l'électricité : la résistance de la peau BAISSE.
//  On mesure cette résistance avec un "pont diviseur de tension".
//
//  ATTENTION : ce n'est PAS un vrai détecteur de mensonges ! Il
//  mesure l'émotion (stress, surprise, chaleur...), pas la vérité.
//
//  Aucune bibliothèque nécessaire.
// ============================================================

// ---------- 1. Les broches ----------
const int PIN_PEAU = A0;           // mesure la tension du pont diviseur
const int PIN_LED_VERTE = 4;       // calme
const int PIN_LED_ORANGE = 5;      // un peu stressé
const int PIN_LED_ROUGE = 6;       // très stressé
const int PIN_BUZZER = 8;

// ---------- 2. Les réglages ----------
// Résistance de référence du pont diviseur, en ohms (100 kohms).
const float RESISTANCE_REFERENCE_OHMS = 100000.0;

// Valeur brute (0 à 1023) hors des limites : pas de doigts ou court-circuit.
const int BRUT_PAS_DE_DOIGTS = 1015;   // proche de 1023 = résistance énorme (rien entre les électrodes)
const int BRUT_COURT_CIRCUIT = 5;      // proche de 0 = électrodes qui se touchent

// Seuils de stress : rapport entre la conductance actuelle et la conductance "calme".
const float RAPPORT_STRESS_MOYEN = 1.15;   // +15 % : un peu stressé
const float RAPPORT_STRESS_FORT = 1.40;    // +40 % : très stressé

const unsigned long DUREE_CALIBRATION_MS = 5000;   // 5 s pour mesurer l'état "calme"
const unsigned long PERIODE_MESURE_MS = 100;       // 10 mesures par seconde
const unsigned long PERIODE_AFFICHAGE_MS = 500;
const int NB_VALEURS_LISSAGE = 10;                 // moyenne des 10 dernières mesures (1 seconde)
const int FREQUENCE_BUZZER_HZ = 1000;

// Les niveaux de stress
const int NIVEAU_PAS_DE_DOIGTS = 0;
const int NIVEAU_CALME = 1;
const int NIVEAU_MOYEN = 2;
const int NIVEAU_FORT = 3;

// ---------- 3. Variables ----------
float mesuresLissage[NB_VALEURS_LISSAGE];   // les 10 dernières conductances
int nbMesuresLissage = 0;
int prochaineCase = 0;

bool calibrationFinie = false;
unsigned long debutCalibrationMs = 0;
float sommeCalibration = 0.0;
int nbMesuresCalibration = 0;
float conductanceCalme = 0.0;               // conductance "de repos" en microsiemens

unsigned long derniereMesureMs = 0;
unsigned long dernierAffichageMs = 0;
int niveauStress = NIVEAU_PAS_DE_DOIGTS;
int dernierBrut = 0;
float derniereConductance = 0.0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// PONT DIVISEUR DE TENSION
//    5 V ──[ R référence ]──┬──[ PEAU ]── GND
//                           └── A0 (on mesure ici)
// La tension mesurée est : Vmesurée = 5 V x Rpeau / (Rréf + Rpeau)
// analogRead() transforme 0-5 V en 0-1023, donc brut = 1023 x Rpeau / (Rréf + Rpeau).
// On "retourne" la formule pour retrouver Rpeau :
//    Rpeau = Rréf x brut / (1023 - brut)
float brutVersResistanceOhms(int brut) {
  if (brut >= 1023) return 1000000000.0;   // quasi infini
  return RESISTANCE_REFERENCE_OHMS * brut / (1023.0 - brut);
}

// La CONDUCTANCE est l'inverse de la résistance : G = 1 / R.
// Elle s'exprime en siemens ; on utilise le microsiemens (µS) = 0,000001 S.
// Plus on transpire, plus la conductance MONTE (c'est plus facile à lire que la résistance qui baisse).
float resistanceVersConductanceMicroSiemens(float resistanceOhms) {
  if (resistanceOhms <= 0.0) return 0.0;
  return 1000000.0 / resistanceOhms;
}

bool doigtsPresents(int brut) {
  return brut < BRUT_PAS_DE_DOIGTS && brut > BRUT_COURT_CIRCUIT;
}

// Compare la conductance actuelle à celle de référence.
int calculerNiveau(float conductance, float conductanceReference) {
  if (conductanceReference <= 0.0) return NIVEAU_PAS_DE_DOIGTS;
  float rapport = conductance / conductanceReference;     // 1,0 = identique ; 1,5 = +50 %
  if (rapport >= RAPPORT_STRESS_FORT) return NIVEAU_FORT;
  if (rapport >= RAPPORT_STRESS_MOYEN) return NIVEAU_MOYEN;
  return NIVEAU_CALME;
}

// Ajoute une mesure dans la mémoire (qui garde les 10 dernières) et renvoie la moyenne.
float ajouterEtLisser(float valeur) {
  mesuresLissage[prochaineCase] = valeur;
  prochaineCase = (prochaineCase + 1) % NB_VALEURS_LISSAGE;
  if (nbMesuresLissage < NB_VALEURS_LISSAGE) nbMesuresLissage = nbMesuresLissage + 1;
  float somme = 0.0;
  for (int i = 0; i < nbMesuresLissage; i++) somme = somme + mesuresLissage[i];
  return somme / nbMesuresLissage;
}

// Le buzzer bipe (150 ms son / 150 ms silence) seulement en cas de stress fort.
bool buzzerDoitSonner(int niveau, unsigned long maintenantMs) {
  if (niveau != NIVEAU_FORT) return false;
  return (maintenantMs / 150) % 2 == 0;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lireBrutMoyenne() {
  long somme = 0;
  for (int i = 0; i < 5; i++) somme = somme + analogRead(PIN_PEAU);
  return somme / 5;
}

void afficherLed(int niveau) {
  digitalWrite(PIN_LED_VERTE, niveau == NIVEAU_CALME ? HIGH : LOW);
  digitalWrite(PIN_LED_ORANGE, niveau == NIVEAU_MOYEN ? HIGH : LOW);
  digitalWrite(PIN_LED_ROUGE, niveau == NIVEAU_FORT ? HIGH : LOW);
}

void gererBuzzer(unsigned long maintenantMs) {
  if (buzzerDoitSonner(niveauStress, maintenantMs)) {
    tone(PIN_BUZZER, FREQUENCE_BUZZER_HZ);
  } else {
    noTone(PIN_BUZZER);
  }
}

void recommencerCalibration(unsigned long maintenantMs) {
  calibrationFinie = false;
  debutCalibrationMs = maintenantMs;
  sommeCalibration = 0.0;
  nbMesuresCalibration = 0;
  nbMesuresLissage = 0;
  prochaineCase = 0;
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
  recommencerCalibration(millis());
  Serial.println("Pose deux doigts sur les electrodes et reste detendu 5 secondes...");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE : une mesure toutes les 100 ms.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;

    // 2. ACTION : on lit la tension du pont diviseur.
    dernierBrut = lireBrutMoyenne();

    if (!doigtsPresents(dernierBrut)) {
      // Pas de doigts : on remet tout à zéro et on attend.
      niveauStress = NIVEAU_PAS_DE_DOIGTS;
      if (!calibrationFinie) recommencerCalibration(maintenantMs);
      nbMesuresLissage = 0;
      prochaineCase = 0;
    } else {
      // 3. TRAITEMENT : brut -> résistance -> conductance -> moyenne des 10 dernières.
      float resistance = brutVersResistanceOhms(dernierBrut);
      float conductance = resistanceVersConductanceMicroSiemens(resistance);
      derniereConductance = ajouterEtLisser(conductance);

      if (!calibrationFinie) {
        // Pendant 5 s, on apprend l'état "calme" de la personne.
        sommeCalibration = sommeCalibration + conductance;
        nbMesuresCalibration = nbMesuresCalibration + 1;
        if (maintenantMs - debutCalibrationMs >= DUREE_CALIBRATION_MS) {
          conductanceCalme = sommeCalibration / nbMesuresCalibration;
          calibrationFinie = true;
          Serial.print("Calibration finie. Conductance calme : ");
          Serial.print(conductanceCalme, 2);
          Serial.println(" uS");
        }
        niveauStress = NIVEAU_PAS_DE_DOIGTS;   // pas de verdict pendant la calibration
      } else {
        niveauStress = calculerNiveau(derniereConductance, conductanceCalme);
      }
    }

    // 4. RÉSULTAT : LED.
    afficherLed(niveauStress);
  }

  gererBuzzer(maintenantMs);

  // Affichage dans le Moniteur Série.
  if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    if (!doigtsPresents(dernierBrut)) {
      Serial.println("Pas de doigts sur les electrodes");
    } else if (!calibrationFinie) {
      Serial.println("Calibration en cours... reste calme");
    } else {
      Serial.print("Brut : ");
      Serial.print(dernierBrut);
      Serial.print(" | Peau : ");
      Serial.print(brutVersResistanceOhms(dernierBrut) / 1000.0, 0);
      Serial.print(" kohms | Conductance : ");
      Serial.print(derniereConductance, 2);
      Serial.print(" uS | Niveau : ");
      Serial.println(niveauStress);
    }
  }
}
