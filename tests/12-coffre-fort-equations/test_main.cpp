// Tests unitaires du TP 12 - Coffre-fort à équations (potentiomètre, bouton, servo et écran simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "Servo.h"
#include "../../12-coffre-fort-equations/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 5) { mockMillis += 5; loop(); } }
// Position du potentiomètre qui donne la valeur x (au milieu de la "tranche" de x)
static void regler(int x) { mockEtatBroche[PIN_POTENTIOMETRE] = (int)((x * 1024L + 512) / (VALEUR_MAX + 1)); avancer(50); }
static void valider() { mockEtatBroche[PIN_BOUTON] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(300); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH; mockEtatBroche[PIN_POTENTIOMETRE] = 0;
  mockMillis = 1000; mockSerialSortie.clear();
  boutonPrecedent = HIGH; dernierAppuiMs = 0;
  derniereLigne[0][0] = derniereLigne[1][0] = '\0';
  ecran.clear(); verrou.angle = -1;
  srand(42);
  setup();
}
static void resoudre() { regler(solution); valider(); }
static void faussePiste() { regler(solution == 0 ? 1 : solution - 1); valider(); }

static void test_potentiometre() {
  VERIFIER(potentiometreVersValeur(0) == 0, "0 -> 0");
  VERIFIER(potentiometreVersValeur(1023) == 20, "1023 -> 20");
  VERIFIER(potentiometreVersValeur(512) == 10, "milieu -> 10");
  VERIFIER(potentiometreVersValeur(-5) == 0 && potentiometreVersValeur(2000) == 20, "bornes");
  int precedent = 0;
  for (int b = 0; b <= 1023; b++) { int v = potentiometreVersValeur(b); if (v < precedent) { VERIFIER(false, "croissant"); } precedent = v; }
  int effectifs[21] = {0};
  for (int b = 0; b <= 1023; b++) effectifs[potentiometreVersValeur(b)]++;
  bool equilibre = true;
  for (int v = 0; v <= 20; v++) if (effectifs[v] < 48 || effectifs[v] > 49) equilibre = false;
  VERIFIER(equilibre, "21 valeurs possibles, chacune ~48-49 positions : toutes atteignables et equitables");
}
static void test_equations() {
  construireEquation(1, 7, 5, 8);
  VERIFIER(coeffA == 1 && termeB == 5 && resultatC == 13 && solution == 8, "niveau 1 : x+5=13");
  char t[17]; texteEquation(t, sizeof(t));
  VERIFIER(strcmp(t, "x+5=13") == 0, "texte niveau 1");
  construireEquation(2, 4, 9, 6);
  VERIFIER(termeB == 0 && resultatC == 24, "niveau 2 : 4x=24");
  texteEquation(t, sizeof(t)); VERIFIER(strcmp(t, "4x=24") == 0, "texte niveau 2");
  construireEquation(3, 3, 5, 5);
  VERIFIER(resultatC == 20, "niveau 3 : 3x+5=20");
  texteEquation(t, sizeof(t)); VERIFIER(strcmp(t, "3x+5=20") == 0, "texte niveau 3");
  VERIFIER(estBonneReponse(5) && !estBonneReponse(4) && !estBonneReponse(6), "solution unique");
}
static void test_tirage() {
  srand(5);
  for (int niv = 1; niv <= 3; niv++) {
    for (int i = 0; i < 500; i++) {
      tirerEquation(niv);
      VERIFIER(solution >= 1 && solution <= 19, "solution entre 1 et 19");
      VERIFIER(estBonneReponse(solution), "la solution est bonne");
      VERIFIER(coeffA >= 1 && coeffA <= 9 && termeB >= 0 && termeB <= 20, "coefficients raisonnables");
      char t[17]; texteEquation(t, sizeof(t));
      VERIFIER(strlen(t) <= 14, "equation courte pour l'ecran");
      int nb = 0; for (int v = 0; v <= VALEUR_MAX; v++) if (estBonneReponse(v)) nb++;
      VERIFIER(nb == 1, "exactement une solution entre 0 et 20");
    }
  }
}
static void test_setup() {
  reinit();
  VERIFIER(verrou.attache && verrou.broche == PIN_SERVO, "servo attache");
  VERIFIER(verrou.angle == ANGLE_FERME, "verrou ferme");
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP, "bouton en pull-up");
  VERIFIER(ecran.lignes[0].find("1/3  ") == 0, "equation 1 affichee");
  VERIFIER(etat == ETAT_JEU && niveau == 1, "etat jeu niveau 1");
}
static void test_affichageDeX() {
  reinit(); regler(7);
  VERIFIER(ecran.lignes[1].find("x = 7") == 0, "x = 7 a l'ecran");
  regler(13);
  VERIFIER(ecran.lignes[1].find("x = 13") == 0, "x = 13");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_zoneMorte() {
  reinit(); regler(10); int avant = valeurChoisie;
  int brut = mockEtatBroche[PIN_POTENTIOMETRE];
  for (int i = 0; i < 200; i++) { mockEtatBroche[PIN_POTENTIOMETRE] = brut + (i % 2 ? 3 : -3); avancer(5); }
  VERIFIER(valeurChoisie == avant, "petit tremblement ignore");
}
static void test_scenarioVictoire() {
  reinit();
  for (int n = 1; n <= 3; n++) {
    VERIFIER(niveau == n, "bon niveau");
    VERIFIER(verrou.angle == ANGLE_FERME, "verrou ferme pendant le jeu");
    resoudre();
    VERIFIER(ecran.lignes[1].find("Bravo") == 0, "message bravo");
    avancer(1700);
  }
  VERIFIER(etat == ETAT_OUVERT, "coffre ouvert");
  VERIFIER(verrou.angle == ANGLE_OUVERT, "servo a 90 degres");
  VERIFIER(ecran.lignes[0].find("COFFRE OUVERT") == 0, "message ouvert");
  VERIFIER(mockSerialSortie.find("COFFRE OUVERT") != std::string::npos, "message serie");
  avancer(6200);
  VERIFIER(etat == ETAT_JEU && niveau == 1 && verrou.angle == ANGLE_FERME, "referme et recommence");
}
static void test_mauvaiseReponse() {
  reinit();
  faussePiste();
  VERIFIER(ecran.lignes[1].find("Faux! Erreur 1/3") == 0, "message faux");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  avancer(1700);
  VERIFIER(etat == ETAT_JEU && niveau == 1, "on reessaie le meme niveau");
  VERIFIER(verrou.angle == ANGLE_FERME, "verrou ferme");
}
static void test_blocage() {
  reinit();
  for (int i = 0; i < 3; i++) { faussePiste(); avancer(1700); }
  VERIFIER(etat == ETAT_BLOQUE, "bloque apres 3 erreurs");
  VERIFIER(ecran.lignes[0].find("COFFRE BLOQUE") == 0, "message bloque");
  VERIFIER(ecran.lignes[1].find("Attends 10 s") == 0 || ecran.lignes[1].find("Attends 9 s") == 0, "compte a rebours");
  regler(solution); valider();                      // pendant le blocage : le bouton ne fait rien
  VERIFIER(etat == ETAT_BLOQUE && verrou.angle == ANGLE_FERME, "bouton inactif pendant le blocage");
  avancer(10500);
  VERIFIER(etat == ETAT_JEU && niveau == 1 && nbErreurs == 0, "redemarrage apres blocage");
}
static void test_erreursEtReussite() {
  reinit();
  faussePiste(); avancer(1700); resoudre(); avancer(1700);
  VERIFIER(niveau == 2 && nbErreurs == 1, "niveau 2 avec 1 erreur memorisee");
  faussePiste(); avancer(1700); faussePiste(); avancer(1700);
  VERIFIER(etat == ETAT_BLOQUE, "les erreurs s'accumulent sur toute la partie");
}
static void test_boutonMaintenu() {
  reinit(); regler(solution == 0 ? 1 : solution - 1);
  mockEtatBroche[PIN_BOUTON] = LOW; avancer(5000);
  VERIFIER(nbErreurs == 1, "bouton maintenu = une seule validation");
}
static void test_nouvelleEquationAChaquePartie() {
  reinit();
  for (int n = 0; n < 3; n++) { resoudre(); avancer(1700); }
  avancer(6200);


  VERIFIER(estBonneReponse(solution), "equation valide apres redemarrage");
}

int main() {
  test_potentiometre(); test_equations(); test_tirage(); test_setup(); test_affichageDeX(); test_zoneMorte();
  test_scenarioVictoire(); test_mauvaiseReponse(); test_blocage(); test_erreursEtReussite();
  test_boutonMaintenu(); test_nouvelleEquationAChaquePartie();
  printf("TP12 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
