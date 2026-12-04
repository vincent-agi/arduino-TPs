// Tests unitaires du TP 29 - Anémomètre à coupelles (capteur de Hall simulé).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../29-anemometre-coupelles/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t++) { mockMillis += 1; loop(); } }
// Fait tourner l'anémomètre à "toursParSeconde" pendant "dureeMs" : l'aimant passe devant le capteur 1 ms à chaque tour.
static void tourner(double toursParSeconde, unsigned long dureeMs) {
  double periode = 1000.0 / toursParSeconde; double prochain = 0;
  for (unsigned long t = 0; t < dureeMs; t++) {
    mockEtatBroche[PIN_HALL] = (t >= prochain && t < prochain + 2) ? LOW : HIGH;
    if (t >= prochain + 2) prochain += periode;
    avancer(1);
  }
  mockEtatBroche[PIN_HALL] = HIGH;
}

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_HALL] = HIGH; mockEtatBroche[PIN_BOUTON_RAZ] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear();
  impulsionsFenetre = 0; hallPrecedent = HIGH; derniereImpulsionMs = 0; ventKmh = 0; ventMaxKmh = 0; niveauBeaufort = 0;
  boutonPrecedent = HIGH; dernierAppuiMs = 0; toursTotal = 0;
  ecran.clear(); setup();
}

static void test_calculs() {
  VERIFIER(PROCHE(toursParSeconde(6, 3000), 2.0, 1e-4) && toursParSeconde(5, 0) == 0.0, "tours par seconde");
  VERIFIER(PROCHE(vitesseCoupellesMs(1.0, 0.07), 0.4398, 0.0005), "1 tour/s sur 7 cm de rayon = 0,44 m/s");
  VERIFIER(PROCHE(vitesseCoupellesMs(2.0, 0.07), 2 * vitesseCoupellesMs(1.0, 0.07), 1e-4), "vitesse proportionnelle a la frequence");
  VERIFIER(PROCHE(ventKmhDepuisTours(6, 3000), 0.4398 * 2 * 2.5 * 3.6, 0.01), "6 tours en 3 s = 2 tours/s");
  VERIFIER(PROCHE(ventKmhDepuisTours(0, 3000), 0.0, 1e-6), "pas de tour : pas de vent");
  VERIFIER(PROCHE(ventKmhDepuisTours(12, 3000), 2 * ventKmhDepuisTours(6, 3000), 1e-3), "2x plus de tours = 2x plus de vent");
}
static void test_beaufort() {
  VERIFIER(echelleBeaufort(0) == 0 && echelleBeaufort(0.9) == 0, "0 calme");
  VERIFIER(echelleBeaufort(1) == 1 && echelleBeaufort(5.9) == 1 && echelleBeaufort(6) == 2, "1 et 2");
  VERIFIER(echelleBeaufort(12) == 3 && echelleBeaufort(20) == 4 && echelleBeaufort(29) == 5, "3, 4, 5");
  VERIFIER(echelleBeaufort(39) == 6 && echelleBeaufort(50) == 7 && echelleBeaufort(62) == 8 && echelleBeaufort(75) == 9, "6 a 9");
  VERIFIER(echelleBeaufort(89) == 10 && echelleBeaufort(103) == 11 && echelleBeaufort(118) == 12 && echelleBeaufort(300) == 12, "10 a 12");
  for (float v = 0; v < 150; v += 0.5) VERIFIER(echelleBeaufort(v) <= echelleBeaufort(v + 0.5), "croissant");
  for (int n = 0; n <= 12; n++) VERIFIER(strlen(nomBeaufort(n)) <= 12 && strlen(nomBeaufort(n)) > 0, "noms de 12 caracteres max");
  VERIFIER(strcmp(nomBeaufort(4), "Jolie brise") == 0 && strcmp(nomBeaufort(12), "Ouragan") == 0 && strcmp(nomBeaufort(99), "Ouragan") == 0, "noms");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_HALL] == INPUT_PULLUP && mockModeBroche[PIN_BOUTON_RAZ] == INPUT_PULLUP, "pull-up");
  VERIFIER(ecran.lignes[0].find("0km/h max 0") == 0 && ecran.lignes[1].find("B0 Calme") == 0, "ecran au depart");
}
static void test_ventMesure() {
  reinit(); tourner(2.0, 3050);
  VERIFIER(PROCHE(ventKmh, 0.4398 * 2 * 2.5 * 3.6, 1.0), "2 tours/s ~ 7,9 km/h");
  VERIFIER(niveauBeaufort == 2, "Beaufort 2");
  VERIFIER(ecran.lignes[1].find("B2 Legere brise") == 0, "ecran : B2 Legere brise");
  VERIFIER(mockSerialSortie.find("Beaufort 2") != std::string::npos, "serie");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_plusieursVitesses() {
  struct Cas { double toursParS; int beaufortAttendu; };
  Cas cas[] = {{0.0, 0}, {1.0, 1}, {3.0, 2}, {5.0, 3}, {8.0, 5}, {12.0, 6}, {20.0, 9}};   // vent = 3,96 km/h x tours par seconde
  for (auto& c : cas) {
    reinit();
    if (c.toursParS > 0) tourner(c.toursParS, 3050); else avancer(3050);
    VERIFIER(niveauBeaufort == c.beaufortAttendu, "niveau de Beaufort attendu");
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  }
}
static void test_ventMaxEtRaz() {
  reinit(); tourner(8.0, 3050);
  float fort = ventKmh;
  tourner(1.0, 3050);
  VERIFIER(ventKmh < fort && PROCHE(ventMaxKmh, fort, 0.01), "le vent baisse, la rafale max reste");
  VERIFIER(ecran.lignes[0].find("max ") != std::string::npos, "max affiche");
  mockEtatBroche[PIN_BOUTON_RAZ] = LOW; avancer(60); mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; avancer(400);
  VERIFIER(ventMaxKmh == 0.0, "RAZ du max");
}
static void test_aimantImmobileEtRebonds() {
  reinit(); mockEtatBroche[PIN_HALL] = LOW; avancer(3100);
  VERIFIER(toursTotal == 1, "aimant arrete devant le capteur : 1 seul tour");
  reinit();
  for (int i = 0; i < 3; i++) { mockEtatBroche[PIN_HALL] = LOW; avancer(1); mockEtatBroche[PIN_HALL] = HIGH; avancer(1); }
  avancer(100);
  VERIFIER(toursTotal == 1, "rebonds de moins de 5 ms comptes une fois");
}
static void test_toutArret() {
  reinit(); tourner(5.0, 3050);
  VERIFIER(ventKmh > 10, "vent");
  avancer(6100);
  VERIFIER(ventKmh == 0.0 && niveauBeaufort == 0 && ecran.lignes[1].find("B0 Calme") == 0, "plus de tours : calme");
}
static void test_compteDeToursPrecis() {
  reinit(); tourner(4.0, 3000);
  VERIFIER(toursTotal >= 11 && toursTotal <= 13, "~12 tours en 3 s a 4 tours/s");
}

int main() {
  test_calculs(); test_beaufort(); test_setup(); test_ventMesure(); test_plusieursVitesses(); test_ventMaxEtRaz();
  test_aimantImmobileEtRebonds(); test_toutArret(); test_compteDeToursPrecis();
  printf("TP29 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
