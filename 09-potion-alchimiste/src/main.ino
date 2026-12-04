// ============================================================
//  TP 09 - La Potion de l'Alchimiste (pH du chou rouge)
//  Carte : Arduino Uno
//  Matériel : capteur de couleur TCS3200, LED RVB (cathode commune)
//             + 3 résistances 220 ohms, écran LCD 16x2 I2C, 1 bouton
//
//  Principe : le jus de chou rouge change de couleur selon que
//  le liquide est ACIDE (rose/rouge), NEUTRE (violet) ou
//  BASIQUE (bleu, vert, jaune). Le capteur TCS3200 "voit" la
//  couleur : il mesure la quantité de rouge, de vert et de bleu.
//  L'Arduino en déduit une estimation du pH et reproduit la couleur
//  sur la LED RVB (synthèse additive des couleurs).
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
// Capteur TCS3200
const int PIN_S0 = 4;              // S0 et S1 règlent la vitesse du capteur
const int PIN_S1 = 5;
const int PIN_S2 = 6;              // S2 et S3 choisissent le filtre de couleur
const int PIN_S3 = 7;
const int PIN_SORTIE = 8;          // OUT : signal dont la période dépend de la lumière
// LED RVB (broches PWM, repérées par ~ sur la carte)
const int PIN_LED_ROUGE = 9;
const int PIN_LED_VERTE = 10;
const int PIN_LED_BLEUE = 11;
// Bouton de calibration du blanc (INPUT_PULLUP : l'autre patte au GND)
const int PIN_BOUTON_BLANC = 2;

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
// Le capteur renvoie un signal carré. Plus il y a de lumière, plus le signal est RAPIDE,
// donc plus sa PÉRIODE (en microsecondes) est COURTE.
// On associe : feuille blanche = couleur 255, noir = couleur 0.
const long PERIODE_NOIR_US = 1000;          // période quand le capteur est dans le noir (à mesurer)
long periodeBlancUs[3] = {100, 100, 100};   // périodes sur une feuille blanche : rouge, vert, bleu
                                            // (le bouton de calibration les remplace)

const unsigned long DELAI_MAX_MESURE_US = 20000;
const unsigned long PERIODE_MESURE_MS = 500;
const unsigned long ANTI_REBOND_MS = 300;
const int LUMINOSITE_MIN = 40;              // en dessous : pas de liquide devant le capteur
const float SATURATION_MIN = 0.20;          // en dessous : couleur trop pâle pour conclure

// Index des 3 couleurs dans les tableaux
const int ROUGE = 0;
const int VERT = 1;
const int BLEU = 2;

// Table d'étalonnage "teinte -> pH" du jus de chou rouge (valeurs approximatives !)
// La TEINTE est un angle sur le cercle des couleurs : 0 = rouge, 60 = jaune, 120 = vert,
// 240 = bleu, 300 = magenta. Les rouges proches de 0 sont comptés à 360+.
const int NB_POINTS_TABLE = 8;
const float TABLE_TEINTE[NB_POINTS_TABLE] = {55, 120, 170, 230, 275, 310, 345, 375};
const float TABLE_PH[NB_POINTS_TABLE]     = {13, 11.5, 10, 9, 7, 4, 2, 1};

// ---------- 3. Variables ----------
int rvb[3] = {0, 0, 0};            // couleur mesurée, chaque valeur de 0 à 255
float teinte = -1.0;               // -1 = pas de teinte (gris, blanc, noir)
float phEstime = -1.0;             // -1 = pas de résultat
unsigned long derniereMesureMs = 0;
int boutonPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
bool calibrationDemandee = false;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Plus petit / plus grand de trois nombres.
int plusGrand(int a, int b, int c) {
  int m = a;
  if (b > m) m = b;
  if (c > m) m = c;
  return m;
}
int plusPetit(int a, int b, int c) {
  int m = a;
  if (b < m) m = b;
  if (c < m) m = c;
  return m;
}

// Transforme une période mesurée (µs) en valeur de couleur (0 à 255).
// C'est un PRODUIT EN CROIX (proportionnalité) :
//    noir (période grande) -> 0      blanc (période petite) -> 255
//    valeur = 255 x (périodeNoir - période) / (périodeNoir - périodeBlanc)
int periodeVersCouleur(long periodeUs, long periodeBlanc) {
  if (periodeUs <= 0) return 0;                       // pas de signal
  float valeur = 255.0 * (PERIODE_NOIR_US - periodeUs) / (float)(PERIODE_NOIR_US - periodeBlanc);
  if (valeur < 0) valeur = 0;                         // on reste entre 0 et 255
  if (valeur > 255) valeur = 255;
  return (int)valeur;
}

// Calcule la TEINTE (0 à 360 degrés) à partir du rouge, du vert et du bleu.
// Renvoie -1 si la couleur est grise/blanche/noire (pas de teinte).
float calculerTeinte(int r, int g, int b) {
  int maxi = plusGrand(r, g, b);
  int mini = plusPetit(r, g, b);
  int ecart = maxi - mini;
  if (maxi < LUMINOSITE_MIN) return -1.0;                      // trop sombre
  if ((float)ecart / maxi < SATURATION_MIN) return -1.0;       // trop pâle (gris, blanc)

  float t;
  if (maxi == r) {
    t = 60.0 * fmod((g - b) / (float)ecart, 6.0);
  } else if (maxi == g) {
    t = 60.0 * ((b - r) / (float)ecart + 2.0);
  } else {
    t = 60.0 * ((r - g) / (float)ecart + 4.0);
  }
  if (t < 0) t = t + 360.0;
  return t;
}

// Estime le pH à partir de la teinte, en reliant les points de la table par des droites
// (INTERPOLATION LINÉAIRE : entre deux points connus, on suppose que ça varie régulièrement).
float estimerPh(float teinteDegres) {
  if (teinteDegres < 0) return -1.0;
  // Les rouges (teinte proche de 0) sont "au bout" de la table : on ajoute 360.
  if (teinteDegres < 30) teinteDegres = teinteDegres + 360.0;
  if (teinteDegres <= TABLE_TEINTE[0]) return TABLE_PH[0];
  if (teinteDegres >= TABLE_TEINTE[NB_POINTS_TABLE - 1]) return TABLE_PH[NB_POINTS_TABLE - 1];
  for (int i = 0; i < NB_POINTS_TABLE - 1; i++) {
    if (teinteDegres <= TABLE_TEINTE[i + 1]) {
      // Fraction du chemin parcouru entre le point i et le point i+1 (de 0 à 1)
      float fraction = (teinteDegres - TABLE_TEINTE[i]) / (TABLE_TEINTE[i + 1] - TABLE_TEINTE[i]);
      return TABLE_PH[i] + fraction * (TABLE_PH[i + 1] - TABLE_PH[i]);
    }
  }
  return -1.0;
}

// Nom court de la catégorie (8 caractères maximum, sans accent pour l'écran).
const char* categoriePh(float ph) {
  if (ph < 0) return "?";
  if (ph < 3.0) return "Tr.acide";
  if (ph < 6.5) return "Acide";
  if (ph <= 7.5) return "Neutre";
  if (ph <= 11.0) return "Basique";
  return "Tr.basiq";
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

// Choisit le filtre du capteur : il ne laisse passer qu'une couleur.
//   S2 S3 : 00 = rouge, 11 = vert, 01 = bleu
void choisirFiltre(int couleur) {
  if (couleur == ROUGE) { digitalWrite(PIN_S2, LOW);  digitalWrite(PIN_S3, LOW); }
  if (couleur == VERT)  { digitalWrite(PIN_S2, HIGH); digitalWrite(PIN_S3, HIGH); }
  if (couleur == BLEU)  { digitalWrite(PIN_S2, LOW);  digitalWrite(PIN_S3, HIGH); }
}

// Mesure la période du signal pour une couleur (en microsecondes).
long mesurerPeriodeUs(int couleur) {
  choisirFiltre(couleur);
  delay(10);                                              // le capteur a besoin d'un instant pour s'adapter
  // pulseIn mesure la durée de l'état BAS ; la période complète = 2 x cette durée.
  return 2 * (long)pulseIn(PIN_SORTIE, LOW, DELAI_MAX_MESURE_US);
}

// Mesure les 3 couleurs et remplit le tableau rvb.
void mesurerCouleur() {
  for (int c = 0; c < 3; c++) {
    long periode = mesurerPeriodeUs(c);
    rvb[c] = periodeVersCouleur(periode, periodeBlancUs[c]);
  }
}

// Calibration : feuille blanche sous le capteur -> on enregistre les 3 périodes.
void calibrerBlanc() {
  for (int c = 0; c < 3; c++) {
    long periode = mesurerPeriodeUs(c);
    if (periode > 0 && periode < PERIODE_NOIR_US) periodeBlancUs[c] = periode;
  }
  Serial.print("Blanc calibre : R=");
  Serial.print(periodeBlancUs[ROUGE]);
  Serial.print(" V=");
  Serial.print(periodeBlancUs[VERT]);
  Serial.print(" B=");
  Serial.println(periodeBlancUs[BLEU]);
}

// La LED RVB reproduit la couleur mesurée (analogWrite : 0 = éteint, 255 = max).
void afficherSurLed() {
  analogWrite(PIN_LED_ROUGE, rvb[ROUGE]);
  analogWrite(PIN_LED_VERTE, rvb[VERT]);
  analogWrite(PIN_LED_BLEUE, rvb[BLEU]);
}

// Écrit une ligne de 16 caractères exactement (snprintf complète avec des espaces).
// %-8s = texte aligné à gauche sur 8 caractères.
void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEcran() {
  char texte[24];
  snprintf(texte, sizeof(texte), "R%d V%d B%d", rvb[ROUGE], rvb[VERT], rvb[BLEU]);
  ecrireLigne(0, texte);

  if (phEstime < 0) {
    if (plusGrand(rvb[ROUGE], rvb[VERT], rvb[BLEU]) < LUMINOSITE_MIN) {
      ecrireLigne(1, "Mets un liquide");
    } else {
      ecrireLigne(1, "Pas de teinte");
    }
  } else {
    // Un nombre avec 1 décimale sans utiliser les "float" de snprintf :
    // on travaille en DIXIÈMES. pH 7,3 -> 73 -> "7" "." "3".
    int dixiemes = (int)(phEstime * 10 + 0.5);
    snprintf(texte, sizeof(texte), "pH~%d.%d %s", dixiemes / 10, dixiemes % 10, categoriePh(phEstime));
    ecrireLigne(1, texte);
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_S0, OUTPUT);
  pinMode(PIN_S1, OUTPUT);
  pinMode(PIN_S2, OUTPUT);
  pinMode(PIN_S3, OUTPUT);
  pinMode(PIN_SORTIE, INPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_BLEUE, OUTPUT);
  pinMode(PIN_BOUTON_BLANC, INPUT_PULLUP);

  // S0 = HIGH et S1 = LOW règle la fréquence du capteur à 20 % de son maximum.
  digitalWrite(PIN_S0, HIGH);
  digitalWrite(PIN_S1, LOW);

  ecran.init();
  ecran.backlight();
  ecrireLigne(0, "Potion alchimiste");
  ecrireLigne(1, "Bouton = blanc");
  Serial.println("Appuie sur le bouton avec une feuille blanche sous le capteur pour calibrer.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton de calibration du blanc (appuyé = LOW).
  int bouton = digitalRead(PIN_BOUTON_BLANC);
  if (bouton == LOW && boutonPrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    calibrationDemandee = true;
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE : une mesure toutes les 500 ms (ou tout de suite si calibration).
  if (calibrationDemandee) {
    calibrationDemandee = false;
    calibrerBlanc();
    derniereMesureMs = 0;                      // on remesure tout de suite après
  }

  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;

    // 2. ACTION : le capteur mesure rouge, vert et bleu.
    mesurerCouleur();

    // 3. TRAITEMENT : couleur -> teinte -> pH.
    teinte = calculerTeinte(rvb[ROUGE], rvb[VERT], rvb[BLEU]);
    phEstime = estimerPh(teinte);

    // 4. RÉSULTAT : LED, écran, Moniteur Série.
    afficherSurLed();
    afficherEcran();
    Serial.print("RVB = ");
    Serial.print(rvb[ROUGE]);
    Serial.print(", ");
    Serial.print(rvb[VERT]);
    Serial.print(", ");
    Serial.print(rvb[BLEU]);
    Serial.print(" | teinte = ");
    Serial.print(teinte, 0);
    Serial.print(" | pH ~ ");
    Serial.println(phEstime, 1);
  }
}
