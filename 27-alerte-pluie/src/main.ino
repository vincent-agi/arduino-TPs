// ============================================================
//  TP 27 - L'Alerte "Rentre le linge !"
//  Carte : Arduino Uno
//  Matériel : capteur de pluie (plaque à gouttes + module comparateur),
//             1 LED verte + 1 LED rouge + 2 résistances 220 ohms, 1 buzzer
//
//  Principe : la plaque du capteur est couverte de pistes métalliques. L'eau
//  de pluie relie les pistes entre elles : la résistance baisse, la valeur
//  mesurée DIMINUE. Dès que la pluie commence, l'Arduino sonne l'alerte
//  (pense à rentrer le linge !), puis chronomètre la durée de la pluie.
//
//  Aucune bibliothèque nécessaire.
// ============================================================

// ---------- 1. Les broches ----------
const int PIN_CAPTEUR_PLUIE = A0;      // sortie analogique du module
const int PIN_LED_VERTE = 4;           // sec
const int PIN_LED_ROUGE = 5;           // pluie
const int PIN_BUZZER = 8;

// ---------- 2. Les réglages ----------
// Plaque sèche : valeur proche de 1023. Plus il y a d'eau, plus la valeur est BASSE.
const int SEUIL_HUMIDE = 800;          // en dessous : quelques gouttes
const int SEUIL_PLUIE = 500;           // en dessous : il pleut vraiment
const int MARGE_HYSTERESIS = 40;       // pour revenir en arrière, il faut dépasser le seuil de 40 de plus

const unsigned long PERIODE_LECTURE_MS = 100;
const unsigned long CONFIRMATION_PLUIE_MS = 1000;   // il faut 1 s d'eau continue pour croire que la pluie commence
const unsigned long CONFIRMATION_SEC_MS = 10000;    // et 10 s de sec pour croire qu'elle est finie (les gouttes s'évaporent doucement)
const unsigned long DUREE_ALERTE_MS = 10000;        // la LED rouge clignote pendant 10 s au début
const unsigned long DUREE_BIP_MS = 120;
const int NB_BIPS = 3;
const int FREQUENCE_BIP_HZ = 1500;
const int NB_LECTURES = 8;

// Les 3 états du ciel
const int ETAT_SEC = 0;
const int ETAT_HUMIDE = 1;
const int ETAT_PLUIE = 2;

// ---------- 3. Variables ----------
int etat = ETAT_SEC;
int etatCandidat = ETAT_SEC;
unsigned long debutCandidatMs = 0;
unsigned long derniereLectureMs = 0;
int valeurCapteur = 1023;

unsigned long debutPluieMs = 0;
unsigned long dureeDernierePluieMs = 0;
int nbPluies = 0;

unsigned long debutAlerteMs = 0;
bool alerteEnCours = false;
int bipsRestants = 0;
unsigned long dernierChangementBipMs = 0;
bool bipActif = false;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Quel est l'état du capteur d'après la valeur mesurée ?
// HYSTÉRÉSIS : pour QUITTER un état, il faut dépasser le seuil de 40 de plus,
// sinon la valeur qui hésite autour du seuil ferait "clignoter" l'état.
int calculerEtat(int valeur, int etatPrecedent) {
  int seuilPluie = SEUIL_PLUIE;
  int seuilHumide = SEUIL_HUMIDE;
  if (etatPrecedent == ETAT_PLUIE) seuilPluie = SEUIL_PLUIE + MARGE_HYSTERESIS;
  if (etatPrecedent >= ETAT_HUMIDE) seuilHumide = SEUIL_HUMIDE + MARGE_HYSTERESIS;
  if (valeur < seuilPluie) return ETAT_PLUIE;
  if (valeur < seuilHumide) return ETAT_HUMIDE;
  return ETAT_SEC;
}

// Un état est "plus mouillé" qu'un autre si son numéro est plus grand.
bool estPlusMouille(int etatA, int etatB) {
  return etatA > etatB;
}

// Durée de confirmation : pour DÉCLARER la pluie il faut peu de temps (1 s),
// pour déclarer la FIN de la pluie il faut beaucoup (10 s).
unsigned long delaiDeConfirmation(int etatActuel, int candidat) {
  if (estPlusMouille(candidat, etatActuel)) return CONFIRMATION_PLUIE_MS;
  return CONFIRMATION_SEC_MS;
}

// Durée en minutes et secondes, pour l'affichage.
int minutesDe(unsigned long dureeMs) { return (int)(dureeMs / 60000UL); }
int secondesDe(unsigned long dureeMs) { return (int)((dureeMs / 1000UL) % 60UL); }

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lireCapteur() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_CAPTEUR_PLUIE);
  return somme / NB_LECTURES;
}

// Lance 3 bips sans bloquer le programme.
void declencherAlerte(unsigned long maintenantMs) {
  alerteEnCours = true;
  debutAlerteMs = maintenantMs;
  bipsRestants = NB_BIPS;
  bipActif = true;
  dernierChangementBipMs = maintenantMs;
  tone(PIN_BUZZER, FREQUENCE_BIP_HZ);
}

void gererBips(unsigned long maintenantMs) {
  if (bipsRestants <= 0) return;
  if (maintenantMs - dernierChangementBipMs < DUREE_BIP_MS) return;
  dernierChangementBipMs = maintenantMs;
  if (bipActif) {
    noTone(PIN_BUZZER);
    bipActif = false;
    bipsRestants = bipsRestants - 1;
  } else {
    tone(PIN_BUZZER, FREQUENCE_BIP_HZ);
    bipActif = true;
  }
}

void afficherLeds(unsigned long maintenantMs) {
  bool clignote = ((maintenantMs / 250) % 2) == 0;
  if (etat == ETAT_SEC) {
    digitalWrite(PIN_LED_VERTE, HIGH);
    digitalWrite(PIN_LED_ROUGE, LOW);
  } else {
    digitalWrite(PIN_LED_VERTE, LOW);
    // La LED rouge clignote pendant les 10 premières secondes (alerte !), puis reste allumée.
    bool rouge = (alerteEnCours && maintenantMs - debutAlerteMs < DUREE_ALERTE_MS) ? clignote : true;
    digitalWrite(PIN_LED_ROUGE, rouge ? HIGH : LOW);
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  Serial.println("Alerte pluie prete. Pour tester : mouille la plaque du capteur !");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : une lecture toutes les 100 ms.
  if (maintenantMs - derniereLectureMs >= PERIODE_LECTURE_MS) {
    derniereLectureMs = maintenantMs;
    valeurCapteur = lireCapteur();

    // 3. TRAITEMENT : l'état proposé par la valeur doit rester le même un certain temps pour être adopté.
    int candidat = calculerEtat(valeurCapteur, etat);
    if (candidat == etat) {
      etatCandidat = etat;                         // rien ne change
    } else {
      if (candidat != etatCandidat) {
        etatCandidat = candidat;
        debutCandidatMs = maintenantMs;            // on démarre le chronomètre de confirmation
      }
      if (maintenantMs - debutCandidatMs >= delaiDeConfirmation(etat, candidat)) {
        int ancienEtat = etat;
        etat = candidat;
        // 4. RÉSULTAT : début ou fin de la pluie.
        if (ancienEtat == ETAT_SEC) {
          debutPluieMs = debutCandidatMs;
          nbPluies = nbPluies + 1;
          declencherAlerte(maintenantMs);
          Serial.println("PLUIE ! Rentre le linge !");
        } else if (etat == ETAT_SEC) {
          alerteEnCours = false;
          dureeDernierePluieMs = maintenantMs - debutPluieMs;
          Serial.print("Fin de la pluie. Duree : ");
          Serial.print(minutesDe(dureeDernierePluieMs));
          Serial.print(" min ");
          Serial.print(secondesDe(dureeDernierePluieMs));
          Serial.println(" s");
        } else if (etat == ETAT_PLUIE) {
          Serial.println("La pluie s'intensifie.");
        } else {
          Serial.println("La pluie faiblit.");
        }
      }
    }
  }

  gererBips(maintenantMs);
  afficherLeds(maintenantMs);
}
