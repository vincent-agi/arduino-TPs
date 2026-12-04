// ============================================================
//  TP 25 - La Machine à Chiffrer de Jules César
//  Carte : Arduino Uno
//  Matériel : potentiomètre 10 kohms (choix de la clé k de 1 à 25),
//             1 bouton + résistance 10 kohms (mode CHIFFRER / DÉCHIFFRER),
//             2 LED (verte, rouge) + 2 résistances 220 ohms, écran LCD I2C
//
//  Principe : Jules César cachait ses messages en DÉCALANT chaque lettre
//  de k places dans l'alphabet. Avec k = 3 : A -> D, B -> E, ... Z -> C.
//  Si x est le rang de la lettre (A = 0, B = 1, ... Z = 25) :
//        chiffrer :     y = (x + k) mod 26
//        déchiffrer :   x = (y - k) mod 26
//  "mod 26" veut dire "le reste de la division par 26" : après Z on repart à A !
//
//  Bibliothèque à installer : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>
#include <string.h>

// ---------- 1. Les broches ----------
const int PIN_POTENTIOMETRE = A0;
const int PIN_BOUTON_MODE = 8;     // bouton avec résistance 10 kohms vers GND (pull-down) : appuyé = HIGH
const int PIN_LED_VERTE = 4;       // mode CHIFFRER
const int PIN_LED_ROUGE = 5;       // mode DÉCHIFFRER

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const int TAILLE_ALPHABET = 26;    // 26 lettres de A à Z
const int CLE_MIN = 1;
const int CLE_MAX = 25;
const int TAILLE_MAX_MESSAGE = 64; // on lit au plus 64 caractères par message
const unsigned long PERIODE_LECTURE_MS = 50;
const unsigned long ANTI_REBOND_MS = 250;
const unsigned long VITESSE_DEFILEMENT_MS = 450;   // le résultat défile sur l'écran s'il dépasse 16 caractères
const int ZONE_MORTE = 3;
const int NB_LECTURES = 8;

// ---------- 3. Variables ----------
int cle = 3;                       // la clé k
bool modeChiffrer = true;          // true = chiffrer, false = déchiffrer
int brutStable = 0;
unsigned long derniereLectureMs = 0;
int boutonPrecedent = LOW;
unsigned long dernierAppuiMs = 0;

char saisie[TAILLE_MAX_MESSAGE + 1];   // le message tapé dans le Moniteur Série
int tailleSaisie = 0;
bool messageTropLong = false;

char resultat[TAILLE_MAX_MESSAGE + 1]; // le message transformé
bool resultatAffiche = false;          // true : l'écran montre le résultat (sinon : la clé et l'expression)
unsigned long dernierDefilementMs = 0;
int decalageDefilement = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Potentiomètre (0 à 1023) -> clé de 1 à 25.
// On coupe l'intervalle en 25 morceaux égaux : cle = 1 + brut x 25 / 1024.
int potentiometreVersCle(int brut) {
  if (brut < 0) brut = 0;
  if (brut > 1023) brut = 1023;
  return CLE_MIN + (int)((long)brut * (CLE_MAX - CLE_MIN + 1) / 1024);
}

// Passe une lettre minuscule en MAJUSCULE grâce à la table ASCII :
// 'a' vaut 97 et 'A' vaut 65 : il y a 32 d'écart entre une minuscule et sa majuscule.
char enMajuscule(char c) {
  if (c >= 'a' && c <= 'z') return c - 32;
  return c;
}

bool estLettre(char c) {
  return c >= 'A' && c <= 'Z';
}

// Rang d'une lettre dans l'alphabet : A = 0, B = 1, ... Z = 25.
// Dans la table ASCII, 'A' vaut 65, donc le rang est simplement c - 'A'.
int rangDeLaLettre(char c) {
  return c - 'A';
}

// Lettre qui a ce rang : 0 -> 'A', 25 -> 'Z'.
char lettreDuRang(int rang) {
  return (char)('A' + rang);
}

// LE CŒUR DE LA MACHINE.
//   chiffrer   :  y = (x + k) mod 26
//   déchiffrer :  x = (y - k) mod 26     ... mais attention : en C, le reste d'un nombre
//                 NÉGATIF est négatif ! On ajoute donc 26 avant de faire "mod" :  (y - k + 26) mod 26
int decalerRang(int rang, int k, bool chiffrer) {
  if (chiffrer) return (rang + k) % TAILLE_ALPHABET;
  return (rang - k + TAILLE_ALPHABET) % TAILLE_ALPHABET;
}

// Décale une seule lettre. Tout ce qui n'est pas une lettre A-Z (espace, ponctuation, chiffre...) reste identique.
char decalerCaractere(char c, int k, bool chiffrer) {
  c = enMajuscule(c);
  if (!estLettre(c)) return c;
  return lettreDuRang(decalerRang(rangDeLaLettre(c), k, chiffrer));
}

// Transforme tout le message. Écrit le résultat dans "sortie".
void transformerMessage(const char* entree, char* sortie, int k, bool chiffrer) {
  int i = 0;
  while (entree[i] != '\0') {
    sortie[i] = decalerCaractere(entree[i], k, chiffrer);
    i = i + 1;
  }
  sortie[i] = '\0';                       // '\0' marque la fin d'une chaîne de caractères
}

// L'expression littérale affichée sur l'écran, par exemple "(x+3)%26" ou "(y-3)%26".
void ecrireExpression(char* tampon, int taille, int k, bool chiffrer) {
  if (chiffrer) snprintf(tampon, taille, "(x+%d)%%26", k);
  else snprintf(tampon, taille, "(y-%d)%%26", k);
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

int lirePotentiometre() {
  long somme = 0;
  for (int i = 0; i < NB_LECTURES; i++) somme = somme + analogRead(PIN_POTENTIOMETRE);
  return somme / NB_LECTURES;
}

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherLeds() {
  digitalWrite(PIN_LED_VERTE, modeChiffrer ? HIGH : LOW);
  digitalWrite(PIN_LED_ROUGE, modeChiffrer ? LOW : HIGH);
}

// Écran "clé + expression" : ligne 1 = mode et clé, ligne 2 = expression littérale.
void afficherCleEtExpression() {
  char texte[24];
  char expression[16];
  ecrireExpression(expression, sizeof(expression), cle, modeChiffrer);
  snprintf(texte, sizeof(texte), "%s k=%d", modeChiffrer ? "CHIFFRER" : "DECHIFFRER", cle);
  ecrireLigne(0, texte);
  ecrireLigne(1, expression);
}

// Écran "résultat" : ligne 1 = rappel, ligne 2 = le message (qui défile s'il est long).
void afficherResultat() {
  char fenetre[17];
  int longueur = strlen(resultat);
  if (longueur <= 16) {
    ecrireLigne(1, resultat);
  } else {
    // Défilement : on affiche 16 caractères à partir de "decalageDefilement", en bouclant sur le message + 3 espaces.
    int tourComplet = longueur + 3;
    for (int i = 0; i < 16; i++) {
      int position = (decalageDefilement + i) % tourComplet;
      fenetre[i] = (position < longueur) ? resultat[position] : ' ';
    }
    fenetre[16] = '\0';
    ecrireLigne(1, fenetre);
  }
}

void afficherEcran() {
  if (resultatAffiche) {
    char texte[24];
    snprintf(texte, sizeof(texte), "%s k=%d :", modeChiffrer ? "CHIFFRE" : "DECHIFFRE", cle);
    ecrireLigne(0, texte);
    afficherResultat();
  } else {
    afficherCleEtExpression();
  }
}

// Traite un message complet : détail lettre par lettre dans le Moniteur Série, puis résultat.
void traiterSaisie() {
  // 1. On passe tout en majuscules (on garde les lettres, la ponctuation et les espaces tels quels).
  for (int i = 0; i < tailleSaisie; i++) saisie[i] = enMajuscule(saisie[i]);
  saisie[tailleSaisie] = '\0';

  Serial.println();
  Serial.print(modeChiffrer ? "CHIFFREMENT" : "DECHIFFREMENT");
  Serial.print(" avec k = ");
  Serial.print(cle);
  Serial.print("   formule : ");
  char expression[16];
  ecrireExpression(expression, sizeof(expression), cle, modeChiffrer);
  Serial.println(expression);
  Serial.print("Message : ");
  Serial.println(saisie);

  // 2. Détail du calcul lettre par lettre (pour comprendre !).
  for (int i = 0; i < tailleSaisie; i++) {
    char c = saisie[i];
    if (!estLettre(c)) {
      Serial.print("'");
      Serial.print(c);
      Serial.println("' n'est pas une lettre A-Z : conserve");
      continue;
    }
    int rang = rangDeLaLettre(c);
    Serial.print(c);
    if (modeChiffrer) {
      int somme = rang + cle;
      Serial.print(" (x=");
      Serial.print(rang);
      Serial.print(") + ");
      Serial.print(cle);
      Serial.print(" = ");
      Serial.print(somme);
      if (somme >= TAILLE_ALPHABET) {                // on a dépassé Z : on repart de A
        Serial.print(" -> ");
        Serial.print(somme);
        Serial.print(" mod 26 = ");
        Serial.print(somme % TAILLE_ALPHABET);
      }
    } else {
      int difference = rang - cle;
      Serial.print(" (y=");
      Serial.print(rang);
      Serial.print(") - ");
      Serial.print(cle);
      Serial.print(" = ");
      Serial.print(difference);
      if (difference < 0) {                          // on est passé avant A : on repart de Z
        Serial.print(" -> ");
        Serial.print(difference);
        Serial.print(" + 26 = ");
        Serial.print(difference + TAILLE_ALPHABET);
      }
    }
    Serial.print(" -> ");
    Serial.println(decalerCaractere(c, cle, modeChiffrer));
  }

  // 3. Résultat final.
  transformerMessage(saisie, resultat, cle, modeChiffrer);
  Serial.print("Resultat : ");
  Serial.println(resultat);

  resultatAffiche = true;
  decalageDefilement = 0;
  dernierDefilementMs = millis();
  redessiner = true;
}

// Lit les caractères tapés dans le Moniteur Série, sans bloquer.
// Un message se termine quand on appuie sur Entrée (caractère '\n' ou '\r').
void lireMoniteurSerie() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (tailleSaisie > 0) {
        traiterSaisie();
        tailleSaisie = 0;
        messageTropLong = false;
      }
    } else if (tailleSaisie < TAILLE_MAX_MESSAGE) {
      saisie[tailleSaisie] = c;
      tailleSaisie = tailleSaisie + 1;
    } else if (!messageTropLong) {
      messageTropLong = true;
      Serial.println("Message trop long : seuls les 64 premiers caracteres sont gardes.");
    }
  }
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON_MODE, INPUT);       // la résistance 10 kohms vers GND est sur la breadboard
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  ecran.init();
  ecran.backlight();
  brutStable = lirePotentiometre();
  cle = potentiometreVersCle(brutStable);
  resultat[0] = '\0';
  afficherLeds();
  afficherEcran();
  Serial.println("Machine de Cesar. Tourne le potentiometre (cle k), appuie sur le bouton (mode),");
  Serial.println("puis tape un message ici et appuie sur Entree.");
}

void loop() {
  unsigned long maintenantMs = millis();

  // Bouton : appuyé = HIGH (résistance pull-down).
  int bouton = digitalRead(PIN_BOUTON_MODE);
  if (bouton == HIGH && boutonPrecedent == LOW && maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    dernierAppuiMs = maintenantMs;
    modeChiffrer = !modeChiffrer;
    resultatAffiche = false;             // on revient à l'écran clé + expression
    afficherLeds();
    redessiner = true;
  }
  boutonPrecedent = bouton;

  // 1. ATTENTE puis 2. ACTION : le potentiomètre est lu toutes les 50 ms.
  if (maintenantMs - derniereLectureMs >= PERIODE_LECTURE_MS) {
    derniereLectureMs = maintenantMs;
    int brut = lirePotentiometre();
    int ecart = brut - brutStable;
    if (ecart < 0) ecart = -ecart;
    if (ecart > ZONE_MORTE) {
      brutStable = brut;
      int nouvelleCle = potentiometreVersCle(brutStable);
      if (nouvelleCle != cle) {
        cle = nouvelleCle;
        resultatAffiche = false;         // la clé a changé : l'ancien résultat n'est plus valable
        redessiner = true;
      }
    }
  }

  // 3. TRAITEMENT : on lit ce que l'élève tape dans le Moniteur Série.
  lireMoniteurSerie();

  // 4. RÉSULTAT : défilement du résultat s'il est long, et rafraîchissement de l'écran.
  if (resultatAffiche && strlen(resultat) > 16 && maintenantMs - dernierDefilementMs >= VITESSE_DEFILEMENT_MS) {
    dernierDefilementMs = maintenantMs;
    decalageDefilement = decalageDefilement + 1;
    redessiner = true;
  }
  if (redessiner) {
    redessiner = false;
    afficherEcran();
  }
}
