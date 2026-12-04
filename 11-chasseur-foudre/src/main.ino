// ============================================================
//  TP 11 - Le Chasseur de Foudre
//  Carte : Arduino Uno
//  Matériel : photorésistance (LDR) + résistance 10 kohms,
//             micro KY-038, écran LCD 16x2 I2C
//
//  Principe : pendant un orage, on voit l'éclair AVANT d'entendre
//  le tonnerre, car la lumière va (presque) instantanément alors
//  que le son est lent (environ 343 m/s). Le retard entre les deux
//  permet de calculer la distance de l'orage :
//        distance = vitesse du son x retard
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_LUMIERE = A0;        // photorésistance (pont diviseur)
const int PIN_SON = A1;            // sortie analogique du micro KY-038

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const float TEMPERATURE_AIR_C = 20.0;       // température de l'air (change la vitesse du son)

// Un éclair = la lumière monte d'un coup d'au moins 150 (sur 1023) au-dessus du niveau habituel.
const int SEUIL_ECLAIR = 150;
// Un coup de tonnerre = le signal du micro s'écarte d'au moins 120 du niveau de repos.
const int SEUIL_TONNERRE = 120;

const float COEFF_SUIVI = 0.01;             // la "normale" (lumière, son) suit lentement les changements doux
const unsigned long DELAI_MAX_TONNERRE_MS = 30000;   // 30 s = 10 km : au-delà, orage trop loin
const unsigned long DUREE_RESULTAT_MS = 10000;       // le résultat reste affiché 10 s
const unsigned long DUREE_MESSAGE_MS = 4000;         // message "pas de tonnerre"
const unsigned long PERIODE_AFFICHAGE_MS = 100;
const unsigned long PAUSE_APRES_ECLAIR_MS = 30;      // ignore les "rebonds" du flash pendant 30 ms

// Les états du chasseur de foudre
const int ETAT_ATTENTE = 0;        // on guette un éclair
const int ETAT_COMPTE = 1;         // éclair vu : on chronomètre jusqu'au tonnerre
const int ETAT_RESULTAT = 2;       // on affiche la distance
const int ETAT_PERDU = 3;          // pas de tonnerre (trop loin)

// ---------- 3. Variables ----------
int etat = ETAT_ATTENTE;
float niveauLumiere = 0.0;         // niveau "normal" de lumière (moyenne lente)
float niveauSon = 512.0;           // niveau "normal" du micro (silence ≈ milieu : 512)
bool initialise = false;

unsigned long instantEclairMs = 0;     // quand l'éclair a été vu
unsigned long retardMs = 0;            // retard éclair -> tonnerre
unsigned long debutEtatMs = 0;
unsigned long dernierAffichageMs = 0;
int dernierBrutLumiere = 0;
int dernierBrutSon = 0;
int nbOrages = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Vitesse du son dans l'air en m/s. Formule approchée : v = 331,3 + 0,606 x température.
// À 20 °C : 331,3 + 0,606 x 20 = 343,4 m/s.
float vitesseSonMetresParSeconde(float temperatureC) {
  return 331.3 + 0.606 * temperatureC;
}

// Distance (en mètres) = vitesse x temps. Le retard est donné en millisecondes : on divise par 1000.
// La lumière va si vite (300 000 km/s) que son voyage est négligeable : 10 km en 0,00003 s !
float distanceOrageMetres(unsigned long retardMillisecondes, float temperatureC) {
  return vitesseSonMetresParSeconde(temperatureC) * retardMillisecondes / 1000.0;
}

// La "règle des 3 secondes" : 3 secondes de retard = environ 1 km.
float distanceRegle3SecondesMetres(unsigned long retardMillisecondes) {
  return retardMillisecondes / 3.0;            // 1000 m par 3000 ms
}

// L'éclair : la lumière a fait un SAUT vers le haut.
bool eclairDetecte(int lumiere, float niveauNormal) {
  return (lumiere - niveauNormal) >= SEUIL_ECLAIR;
}

// Le tonnerre : le micro s'écarte fortement de son niveau de repos (vers le haut OU vers le bas).
bool tonnerreDetecte(int son, float niveauNormal) {
  float ecart = son - niveauNormal;
  if (ecart < 0) ecart = -ecart;               // valeur absolue
  return ecart >= SEUIL_TONNERRE;
}

// Fait évoluer un niveau "normal" lentement vers la nouvelle mesure (moyenne mobile).
float suivreNiveau(float niveau, int mesure) {
  return niveau + COEFF_SUIVI * (mesure - niveau);
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);   // complète avec des espaces jusqu'à 16
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void changerEtat(int nouvelEtat, unsigned long maintenantMs) {
  etat = nouvelEtat;
  debutEtatMs = maintenantMs;
  dernierAffichageMs = 0;                      // force un rafraîchissement
}

void afficherEcran(unsigned long maintenantMs) {
  char texte[24];
  if (etat == ETAT_ATTENTE) {
    ecrireLigne(0, "Chasseur foudre");
    snprintf(texte, sizeof(texte), "L:%d S:%d", dernierBrutLumiere, dernierBrutSon);
    ecrireLigne(1, texte);
  } else if (etat == ETAT_COMPTE) {
    ecrireLigne(0, "ECLAIR ! Ecoute");
    unsigned long dixiemes = (maintenantMs - instantEclairMs) / 100;   // temps écoulé en dixièmes de s
    snprintf(texte, sizeof(texte), "Retard %lu.%lu s", dixiemes / 10, dixiemes % 10);
    ecrireLigne(1, texte);
  } else if (etat == ETAT_RESULTAT) {
    unsigned long dixiemes = retardMs / 100;
    snprintf(texte, sizeof(texte), "Retard %lu.%lu s", dixiemes / 10, dixiemes % 10);
    ecrireLigne(0, texte);
    long metres = (long)distanceOrageMetres(retardMs, TEMPERATURE_AIR_C);
    if (metres < 1000) {
      snprintf(texte, sizeof(texte), "Orage: %ld m", metres);
    } else {
      snprintf(texte, sizeof(texte), "Orage: %ld.%ld km", metres / 1000, (metres % 1000) / 100);
    }
    ecrireLigne(1, texte);
  } else {
    ecrireLigne(0, "Pas de tonnerre");
    ecrireLigne(1, "Orage > 10 km");
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  ecran.init();
  ecran.backlight();
  ecrireLigne(0, "Chasseur foudre");
  ecrireLigne(1, "Calibration...");
  Serial.println("Chasseur de foudre : attente d'un eclair...");
}

void loop() {
  unsigned long maintenantMs = millis();

  // On lit les 2 capteurs à chaque tour : loop() tourne très vite (des milliers de fois par seconde),
  // ce qui donne une précision de l'ordre de la milliseconde.
  int lumiere = analogRead(PIN_LUMIERE);
  int son = analogRead(PIN_SON);
  dernierBrutLumiere = lumiere;
  dernierBrutSon = son;

  // Au tout premier tour, on part des vraies valeurs mesurées.
  if (!initialise) {
    niveauLumiere = lumiere;
    niveauSon = son;
    initialise = true;
    changerEtat(ETAT_ATTENTE, maintenantMs);
  }

  if (etat == ETAT_ATTENTE) {
    // 1. ATTENTE : on guette un éclair.
    if (eclairDetecte(lumiere, niveauLumiere)) {
      // 2. ACTION : éclair ! Le chronomètre démarre.
      instantEclairMs = maintenantMs;
      changerEtat(ETAT_COMPTE, maintenantMs);
      Serial.println("ECLAIR ! Chrono lance...");
    } else {
      // Pas d'éclair : on met à jour les niveaux normaux (changements lents seulement).
      niveauLumiere = suivreNiveau(niveauLumiere, lumiere);
      niveauSon = suivreNiveau(niveauSon, son);
    }

  } else if (etat == ETAT_COMPTE) {
    // 3. TRAITEMENT : on écoute le tonnerre (après une courte pause pour ignorer les parasites du flash).
    if (maintenantMs - instantEclairMs >= PAUSE_APRES_ECLAIR_MS && tonnerreDetecte(son, niveauSon)) {
      retardMs = maintenantMs - instantEclairMs;
      nbOrages = nbOrages + 1;
      changerEtat(ETAT_RESULTAT, maintenantMs);
      // 4. RÉSULTAT
      Serial.print("TONNERRE ! Retard : ");
      Serial.print(retardMs);
      Serial.print(" ms -> distance : ");
      Serial.print(distanceOrageMetres(retardMs, TEMPERATURE_AIR_C), 0);
      Serial.print(" m (regle des 3 s : ");
      Serial.print(distanceRegle3SecondesMetres(retardMs), 0);
      Serial.println(" m)");
    } else if (maintenantMs - instantEclairMs >= DELAI_MAX_TONNERRE_MS) {
      changerEtat(ETAT_PERDU, maintenantMs);
      Serial.println("Pas de tonnerre : orage trop loin.");
    }

  } else if (etat == ETAT_RESULTAT) {
    if (maintenantMs - debutEtatMs >= DUREE_RESULTAT_MS) changerEtat(ETAT_ATTENTE, maintenantMs);

  } else {   // ETAT_PERDU
    if (maintenantMs - debutEtatMs >= DUREE_MESSAGE_MS) changerEtat(ETAT_ATTENTE, maintenantMs);
  }

  // Écran rafraîchi 10 fois par seconde au maximum (l'écran est lent : on ne le sollicite pas à chaque tour).
  if (maintenantMs - dernierAffichageMs >= PERIODE_AFFICHAGE_MS) {
    dernierAffichageMs = maintenantMs;
    afficherEcran(maintenantMs);
  }
}
