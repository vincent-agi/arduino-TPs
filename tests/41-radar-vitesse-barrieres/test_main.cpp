// Tests unitaires du TP 41 - Radar de vitesse à 2 barrières (infrarouges simulées).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../41-radar-vitesse-barrieres/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t++) { mockMillis += 1; loop(); } }
// Quelqu'un passe a "vitesseKmh" : il coupe la barriere "premiere" (A ou B), puis l'autre apres le temps de parcours.
static void passage(double vitesseKmh, bool deAversB = true) {
  double tempsMs = DISTANCE_BARRIERES_M / (vitesseKmh / 3.6) * 1000.0;
  int p1 = deAversB ? PIN_BARRIERE_A : PIN_BARRIERE_B, p2 = deAversB ? PIN_BARRIERE_B : PIN_BARRIERE_A;
  mockEtatBroche[p1] = LOW; avancer(60); mockEtatBroche[p1] = HIGH;     // la personne coupe le 1er faisceau (60 ms)
  avancer((unsigned long)(tempsMs - 60));
  mockEtatBroche[p2] = LOW; avancer(60); mockEtatBroche[p2] = HIGH;
  avancer(1000);
}

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = HIGH;
  mockMillis = 100000; mockMicrosExtra = 0; mockSerialSortie.clear();
  etat = ETAT_ATTENTE; precedentA = precedentB = HIGH; dernierBordAUs = dernierBordBUs = 0; derniereVitesseKmh = 0; vitesseMaxKmh = 0;
  sommeVitesses = 0; nbPassages = 0; sensAller = true; messageErreur = ""; boutonPrecedent = HIGH; dernierAppuiMs = 0; redessiner = true;
  ecran.clear(); setup(); avancer(100);
}

static void test_calculs() {
  VERIFIER(PROCHE(vitesseMetresParSeconde(2.0, 500000), 4.0, 1e-4), "2 m en 0,5 s = 4 m/s");
  VERIFIER(PROCHE(vitesseMetresParSeconde(2.0, 1000000), 2.0, 1e-4) && vitesseMetresParSeconde(2.0, 0) == 0.0, "2 m en 1 s");
  VERIFIER(PROCHE(msVersKmh(1.0), 3.6, 1e-6) && PROCHE(msVersKmh(10.0), 36.0, 1e-5) && PROCHE(msVersKmh(27.78), 100.0, 0.01), "m/s -> km/h");
  VERIFIER(mesurePlausible(500000, 14.4) && !mesurePlausible(5000, 100) && !mesurePlausible(6000000, 1) && !mesurePlausible(100000, 200), "plausibilite");
  VERIFIER(PROCHE(vitesseMoyenne(30, 3), 10.0, 1e-4) && vitesseMoyenne(10, 0) == 0.0, "moyenne");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BARRIERE_A] == INPUT_PULLUP && mockModeBroche[PIN_BARRIERE_B] == INPUT_PULLUP && mockModeBroche[PIN_BOUTON_RAZ] == INPUT_PULLUP, "entrees en pull-up");
  VERIFIER(ecran.lignes[0].find("Radar pret") == 0 && ecran.lignes[1].find("Distance 2.0 m") == 0, "ecran initial");
}
static void test_marche() {
  reinit(); passage(5.0);                                // marche normale : 2 m en 1,44 s
  VERIFIER(nbPassages == 1 && PROCHE(derniereVitesseKmh, 5.0, 0.4), "5 km/h mesures");
  VERIFIER(ecran.lignes[0].find("5.") == 0 && ecran.lignes[0].find("km/h >>") != std::string::npos, "ecran : vitesse et sens");
  VERIFIER(mockSerialSortie.find("Passage 1 : 2.00 m en") != std::string::npos && mockSerialSortie.find("A vers B") != std::string::npos, "serie");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_plusieursVitesses() {
  double vitesses[] = {3.0, 7.0, 12.0, 20.0, 35.0};
  for (double v : vitesses) { reinit(); passage(v); VERIFIER(PROCHE(derniereVitesseKmh, v, v * 0.12 + 0.3), "vitesse mesuree"); }
}
static void test_sens() {
  reinit(); passage(8.0, false);
  VERIFIER(nbPassages == 1 && !sensAller && ecran.lignes[0].find("<<") != std::string::npos, "sens retour : B vers A");
  VERIFIER(mockSerialSortie.find("B vers A") != std::string::npos, "serie");
}
static void test_recordEtMoyenne() {
  reinit(); passage(5.0); passage(12.0); passage(8.0);
  VERIFIER(nbPassages == 3, "3 passages");
  VERIFIER(PROCHE(vitesseMaxKmh, 12.0, 1.0), "record = 12 km/h");
  VERIFIER(PROCHE(vitesseMoyenne(sommeVitesses, nbPassages), (5.0 + 12.0 + 8.0) / 3, 1.0), "moyenne");
  VERIFIER(ecran.lignes[1].find("Max 12.") == 0 || ecran.lignes[1].find("Max 11.") == 0 || ecran.lignes[1].find("Max 13.") == 0, "ecran : max");
  VERIFIER(ecran.lignes[1].find("N=3") != std::string::npos && ecran.nbDebordements == 0, "ecran : nombre de passages");
}
static void test_premiereBarriereSeule() {
  reinit();
  mockEtatBroche[PIN_BARRIERE_A] = LOW; avancer(100); mockEtatBroche[PIN_BARRIERE_A] = HIGH;
  avancer(5200);
  VERIFIER(nbPassages == 0 && etat == ETAT_ATTENTE, "2e barriere jamais coupee : abandon");
  VERIFIER(ecran.lignes[0].find("Pas de 2e barriere") == 0 || ecran.lignes[0].find("Pas de 2e barrie") == 0, "message d'erreur");
  avancer(3000);
  VERIFIER(ecran.lignes[0].find("Radar pret") == 0, "retour a l'ecran initial");
}
static void test_parasite() {
  reinit();
  mockEtatBroche[PIN_BARRIERE_A] = LOW; avancer(30); mockEtatBroche[PIN_BARRIERE_A] = HIGH; avancer(5);
  mockEtatBroche[PIN_BARRIERE_B] = LOW; avancer(30); mockEtatBroche[PIN_BARRIERE_B] = HIGH;
  avancer(500);
  VERIFIER(nbPassages == 0, "2 barrieres coupees a moins de 10 ms d'intervalle : parasite");
}
static void test_vitesseImpossible() {
  reinit();
  mockEtatBroche[PIN_BARRIERE_A] = LOW; avancer(12);          // la 2e barriere est coupee 12 ms apres : 2 m en 12 ms = 600 km/h !
  mockEtatBroche[PIN_BARRIERE_B] = LOW; avancer(50);
  mockEtatBroche[PIN_BARRIERE_A] = HIGH; mockEtatBroche[PIN_BARRIERE_B] = HIGH;
  avancer(500);
  VERIFIER(nbPassages == 0, "vitesse absurde ignoree");
  VERIFIER(ecran.lignes[0].find("Mesure invalide") == 0 || ecran.lignes[0].find("Radar pret") == 0, "message ou retour a l'ecran initial");
}
static void test_rebondsDuFaisceau() {
  reinit();
  mockEtatBroche[PIN_BARRIERE_A] = LOW; avancer(2); mockEtatBroche[PIN_BARRIERE_A] = HIGH; avancer(2);
  mockEtatBroche[PIN_BARRIERE_A] = LOW; avancer(2); mockEtatBroche[PIN_BARRIERE_A] = HIGH; avancer(300);
  mockEtatBroche[PIN_BARRIERE_B] = LOW; avancer(60); mockEtatBroche[PIN_BARRIERE_B] = HIGH; avancer(1000);
  VERIFIER(nbPassages == 1, "rebonds de moins de 20 ms : 1 seul passage");
}
static void test_faisceauMaintenuCoupe() {
  reinit();
  mockEtatBroche[PIN_BARRIERE_A] = LOW; avancer(500);        // quelqu'un s'arrete dans le faisceau
  mockEtatBroche[PIN_BARRIERE_B] = LOW; avancer(60); mockEtatBroche[PIN_BARRIERE_B] = HIGH;
  avancer(1000);
  VERIFIER(nbPassages == 1, "un faisceau maintenu coupe ne declenche qu'une fois");
}
static void test_pauseEntreMesures() {
  reinit(); passage(6.0);
  long n = nbPassages;
  mockEtatBroche[PIN_BARRIERE_A] = LOW; avancer(60); mockEtatBroche[PIN_BARRIERE_A] = HIGH;   // un traineur coupe A pendant la pause
  VERIFIER(nbPassages == n, "rien pendant la pause");
}
static void test_raz() {
  reinit(); passage(6.0); passage(9.0);
  mockEtatBroche[PIN_BOUTON_RAZ] = LOW; avancer(100); mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; avancer(500);
  VERIFIER(nbPassages == 0 && vitesseMaxKmh == 0.0 && ecran.lignes[0].find("Radar pret") == 0, "RAZ des records");
}

int main() {
  test_calculs(); test_setup(); test_marche(); test_plusieursVitesses(); test_sens(); test_recordEtMoyenne();
  test_premiereBarriereSeule(); test_parasite(); test_vitesseImpossible(); test_rebondsDuFaisceau();
  test_faisceauMaintenuCoupe(); test_pauseEntreMesures(); test_raz();
  printf("TP41 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
