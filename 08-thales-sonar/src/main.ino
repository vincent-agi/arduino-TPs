// ============================================================
//  TP 08 - Le Sonar de Thalès et Pythagore
//  Carte : Arduino Uno
//  Matériel : capteur à ultrasons HC-SR04 fixé sur une cale
//             inclinée à angle FIXE (45 degrés), écran LCD I2C,
//             2 boutons (mode, repère)
//
//  Principe : le capteur vise un mur en biais. Il mesure la
//  distance "en diagonale" (l'hypoténuse d'un triangle rectangle).
//  Avec Pythagore et la trigonométrie, on en déduit la distance
//  horizontale et la hauteur atteinte sur le mur. Avec Thalès,
//  on mesure une hauteur inconnue à partir d'un repère connu.
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <string.h>

// ---------- 1. Les broches ----------
const int PIN_TRIG = 9;
const int PIN_ECHO = 10;
const int PIN_BOUTON_MODE = 2;     // change de mode (avec INPUT_PULLUP : l'autre patte au GND)
const int PIN_BOUTON_REPERE = 3;   // enregistre le repère (mode Thalès)

const int ADRESSE_LCD = 0x27;      // parfois 0x3F
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float ANGLE_DEGRES = 45.0;           // angle de la cale par rapport au sol (À MESURER avec un rapporteur !)
const float HAUTEUR_CAPTEUR_CM = 0.0;      // hauteur du capteur au-dessus du sol (0 = posé à terre)
const float HAUTEUR_REPERE_CM = 50.0;      // hauteur connue du repère sur le mur (ex: trait à 50 cm)

const float VITESSE_SON_CM_PAR_US = 0.0343;
const unsigned long DELAI_MAX_ECHO_US = 30000;
const float DISTANCE_MIN_CM = 2.0;
const float DISTANCE_MAX_CM = 400.0;
const unsigned long PERIODE_MESURE_MS = 100;
const unsigned long PERIODE_AFFICHAGE_MS = 250;
const unsigned long ANTI_REBOND_MS = 200;  // ignore un appui trop rapproché du précédent
const int NB_MESURES_MEDIANE = 5;

// Les 3 modes d'affichage
const int MODE_DISTANCE = 0;
const int MODE_PYTHAGORE = 1;
const int MODE_THALES = 2;
const int NB_MODES = 3;

// ---------- 3. Variables ----------
int modeActuel = MODE_DISTANCE;
float mesures[NB_MESURES_MEDIANE];         // les 5 dernières distances valables
int nbMesures = 0;
int prochaineCase = 0;
float distanceCm = -1.0;                   // distance filtrée ; -1 = rien de valable

bool repereEnregistre = false;
float distanceRepereCm = 0.0;              // distance mesurée sur le repère (Thalès)

int modePrecedent = HIGH;                  // état précédent des boutons (HIGH = relâché)
int reperePrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
unsigned long derniereMesureMs = 0;
unsigned long dernierAffichageMs = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Durée de l'écho (µs) -> distance (cm). Distance = vitesse x temps / 2 (aller-retour).
float dureeVersDistanceCm(unsigned long dureeUs) {
  if (dureeUs == 0) return -1.0;
  return dureeUs * VITESSE_SON_CM_PAR_US / 2.0;
}

// Les fonctions trigonométriques (sin, cos) travaillent en RADIANS, pas en degrés.
// Conversion : radians = degrés x PI / 180
float degresVersRadians(float degres) {
  return degres * PI / 180.0;
}

// Triangle rectangle : le capteur, le mur, le sol.
//   hypoténuse = d (mesurée)
//   côté horizontal = d x cos(angle)   (distance jusqu'au mur)
//   côté vertical   = d x sin(angle)   (hauteur atteinte sur le mur)
float distanceHorizontaleCm(float d, float angleDegres) {
  return d * cos(degresVersRadians(angleDegres));
}
float hauteurVerticaleCm(float d, float angleDegres) {
  return HAUTEUR_CAPTEUR_CM + d * sin(degresVersRadians(angleDegres));
}

// THÉORÈME DE PYTHAGORE : hypoténuse² = côté1² + côté2²
// On s'en sert pour VÉRIFIER nos calculs : on doit retrouver la distance mesurée !
float hypotenuseCm(float cote1, float cote2) {
  return sqrt(cote1 * cote1 + cote2 * cote2);
}

// THÉORÈME DE THALÈS : deux triangles qui partagent le même sommet (le capteur) et la même
// direction sont "agrandis/réduits" l'un de l'autre. Les rapports sont égaux :
//    hauteur / distance  =  hauteurRepère / distanceRepère
// donc  hauteur = hauteurRepère x distance / distanceRepère   (produit en croix)
float hauteurParThales(float hauteurRepere, float distanceRepere, float distance) {
  if (distanceRepere <= 0.0) return -1.0;     // pas de repère valable
  return hauteurRepere * distance / distanceRepere;
}

// Une mesure est-elle plausible ? (le HC-SR04 est fiable de 2 cm à 4 m)
bool distanceValable(float d) {
  return d >= DISTANCE_MIN_CM && d <= DISTANCE_MAX_CM;
}

// MÉDIANE : on range les valeurs dans l'ordre croissant et on prend celle du MILIEU.
// Contrairement à la moyenne, une mesure complètement folle (un "parasite") ne la dérange pas.
// Exemple : 50, 51, 300, 50, 52 -> rangé : 50, 50, 51, 52, 300 -> médiane = 51.
float mediane(float valeurs[], int nombre) {
  float copie[NB_MESURES_MEDIANE];
  for (int i = 0; i < nombre; i++) copie[i] = valeurs[i];
  // Tri "à bulles" : on compare les voisins et on les échange s'ils sont dans le mauvais ordre.
  for (int i = 0; i < nombre - 1; i++) {
    for (int j = 0; j < nombre - 1 - i; j++) {
      if (copie[j] > copie[j + 1]) {
        float temp = copie[j];
        copie[j] = copie[j + 1];
        copie[j + 1] = temp;
      }
    }
  }
  if (nombre % 2 == 1) return copie[nombre / 2];                   // nombre impair : celle du milieu
  return (copie[nombre / 2 - 1] + copie[nombre / 2]) / 2.0;        // nombre pair : moyenne des 2 du milieu
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

float mesurerDistanceBruteCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  return dureeVersDistanceCm(pulseIn(PIN_ECHO, HIGH, DELAI_MAX_ECHO_US));
}

// Ajoute une mesure valable à la mémoire et met à jour la distance filtrée.
void ajouterMesure(float d) {
  mesures[prochaineCase] = d;
  prochaineCase = (prochaineCase + 1) % NB_MESURES_MEDIANE;
  if (nbMesures < NB_MESURES_MEDIANE) nbMesures = nbMesures + 1;
  distanceCm = mediane(mesures, nbMesures);
}

// ---- Petits outils pour écrire sur l'écran sans le faire clignoter ----
// L'écran fait 16 caractères de large. Au lieu d'effacer toute la ligne (ce qui clignote),
// on écrit notre texte puis on complète avec des espaces jusqu'à la 16e colonne.
// Chaque fonction renvoie le NOMBRE DE CARACTÈRES écrits pour qu'on puisse compter.

// Nombre de caractères que va occuper un nombre affiché avec "decimales" chiffres après la virgule.
int largeurNombre(float valeur, int decimales) {
  int largeur = 0;
  if (valeur < 0) {
    largeur = largeur + 1;                    // le signe "-"
    valeur = -valeur;
  }
  float puissance = 1.0;
  for (int i = 0; i < decimales; i++) puissance = puissance * 10.0;
  valeur = floor(valeur * puissance + 0.5) / puissance;   // l'arrondi que fait print()
  long partieEntiere = (long)valeur;
  int chiffres = 1;
  while (partieEntiere >= 10) {               // on compte les chiffres : 123 -> 3 chiffres
    partieEntiere = partieEntiere / 10;
    chiffres = chiffres + 1;
  }
  largeur = largeur + chiffres;
  if (decimales > 0) largeur = largeur + 1 + decimales;   // la virgule + les décimales
  return largeur;
}

int ecrireTexte(const char* texte) {
  ecran.print(texte);
  return strlen(texte);
}

int ecrireNombre(float valeur, int decimales) {
  ecran.print(valeur, decimales);
  return largeurNombre(valeur, decimales);
}

// Complète la ligne avec des espaces jusqu'à 16 caractères.
void remplirReste(int caracteresEcrits) {
  for (int i = caracteresEcrits; i < 16; i++) ecran.print(" ");
}

// Écrit un texte fixe sur toute une ligne.
void afficherLigne(int ligne, const char* texte) {
  ecran.setCursor(0, ligne);
  remplirReste(ecrireTexte(texte));
}

void afficherEcran() {
  int n;   // nombre de caractères écrits sur la ligne en cours

  if (modeActuel == MODE_DISTANCE) {
    afficherLigne(0, "Distance mesuree");
    if (distanceCm < 0) {
      afficherLigne(1, "Aucun echo");
    } else {
      ecran.setCursor(0, 1);
      n = ecrireTexte("d = ");
      n = n + ecrireNombre(distanceCm, 1);
      n = n + ecrireTexte(" cm");
      remplirReste(n);
    }

  } else if (modeActuel == MODE_PYTHAGORE) {
    if (distanceCm < 0) {
      afficherLigne(0, "Pythagore");
      afficherLigne(1, "Aucun echo");
      return;
    }
    float horizontal = distanceHorizontaleCm(distanceCm, ANGLE_DEGRES);
    float vertical = hauteurVerticaleCm(distanceCm, ANGLE_DEGRES);
    ecran.setCursor(0, 0);
    n = ecrireTexte("H:");
    n = n + ecrireNombre(horizontal, 1);
    n = n + ecrireTexte(" V:");
    n = n + ecrireNombre(vertical, 1);
    remplirReste(n);
    // Vérification de Pythagore : sqrt(H² + V²) doit redonner d (si capteur posé à terre).
    ecran.setCursor(0, 1);
    n = ecrireTexte("Hyp:");
    n = n + ecrireNombre(hypotenuseCm(horizontal, vertical - HAUTEUR_CAPTEUR_CM), 1);
    n = n + ecrireTexte(" a:");
    n = n + ecrireNombre(ANGLE_DEGRES, 0);
    remplirReste(n);

  } else {
    if (!repereEnregistre) {
      afficherLigne(0, "THALES: repere ?");
      afficherLigne(1, "Vise + bouton D3");
    } else if (distanceCm < 0) {
      afficherLigne(0, "THALES");
      afficherLigne(1, "Aucun echo");
    } else {
      float hauteur = hauteurParThales(HAUTEUR_REPERE_CM, distanceRepereCm, distanceCm);
      ecran.setCursor(0, 0);
      n = ecrireTexte("Haut:");
      n = n + ecrireNombre(hauteur, 1);
      n = n + ecrireTexte(" cm");
      remplirReste(n);
      ecran.setCursor(0, 1);
      n = ecrireTexte("d=");
      n = n + ecrireNombre(distanceCm, 0);
      n = n + ecrireTexte(" ref=");
      n = n + ecrireNombre(distanceRepereCm, 0);
      remplirReste(n);
    }
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BOUTON_MODE, INPUT_PULLUP);
  pinMode(PIN_BOUTON_REPERE, INPUT_PULLUP);
  ecran.init();
  ecran.backlight();
  afficherEcran();
}

void loop() {
  unsigned long maintenantMs = millis();

  // --- Boutons (appuyé = LOW à cause du INPUT_PULLUP) ---
  int bouton = digitalRead(PIN_BOUTON_MODE);
  if (bouton == LOW && modePrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    modeActuel = (modeActuel + 1) % NB_MODES;       // 0 -> 1 -> 2 -> 0 ...
    dernierAppuiMs = maintenantMs;
    ecran.clear();
    afficherEcran();
  }
  modePrecedent = bouton;

  int repere = digitalRead(PIN_BOUTON_REPERE);
  if (repere == LOW && reperePrecedent == HIGH && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    if (modeActuel == MODE_THALES && distanceCm >= 0) {
      distanceRepereCm = distanceCm;               // on mémorise la distance du repère
      repereEnregistre = true;
      dernierAppuiMs = maintenantMs;
      Serial.print("Repere enregistre : ");
      Serial.print(distanceRepereCm, 1);
      Serial.print(" cm pour ");
      Serial.print(HAUTEUR_REPERE_CM, 0);
      Serial.println(" cm de hauteur");
    }
  }
  reperePrecedent = repere;

  // --- 1. ATTENTE puis 2. ACTION : mesure toutes les 100 ms ---
  if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    derniereMesureMs = maintenantMs;
    float d = mesurerDistanceBruteCm();

    // 3. TRAITEMENT : on garde les mesures plausibles et on prend la médiane.
    if (distanceValable(d)) {
      ajouterMesure(d);
    } else {
      // Pas d'écho : on oublie les anciennes mesures pour ne pas afficher du "périmé".
      nbMesures = 0;
      prochaineCase = 0;
      distanceCm = -1.0;
    }
  }

  // --- 4. RÉSULTAT : écran rafraîchi 4 fois par seconde ---
  if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    afficherEcran();
  }
}
