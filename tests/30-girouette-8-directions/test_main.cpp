// Tests unitaires du TP 30 - Girouette à 8 directions (reeds + résistances simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../30-girouette-8-directions/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
static int brutDirection(int d, double tolerance = 0.0) {
  double rx = RESISTANCES_REED[d] * (1.0 + tolerance);
  return (int)lround(1023.0 * rx / (RESISTANCE_FIXE_OHMS + rx));
}
static void girouette(int d, double tolerance = 0.0) { mockEtatBroche[PIN_GIROUETTE] = brutDirection(d, tolerance); avancer(500); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_GIROUETTE] = 1023;
  mockMillis = 1000; mockSerialSortie.clear();
  directionAffichee = -1; directionCandidate = -1; debutCandidateMs = 0; derniereLectureMs = 0; redessiner = true;
  ecran.clear(); setup(); avancer(500);
}

static void test_valeursAttendues() {
  int attendu[] = {93, 184, 253, 326, 405, 512, 703, 843};
  for (int d = 0; d < 8; d++) VERIFIER(brutDirection(d) >= attendu[d] - 12 && brutDirection(d) <= attendu[d] + 12, "valeur proche de la valeur attendue");
  for (int d = 0; d < 7; d++) VERIFIER(brutDirection(d + 1) - brutDirection(d) >= 60, "directions bien separees (>= 60)");
}
static void test_reconnaissance() {
  for (int d = 0; d < 8; d++) {
    VERIFIER(reconnaitreDirection(brutDirection(d)) == d, "valeur exacte");
    VERIFIER(reconnaitreDirection(brutDirection(d, 0.05)) == d && reconnaitreDirection(brutDirection(d, -0.05)) == d, "+-5 %");
    VERIFIER(reconnaitreDirection(brutDirection(d, 0.10)) == d && reconnaitreDirection(brutDirection(d, -0.10)) == d, "+-10 %");
  }
  VERIFIER(reconnaitreDirection(1023) == -1 && reconnaitreDirection(960) == -1, "aucun reed ferme");
  VERIFIER(reconnaitreDirection(0) == -1 && reconnaitreDirection(10) == -1, "court-circuit");
}
static void test_angles() {
  VERIFIER(angleDeLaDirection(0) == 0 && angleDeLaDirection(1) == 45 && angleDeLaDirection(2) == 90 && angleDeLaDirection(7) == 315, "angles");
  VERIFIER(directionVersLaquelleSouffle(0) == 4 && directionVersLaquelleSouffle(6) == 2 && directionVersLaquelleSouffle(7) == 3, "direction opposee");
  for (int d = 0; d < 8; d++) VERIFIER(directionVersLaquelleSouffle(directionVersLaquelleSouffle(d)) == d, "l'opposee de l'opposee");
  for (int d = 0; d < 8; d++) VERIFIER((angleDeLaDirection(d) + 180) % 360 == angleDeLaDirection(directionVersLaquelleSouffle(d)), "180 degres d'ecart");
  VERIFIER(strcmp(NOMS[7], "Nord-Ouest") == 0 && strlen(NOMS[7]) == 10, "nom le plus long");
}
static void test_setup() {
  reinit();
  VERIFIER(directionAffichee == -1 && ecran.lignes[0].find("Direction ?") == 0 && ecran.lignes[1].find("Aimant entre 2") == 0, "pas de direction au depart");
}
static void test_chaqueDirection() {
  const char* noms[] = {"Nord", "Nord-Est", "Est", "Sud-Est", "Sud", "Sud-Ouest", "Ouest", "Nord-Ouest"};
  const char* vers[] = {"S", "SO", "O", "NO", "N", "NE", "E", "SE"};
  for (int d = 0; d < 8; d++) {
    reinit(); girouette(d);
    char l0[32], l1[32];
    snprintf(l0, sizeof(l0), "Vent: %s", noms[d]);
    snprintf(l1, sizeof(l1), "%d deg > %s", d * 45, vers[d]);
    VERIFIER(ecran.lignes[0].find(l0) == 0, "ligne 1 : Vent: <direction>");
    VERIFIER(ecran.lignes[1].find(l1) == 0, "ligne 2 : angle > direction opposee");
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  }
}
static void test_messageSerie() {
  reinit(); girouette(7);
  VERIFIER(mockSerialSortie.find("Le vent vient du Nord-Ouest (315 degres) et souffle vers le Sud-Est") != std::string::npos, "message serie");
}
static void test_rotationEtPassageEntreDeuxReeds() {
  reinit(); girouette(2);
  // L'aimant tourne de l'Est vers le Sud-Est en passant entre deux reeds (aucun reed ferme quelques instants).
  mockEtatBroche[PIN_GIROUETTE] = 1023; avancer(150);
  VERIFIER(directionAffichee == 2, "un trou de 150 ms n'efface pas la direction");
  girouette(3);
  VERIFIER(directionAffichee == 3, "arrivee au Sud-Est");
  mockEtatBroche[PIN_GIROUETTE] = 1023; avancer(500);
  VERIFIER(directionAffichee == -1 && ecran.lignes[0].find("Direction ?") == 0, "aimant reste entre 2 reeds : direction inconnue");
}
static void test_parasiteBref() {
  reinit(); girouette(4);
  mockEtatBroche[PIN_GIROUETTE] = brutDirection(0); avancer(100);
  mockEtatBroche[PIN_GIROUETTE] = brutDirection(4); avancer(500);
  VERIFIER(directionAffichee == 4 && mockSerialSortie.find("Nord (0") == std::string::npos, "lecture parasite de 100 ms ignoree");
}
static void test_parcoursComplet() {
  reinit();
  for (int tour = 0; tour < 2; tour++) for (int d = 0; d < 8; d++) { girouette(d); VERIFIER(directionAffichee == d, "suit la rotation"); }
}

int main() {
  test_valeursAttendues(); test_reconnaissance(); test_angles(); test_setup(); test_chaqueDirection(); test_messageSerie();
  test_rotationEtPassageEntreDeuxReeds(); test_parasiteBref(); test_parcoursComplet();
  printf("TP30 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
