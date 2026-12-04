// Tests unitaires du TP 05 - Compteur de visites (capteur et écran simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../05-compteur-visites/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void obstacleA(float cm) { mockPulseDuree = (cm <= 0) ? 0 : (unsigned long)(cm * 2.0 / VITESSE_SON_CM_PAR_US); }
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockMillis = 0; mockSerialSortie.clear();
  distanceReferenceCm = 0; sommeCalibration = 0; nbMesuresCalibration = 0; calibrationFinie = false;
  personnePresente = false; nbVisiteurs = 0; dernierPassageMs = 0; derniereMesureMs = 0;
  dernierAffichageMs = 0; boutonRazPrecedent = LOW;
  messageCalibrationAffiche = false; dernierNbAffiche = -1; derniereMoyenneAffichee = -1;
  ecran.clear();
  obstacleA(150);                       // couloir vide : le mur est à 150 cm
  setup();
  avancer(2000);                        // calibration
}
static void passage(unsigned long dureeMs, float cm = 60) {   // quelqu'un traverse
  obstacleA(cm); avancer(dureeMs); obstacleA(150); avancer(600);
}

static void test_conversion() {
  VERIFIER(dureeVersDistanceCm(0) == -1.0, "pas d'echo");
  VERIFIER(PROCHE(dureeVersDistanceCm(5831), 100, 0.1), "100 cm");
}
static void test_presence() {
  VERIFIER(quelquUnEstLa(60, 150), "60 cm vs mur a 150 : present");
  VERIFIER(!quelquUnEstLa(150, 150), "mur : absent");
  VERIFIER(!quelquUnEstLa(125, 150), "125 : dans la marge, absent");
  VERIFIER(quelquUnEstLa(119, 150), "119 : present");
  VERIFIER(!quelquUnEstLa(-1, 150), "mesure ratee : absent");
  VERIFIER(!quelquUnEstLa(1, 150), "mesure absurde : absent");
}
static void test_moyenne() {
  VERIFIER(moyenneParMinute(5, 500) == 0.0, "trop tot");
  VERIFIER(PROCHE(moyenneParMinute(6, 60000), 6.0, 1e-4), "6 en 1 min");
  VERIFIER(PROCHE(moyenneParMinute(3, 30000), 6.0, 1e-4), "3 en 30 s = 6/min");
  VERIFIER(PROCHE(moyenneParMinute(10, 120000), 5.0, 1e-4), "10 en 2 min");
}
static void test_calibration() {
  reinit();
  VERIFIER(calibrationFinie, "calibration finie");
  VERIFIER(PROCHE(distanceReferenceCm, 150, 1.0), "reference = 150 cm");
  VERIFIER(nbVisiteurs == 0, "0 visiteur au depart");
}
static void test_calibrationAffichage() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockMillis = 0; calibrationFinie = false; sommeCalibration = 0; nbMesuresCalibration = 0;
  messageCalibrationAffiche = false; dernierNbAffiche = -1; derniereMoyenneAffichee = -1;
  obstacleA(150); ecran.clear(); setup(); avancer(300);
  VERIFIER(ecran.lignes[0].find("Calibration") != std::string::npos, "ecran : calibration");
}
static void test_unPassage() {
  reinit(); passage(800);
  VERIFIER(nbVisiteurs == 1, "1 passage = 1 visiteur");
  VERIFIER(mockSerialSortie.find("Visiteur numero 1") != std::string::npos, "message serie");
}
static void test_stationnementNeCompteQuUneFois() {
  reinit(); passage(5000);
  VERIFIER(nbVisiteurs == 1, "rester 5 s devant = 1 seul visiteur");
}
static void test_plusieursPassages() {
  reinit();
  for (int i = 0; i < 4; i++) passage(400);
  VERIFIER(nbVisiteurs == 4, "4 passages = 4 visiteurs");
}
static void test_antiDoublon() {
  reinit();
  obstacleA(60); avancer(200);         // arrive
  obstacleA(150); avancer(100);        // part brièvement (100 ms)
  obstacleA(60); avancer(200);         // re-détecté < 0,5 s plus tard : même personne
  VERIFIER(nbVisiteurs == 1, "doublon ignore");
}
static void test_mesureRatee() {
  reinit();
  obstacleA(0); avancer(1000);         // pas d'écho : ne doit rien compter
  VERIFIER(nbVisiteurs == 0, "mesure ratee ignoree");
}
static void test_ecran() {
  reinit(); passage(400); passage(400);
  VERIFIER(ecran.lignes[0].find("Visiteurs: 2") == 0, "ligne 1 : Visiteurs: 2");
  VERIFIER(ecran.lignes[1].find("Moy: ") == 0, "ligne 2 : moyenne");
  VERIFIER(ecran.nbDebordements == 0, "aucun caractere hors des 16 colonnes");
}
static void test_raz() {
  reinit(); passage(400); passage(400);
  VERIFIER(nbVisiteurs == 2, "2 avant RAZ");
  mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; avancer(100); mockEtatBroche[PIN_BOUTON_RAZ] = LOW; avancer(100);
  VERIFIER(nbVisiteurs == 0, "RAZ remet a 0");
  passage(400);
  VERIFIER(nbVisiteurs == 1, "recompte apres RAZ");
}
static void test_moyenneAffichee() {
  reinit();
  for (int i = 0; i < 3; i++) { passage(400); avancer(9000); }   // ~3 visiteurs en ~35 s
  float attendu = moyenneParMinute(3, mockMillis - debutProgrammeMs);
  float affichee = -1;
  sscanf(ecran.lignes[1].c_str(), "Moy: %f/min", &affichee);
  VERIFIER(PROCHE(affichee, attendu, 0.3), "moyenne affichee proche du calcul");
  VERIFIER(attendu > 4.0 && attendu < 6.0, "ordre de grandeur ~5/min");
}

int main() {
  test_conversion(); test_presence(); test_moyenne(); test_calibration(); test_calibrationAffichage();
  test_unPassage(); test_stationnementNeCompteQuUneFois(); test_plusieursPassages();
  test_antiDoublon(); test_mesureRatee(); test_ecran(); test_raz(); test_moyenneAffichee();
  printf("TP05 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
