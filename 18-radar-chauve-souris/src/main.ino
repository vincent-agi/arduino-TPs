// ============================================================
//  TP 18 - Le Radar Chauve-Souris (écholocation)
//  Carte : Arduino Uno
//  Matériel : capteur à ultrasons HC-SR04, buzzer piézo,
//             pile 9 V + clip (pour se déplacer sans ordinateur)
//
//  Principe : la chauve-souris crie des ULTRASONS (plus de 20 000 Hz,
//  inaudibles pour nous) et écoute l'écho pour se repérer dans le noir.
//  Plus un obstacle (ou un insecte) est proche, plus elle crie vite :
//  c'est le "buzz final" avant la capture ! Ton radar fait pareil :
//  il émet des "clics" audibles dont le rythme et la hauteur augmentent
//  quand l'obstacle approche.
//
//  Aucune bibliothèque nécessaire.
// ============================================================

// ---------- 1. Les broches ----------
const int PIN_TRIG = 9;
const int PIN_ECHO = 10;
const int PIN_BUZZER = 8;

// ---------- 2. Les réglages ----------
const float VITESSE_SON_M_PAR_S = 343.0;          // vitesse du son dans l'air à 20 °C
const unsigned long DELAI_MAX_ECHO_US = 25000;    // 25 ms ~ 4 m
const float DISTANCE_MIN_CM = 3.0;
const float DISTANCE_MAX_CM = 250.0;              // portée utile du radar
const float DISTANCE_PROIE_CM = 15.0;             // en dessous : "buzz final" (clics très rapides)

// Plus l'obstacle est près, plus le clic est RAPIDE (pause courte) et AIGU.
const unsigned long PAUSE_LOIN_MS = 600;          // à 250 cm : un clic toutes les 600 ms
const unsigned long PAUSE_PROCHE_MS = 40;         // à 15 cm : un clic toutes les 40 ms
const int FREQUENCE_LOIN_HZ = 800;
const int FREQUENCE_PROCHE_HZ = 3500;
const unsigned long DUREE_CLIC_MS = 15;           // un clic dure 15 ms
const unsigned long PERIODE_MESURE_MS = 60;

// Une cible qui bouge vite (un insecte en vol) : changement de distance de plus de 15 cm entre 2 mesures.
const float SAUT_INSECTE_CM = 15.0;

// ---------- 3. Variables ----------
float distanceCm = -1.0;                // -1 = pas d'écho
float distancePrecedenteCm = -1.0;
unsigned long derniereMesureMs = 0;
unsigned long dernierClicMs = 0;
unsigned long debutClicMs = 0;
bool clicEnCours = false;
unsigned long retardEchoUs = 0;
float vitesseApprocheMS = 0.0;
unsigned long instantMesurePrecedentMs = 0;
int nbInsectes = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Durée de l'écho (µs) -> distance (cm).
//  distance = vitesse x temps / 2   (le son fait un ALLER-RETOUR)
//  343 m/s = 34 300 cm/s = 0,0343 cm/µs
float retardVersDistanceCm(unsigned long retardUs) {
  if (retardUs == 0) return -1.0;
  return retardUs * (VITESSE_SON_M_PAR_S * 100.0 / 1000000.0) / 2.0;
}

// La mesure est-elle dans la portée utile ?
bool distanceUtile(float distance) {
  return distance >= DISTANCE_MIN_CM && distance <= DISTANCE_MAX_CM;
}

// Produit en croix (interpolation) : on passe d'une distance à une valeur entre deux bornes.
// d = DISTANCE_PROIE -> valeurProche ;  d = DISTANCE_MAX -> valeurLoin.
float interpoler(float distance, float valeurProche, float valeurLoin) {
  if (distance <= DISTANCE_PROIE_CM) return valeurProche;
  if (distance >= DISTANCE_MAX_CM) return valeurLoin;
  float fraction = (distance - DISTANCE_PROIE_CM) / (DISTANCE_MAX_CM - DISTANCE_PROIE_CM);   // de 0 à 1
  return valeurProche + fraction * (valeurLoin - valeurProche);
}

// Pause entre deux clics (en ms) : courte si l'obstacle est proche.
unsigned long pauseEntreClicsMs(float distance) {
  return (unsigned long)interpoler(distance, PAUSE_PROCHE_MS, PAUSE_LOIN_MS);
}

// Fréquence du clic (en Hz) : aiguë si l'obstacle est proche.
int frequenceClicHz(float distance) {
  return (int)interpoler(distance, FREQUENCE_PROCHE_HZ, FREQUENCE_LOIN_HZ);
}

// Vitesse d'approche en m/s (positive si la cible se rapproche).
//   vitesse = (ancienne distance - nouvelle distance) / temps
float vitesseApproche(float distanceAvantCm, float distanceMaintenantCm, unsigned long dureeMs) {
  if (dureeMs == 0) return 0.0;
  return (distanceAvantCm - distanceMaintenantCm) / 100.0 / (dureeMs / 1000.0);
}

// Un insecte, c'est une cible qui bouge d'un coup : la distance saute entre deux mesures.
bool ciblePetiteEtRapide(float distanceAvantCm, float distanceMaintenantCm) {
  if (distanceAvantCm < 0 || distanceMaintenantCm < 0) return false;
  float saut = distanceAvantCm - distanceMaintenantCm;
  if (saut < 0) saut = -saut;
  return saut >= SAUT_INSECTE_CM;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

float mesurerDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);       // le capteur émet un "cri" ultrasonore (40 000 Hz)
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  retardEchoUs = pulseIn(PIN_ECHO, HIGH, DELAI_MAX_ECHO_US);
  return retardVersDistanceCm(retardEchoUs);
}

// Joue les clics sans jamais bloquer le programme.
void gererClics(unsigned long maintenantMs) {
  if (!distanceUtile(distanceCm)) {
    noTone(PIN_BUZZER);               // pas d'obstacle : la chauve-souris écoute en silence
    clicEnCours = false;
    return;
  }
  unsigned long pauseMs = pauseEntreClicsMs(distanceCm);
  if (clicEnCours) {
    if (maintenantMs - debutClicMs >= DUREE_CLIC_MS) {
      noTone(PIN_BUZZER);
      clicEnCours = false;
    }
  } else if (maintenantMs - dernierClicMs >= pauseMs) {
    tone(PIN_BUZZER, frequenceClicHz(distanceCm));
    clicEnCours = true;
    debutClicMs = maintenantMs;
    dernierClicMs = maintenantMs;
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  Serial.println("Radar chauve-souris pret. Approche un obstacle !");
}

void loop() {
  unsigned long maintenantMs = millis();

  // 1. ATTENTE puis 2. ACTION : une mesure toutes les 60 ms.
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    float nouvelle = mesurerDistanceCm();

    // 3. TRAITEMENT : distance utile ? vitesse d'approche ? insecte ?
    if (!distanceUtile(nouvelle)) nouvelle = -1.0;

    vitesseApprocheMS = 0.0;
    if (nouvelle >= 0 && distancePrecedenteCm >= 0) {
      vitesseApprocheMS = vitesseApproche(distancePrecedenteCm, nouvelle, maintenantMs - instantMesurePrecedentMs);
      if (ciblePetiteEtRapide(distancePrecedenteCm, nouvelle)) {
        nbInsectes = nbInsectes + 1;
        Serial.println("Cible rapide detectee (insecte ?)");
      }
    }
    distancePrecedenteCm = nouvelle;
    distanceCm = nouvelle;
    instantMesurePrecedentMs = maintenantMs;
    derniereMesureMs = maintenantMs;

    // 4. RÉSULTAT : message dans le Moniteur Série.
    if (distanceCm < 0) {
      Serial.println("Aucun echo");
    } else {
      Serial.print("Echo apres ");
      Serial.print(retardEchoUs);
      Serial.print(" us -> obstacle a ");
      Serial.print(distanceCm, 0);
      Serial.print(" cm");
      if (distanceCm <= DISTANCE_PROIE_CM) Serial.print("  [BUZZ FINAL !]");
      Serial.println();
    }
  }

  gererClics(maintenantMs);
}
