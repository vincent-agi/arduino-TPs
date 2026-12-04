// Tests unitaires du TP 08 - Sonar de Thalès et Pythagore.
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../08-thales-sonar/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void obstacleA(float cm) { mockPulseDuree = (cm <= 0) ? 0 : (unsigned long)(cm * 2.0 / VITESSE_SON_CM_PAR_US); }
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
static void appuyer(int pin) { mockEtatBroche[pin] = LOW; avancer(50); mockEtatBroche[pin] = HIGH; avancer(300); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON_MODE] = HIGH; mockEtatBroche[PIN_BOUTON_REPERE] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear();
  modeActuel = MODE_DISTANCE; nbMesures = 0; prochaineCase = 0; distanceCm = -1;
  repereEnregistre = false; distanceRepereCm = 0; modePrecedent = HIGH; reperePrecedent = HIGH;
  dernierAppuiMs = 0; derniereMesureMs = 0; dernierAffichageMs = 0;
  ecran.clear(); obstacleA(100);
  setup();
}

static void test_trigo() {
  VERIFIER(PROCHE(degresVersRadians(180), PI, 1e-6), "180 deg = pi");
  VERIFIER(PROCHE(degresVersRadians(90), PI / 2, 1e-6), "90 deg");
  VERIFIER(PROCHE(distanceHorizontaleCm(100, 45), 70.71, 0.01), "100 cm a 45 : 70,71");
  VERIFIER(PROCHE(hauteurVerticaleCm(100, 45), 70.71, 0.01), "hauteur a 45");
  VERIFIER(PROCHE(distanceHorizontaleCm(100, 60), 50.0, 0.01), "cos 60 = 0,5");
  VERIFIER(PROCHE(hauteurVerticaleCm(100, 30), 50.0, 0.01), "sin 30 = 0,5");
  VERIFIER(PROCHE(hauteurVerticaleCm(100, 90), 100.0, 0.01), "vertical = d");
  VERIFIER(PROCHE(distanceHorizontaleCm(100, 0), 100.0, 0.01), "horizontal = d");
}
static void test_pythagore() {
  VERIFIER(PROCHE(hypotenuseCm(3, 4), 5, 1e-6), "3-4-5");
  VERIFIER(PROCHE(hypotenuseCm(5, 12), 13, 1e-6), "5-12-13");
  for (int a = 10; a < 90; a += 10) {
    float d = 137.0;
    float h = distanceHorizontaleCm(d, a), v = hauteurVerticaleCm(d, a);
    VERIFIER(PROCHE(hypotenuseCm(h, v - HAUTEUR_CAPTEUR_CM), d, 0.01), "Pythagore retrouve d");
  }
}
static void test_thales() {
  VERIFIER(PROCHE(hauteurParThales(50, 70, 140), 100, 1e-4), "d double = hauteur double");
  VERIFIER(PROCHE(hauteurParThales(50, 70, 35), 25, 1e-4), "d moitie = hauteur moitie");
  VERIFIER(PROCHE(hauteurParThales(50, 70, 70), 50, 1e-4), "meme d = meme hauteur");
  VERIFIER(hauteurParThales(50, 0, 70) == -1.0, "sans repere");
}
static void test_mediane() {
  float a[5] = {50, 51, 300, 50, 52};
  VERIFIER(PROCHE(mediane(a, 5), 51, 1e-6), "mediane resiste au parasite");
  float b[5] = {5, 4, 3, 2, 1};
  VERIFIER(PROCHE(mediane(b, 5), 3, 1e-6), "mediane triee a l'envers");
  float c[5] = {10, 20, 0, 0, 0};
  VERIFIER(PROCHE(mediane(c, 2), 15, 1e-6), "nombre pair : moyenne des 2 du milieu");
  VERIFIER(PROCHE(mediane(c, 1), 10, 1e-6), "une seule valeur");
  float d[5] = {3, 1, 2, 0, 0};
  VERIFIER(PROCHE(mediane(d, 3), 2, 1e-6), "3 valeurs");
  VERIFIER(d[0] == 3 && d[1] == 1, "le tableau d'origine n'est pas modifie");
}
static void test_distanceValable() {
  VERIFIER(distanceValable(50) && distanceValable(2) && distanceValable(400), "dans la plage");
  VERIFIER(!distanceValable(1.9) && !distanceValable(401) && !distanceValable(-1), "hors plage");
}
static void test_conversionDuree() {
  VERIFIER(dureeVersDistanceCm(0) == -1.0, "pas d'echo");
  VERIFIER(PROCHE(dureeVersDistanceCm(5831), 100, 0.1), "100 cm");
}
static void test_modeDistance() {
  reinit(); obstacleA(123.4); avancer(1000);
  VERIFIER(PROCHE(distanceCm, 123.4, 0.5), "distance filtree");
  VERIFIER(ecran.lignes[1].find("d = 123.4 cm") == 0 || ecran.lignes[1].find("d = 123.3 cm") == 0, "affichage distance");
}
static void test_changementDeMode() {
  reinit(); obstacleA(100); avancer(600);
  appuyer(PIN_BOUTON_MODE);
  VERIFIER(modeActuel == MODE_PYTHAGORE, "mode 1");
  avancer(500);
  VERIFIER(ecran.lignes[0].find("H:70.7 V:70.7") == 0, "affichage Pythagore a 45");
  VERIFIER(ecran.lignes[1].find("Hyp:100.0 a:45") == 0, "verification hypotenuse");
  appuyer(PIN_BOUTON_MODE);
  VERIFIER(modeActuel == MODE_THALES, "mode 2");
  appuyer(PIN_BOUTON_MODE);
  VERIFIER(modeActuel == MODE_DISTANCE, "retour mode 0");
}
static void test_thalesComplet() {
  reinit(); obstacleA(70.7); avancer(600);
  appuyer(PIN_BOUTON_MODE); appuyer(PIN_BOUTON_MODE);
  VERIFIER(modeActuel == MODE_THALES && !repereEnregistre, "attente du repere");
  VERIFIER(ecran.lignes[0].find("THALES") == 0, "message repere");
  appuyer(PIN_BOUTON_REPERE);                 // le repère (50 cm de haut) est à 70,7 cm
  VERIFIER(repereEnregistre && PROCHE(distanceRepereCm, 70.7, 0.5), "repere enregistre");
  VERIFIER(mockSerialSortie.find("Repere enregistre") != std::string::npos, "message serie");
  obstacleA(141.4); avancer(800);             // 2x plus loin sur la meme direction
  VERIFIER(ecran.lignes[0].find("Haut:100.0") == 0, "hauteur doublee par Thales");
}
static void test_repereIgnoreHorsModeThales() {
  reinit(); obstacleA(70); avancer(600);
  appuyer(PIN_BOUTON_REPERE);
  VERIFIER(!repereEnregistre, "bouton repere inactif hors Thales");
}
static void test_aucunEcho() {
  reinit(); obstacleA(100); avancer(600);
  obstacleA(0); avancer(800);
  VERIFIER(distanceCm == -1.0, "pas de valeur perimee");
  VERIFIER(ecran.lignes[1].find("Aucun echo") == 0, "message aucun echo");
}
static void test_medianeEnDirect() {
  reinit(); obstacleA(100); avancer(800);
  obstacleA(350); avancer(100);               // 1 mesure aberrante
  obstacleA(100); avancer(500);
  VERIFIER(PROCHE(distanceCm, 100, 1.0), "un parasite n'affecte pas la distance");
}
static void test_largeurNombre() {
  VERIFIER(largeurNombre(5.0, 1) == 3, "5.0");
  VERIFIER(largeurNombre(123.4, 1) == 5, "123.4");
  VERIFIER(largeurNombre(99.96, 1) == 5, "99.96 s'arrondit en 100.0");
  VERIFIER(largeurNombre(-7.5, 1) == 4, "-7.5");
  VERIFIER(largeurNombre(45, 0) == 2, "45");
  VERIFIER(largeurNombre(0, 2) == 4, "0.00");
}
static void test_largeurEcran() {
  reinit(); obstacleA(399); avancer(600);
  for (int m = 0; m < 3; m++) {
    avancer(400);
    VERIFIER(ecran.nbDebordements == 0, "aucun caractere hors des 16 colonnes");
    appuyer(PIN_BOUTON_MODE);
  }
}

int main() {
  test_trigo(); test_pythagore(); test_thales(); test_mediane(); test_distanceValable(); test_largeurNombre();
  test_conversionDuree(); test_modeDistance(); test_changementDeMode(); test_thalesComplet();
  test_repereIgnoreHorsModeThales(); test_aucunEcho(); test_medianeEnDirect(); test_largeurEcran();
  printf("TP08 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
