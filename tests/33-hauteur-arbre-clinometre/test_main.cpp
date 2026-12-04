// Tests unitaires du TP 33 - Hauteur d'un arbre (MPU-6050 et HC-SR04 simulés).
#include "Arduino.h"
#include "Wire.h"
#include "LiquidCrystal_I2C.h"
#include "../../33-hauteur-arbre-clinometre/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 50) { mockMillis += 50; loop(); } }
static void reg(int index, double g) { int16_t v = (int16_t)lround(g * UNITES_PAR_G); mockWireRegistres[index] = (v >> 8) & 0xFF; mockWireRegistres[index + 1] = v & 0xFF; }
// Vise avec une élévation de "angle" degrés : la pesanteur se projette sur l'axe de visée x (sin) et sur z (cos).
static void viser(double angleDeg) { reg(0, sin(angleDeg * M_PI / 180)); reg(2, 0); reg(4, cos(angleDeg * M_PI / 180)); avancer(300); }
static void arbreADistance(double cm) { mockPulseDuree = (cm <= 0) ? 0 : (unsigned long)(cm * 2.0 / VITESSE_SON_CM_PAR_US); }
static void valider() { mockEtatBroche[PIN_BOUTON] = LOW; avancer(100); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(400); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear(); mockPulseDuree = 0; mockWireCapteurAbsent = false; mockWireNbEcritures = 0;
  etape = ETAPE_DISTANCE; elevationDeg = 0; distanceCm = -1; distanceMemoriseeM = 0; angleSommetDeg = 0; hauteurArbreM = 0; mpuOk = true;
  messageTemporaire = ""; boutonPrecedent = HIGH; dernierAppuiMs = 0; dernierAffichageMs = 0;
  ecran.clear(); setup(); arbreADistance(300); viser(0);
}

static void test_elevation() {
  VERIFIER(PROCHE(elevationDegres(0, 0, 1), 0.0, 1e-4), "a plat : 0 degre");
  VERIFIER(PROCHE(elevationDegres(0.5, 0, 0.866), 30.0, 0.05), "30 degres");
  VERIFIER(PROCHE(elevationDegres(0.7071, 0, 0.7071), 45.0, 0.05), "45 degres");
  VERIFIER(PROCHE(elevationDegres(1, 0, 0), 90.0, 0.05), "vertical : 90 degres");
  VERIFIER(PROCHE(elevationDegres(-0.5, 0, 0.866), -30.0, 0.05), "vers le bas : negatif");
  VERIFIER(PROCHE(elevationDegres(0.5, 0.3, 0.8), elevationDegres(0.5, 0.3, 0.8), 0), "stable");
  VERIFIER(elevationDegres(0, 0, 0) == 0.0 && PROCHE(elevationDegres(1.2, 0, 0), 90.0, 1e-3), "mesures absurdes");
}
static void test_hauteur() {
  VERIFIER(PROCHE(hauteurObjetM(10, 45, 1.5), 11.5, 1e-3), "d = 10 m, 45 deg : 10 + 1,5 m");
  VERIFIER(PROCHE(hauteurObjetM(10, 0, 1.5), 1.5, 1e-4), "angle nul : hauteur des yeux");
  VERIFIER(PROCHE(hauteurObjetM(8, 60, 1.6), 8 * 1.7320508 + 1.6, 1e-3), "60 degres : racine de 3");
  VERIFIER(PROCHE(hauteurObjetM(20, 30, 1.5), 20 * 0.57735 + 1.5, 1e-3), "30 degres");
  VERIFIER(hauteurObjetM(10, 50, 1.5) > hauteurObjetM(10, 40, 1.5), "plus l'angle est grand, plus c'est haut");
}
static void test_distanceEtValidation() {
  VERIFIER(dureeVersDistanceCm(0) == -1.0 && PROCHE(dureeVersDistanceCm(5831), 100, 0.1), "duree -> distance");
  VERIFIER(distanceUtilisable(30) && distanceUtilisable(400) && !distanceUtilisable(29) && !distanceUtilisable(401) && !distanceUtilisable(-1), "plage utile");
  VERIFIER(viseeHorizontale(0) && viseeHorizontale(4.9) && viseeHorizontale(-5) && !viseeHorizontale(6) && !viseeHorizontale(-6), "horizontale");
  VERIFIER(angleSommetValable(5) && angleSommetValable(60) && angleSommetValable(85) && !angleSommetValable(4) && !angleSommetValable(90), "angle du sommet");
  VERIFIER(assembler16Bits(0x40, 0) == 16384 && assembler16Bits(0xFF, 0xFF) == -1, "assemblage 16 bits");
}
static void test_setup() {
  reinit();
  VERIFIER(mockWireNbEcritures >= 2 && mockWireEcritures[0] == REGISTRE_ALIMENTATION, "MPU reveille");
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP && mockModeBroche[PIN_TRIG] == OUTPUT && mockModeBroche[PIN_ECHO] == INPUT, "modes");
  VERIFIER(ecran.lignes[0].find("1) Vise le tronc") == 0 && ecran.lignes[1].find("a=0 d=300cm") == 0, "ecran etape 1 : angle et distance en direct");
}
static void test_mesureComplete() {
  reinit(); viser(0); arbreADistance(800);                 // arbre a 8 m... hors portee : on se place a 4 m
  arbreADistance(380);
  viser(0); valider();
  VERIFIER(etape == ETAPE_SOMMET && PROCHE(distanceMemoriseeM, 3.8, 0.02), "distance memorisee : 3,8 m");
  VERIFIER(mockSerialSortie.find("Distance a l'arbre : 3.80 m") != std::string::npos, "serie");
  viser(70);
  VERIFIER(ecran.lignes[0].find("2) Vise le haut") == 0 && ecran.lignes[1].find("angle=70") == 0, "ecran etape 2 : angle en direct");
  valider();
  VERIFIER(etape == ETAPE_RESULTAT && PROCHE(angleSommetDeg, 70.0, 0.1), "angle du sommet : 70 degres");
  float attendu = 3.8 * tan(70 * M_PI / 180) + 1.5;
  VERIFIER(PROCHE(hauteurArbreM, attendu, 0.05), "hauteur = 3,8 x tan(70) + 1,5 = 11,9 m");
  VERIFIER(ecran.lignes[0].find("Hauteur:11.9 m") == 0 && ecran.lignes[1].find("d=3.8m a=70deg") == 0, "ecran resultat");
  VERIFIER(mockSerialSortie.find("Hauteur = 3.80 x tan(70.0) + 1.50 = 11.9 m") != std::string::npos, "serie : calcul complet");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_pasHorizontal() {
  reinit(); arbreADistance(300); viser(15); valider();
  VERIFIER(etape == ETAPE_DISTANCE, "refuse si on ne vise pas a l'horizontale");
  VERIFIER(ecran.lignes[0].find("Vise l'horizont.") == 0, "message");
  avancer(2500);
  VERIFIER(ecran.lignes[0].find("1) Vise le tronc") == 0, "le message disparait");
}
static void test_arbreHorsPortee() {
  reinit(); arbreADistance(0); viser(0); valider();
  VERIFIER(etape == ETAPE_DISTANCE && ecran.lignes[0].find("Hors de portee") == 0, "pas d'echo : refuse");
  arbreADistance(20); valider();
  VERIFIER(etape == ETAPE_DISTANCE, "trop pres (20 cm) : refuse");
}
static void test_sommetMalVise() {
  reinit(); arbreADistance(250); viser(0); valider();
  viser(2); valider();
  VERIFIER(etape == ETAPE_SOMMET && ecran.lignes[0].find("Vise le sommet") == 0, "angle trop petit : refuse");
  viser(88); valider();
  VERIFIER(etape == ETAPE_SOMMET, "angle trop grand : refuse");
}
static void test_plusieursArbres() {
  struct Cas { double distCm; double angle; double attenduM; };
  Cas cas[] = {{300, 45, 3.0 + 1.5}, {250, 60, 2.5 * 1.7320508 + 1.5}, {350, 30, 3.5 * 0.57735 + 1.5}};
  for (auto& c : cas) {
    reinit(); arbreADistance(c.distCm); viser(0); valider(); viser(c.angle); valider();
    VERIFIER(PROCHE(hauteurArbreM, c.attenduM, 0.1), "hauteur calculee");
  }
}
static void test_recommencer() {
  reinit(); arbreADistance(300); viser(0); valider(); viser(50); valider();
  valider();
  VERIFIER(etape == ETAPE_DISTANCE && ecran.lignes[0].find("1) Vise le tronc") == 0, "un appui dans le resultat recommence");
}
static void test_mpuAbsent() {
  reinit(); mockWireCapteurAbsent = true; avancer(500);
  VERIFIER(!mpuOk && ecran.lignes[0].find("MPU-6050 absent") == 0, "MPU absent : message");
  mockWireCapteurAbsent = false; viser(0);
  VERIFIER(mpuOk && ecran.lignes[0].find("1) Vise le tronc") == 0, "retour a la normale");
}
static void test_tremblements() {
  reinit(); arbreADistance(300); viser(0);
  // la main tremble : l'angle oscille de +-1 degre autour de 60 : la moyenne de 10 mesures donne ~60
  viser(0); valider();
  float somme = 0; int n = 0;
  for (int i = 0; i < 10; i++) { viser(60 + (i % 2 ? 1 : -1)); somme += elevationDeg; n++; }
  VERIFIER(PROCHE(somme / n, 60.0, 1.2), "moyenne autour de 60 degres");
}

int main() {
  test_elevation(); test_hauteur(); test_distanceEtValidation(); test_setup(); test_mesureComplete(); test_pasHorizontal();
  test_arbreHorsPortee(); test_sommetMalVise(); test_plusieursArbres(); test_recommencer(); test_mpuAbsent(); test_tremblements();
  printf("TP33 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
