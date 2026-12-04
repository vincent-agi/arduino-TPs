// Tests unitaires du TP 17 - Salinomètre (eau salée simulée par une résistance).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../17-salinometre-mer-morte/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

// Lecture simulée : la tension dépend de la résistance de l'eau SEULEMENT quand D7 est à HIGH.
static double resistanceEau = 1e9;
static int nbPassagesAlim = 0, nbMillisAlimentee = 0, nbMillisTotal = 0;
static unsigned long capteur(int, int) { return 0; }
static void majLecture() {
  if (mockEtatBroche[PIN_ALIMENTATION] == HIGH) {
    mockEtatBroche[PIN_MESURE] = (int)lround(1023.0 * resistanceEau / (RESISTANCE_REFERENCE_OHMS + resistanceEau));
  } else {
    mockEtatBroche[PIN_MESURE] = 0;            // pas de courant : on lit 0 (c'est le pont qui n'est pas alimenté)
  }
}
static void avancer(unsigned long ms) {
  for (unsigned long t = 0; t < ms; t++) {
    int avant = mockEtatBroche[PIN_ALIMENTATION];
    majLecture();
    mockMillis += 1; loop(); majLecture();
    nbMillisTotal++;
    if (mockEtatBroche[PIN_ALIMENTATION] == HIGH) nbMillisAlimentee++;
    if (mockEtatBroche[PIN_ALIMENTATION] == HIGH && avant == LOW) nbPassagesAlim++;
  }
}
// Résistance de l'eau pour une concentration donnée (à K = 5 cm-1, 20 °C).
static double resistancePourConcentration(double cGparL, double K = CONSTANTE_CELLULE_PAR_CM) {
  double sigma25 = cGparL / G_PAR_L_PAR_MS_CM;
  double sigma = sigma25 * (1.0 + COEFF_TEMPERATURE * (TEMPERATURE_EAU_C - 25.0));
  double G = sigma / K;
  return 1000.0 / G;
}
static void eau(double cGparL) { resistanceEau = resistancePourConcentration(cGparL); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON_CALIBRATION] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear();
  constanteCellule = CONSTANTE_CELLULE_PAR_CM; alimentationActive = false; derniereMesureMs = 0;
  concentrationGParL = 0; dernierBrut = 0; messageCalibration = false; boutonPrecedent = HIGH; dernierAppuiMs = 0; calibrationEnAttente = false;
  nbPassagesAlim = nbMillisAlimentee = nbMillisTotal = 0;
  resistanceEau = 1e9;
  ecran.clear(); setup();
}

static void test_resistance() {
  VERIFIER(PROCHE(brutVersResistanceEauOhms(512), 1000.0 * 512 / 511, 0.01), "milieu = Rref");
  VERIFIER(PROCHE(brutVersResistanceEauOhms(100), 1000.0 * 100 / 923, 0.01), "100 -> 108 ohms");
  VERIFIER(brutVersResistanceEauOhms(0) == 0.0, "court-circuit");
  VERIFIER(brutVersResistanceEauOhms(1023) > 1e8, "air");
  VERIFIER(brutVersResistanceEauOhms(300) < brutVersResistanceEauOhms(900), "plus de tension = plus de resistance");
}
static void test_conductance() {
  VERIFIER(PROCHE(conductanceMilliSiemens(1000), 1.0, 1e-6), "1 kohm = 1 mS");
  VERIFIER(PROCHE(conductanceMilliSiemens(100), 10.0, 1e-6), "100 ohm = 10 mS");
  VERIFIER(conductanceMilliSiemens(0) == 0.0, "pas de division par zero");
}
static void test_temperatureEtConcentration() {
  VERIFIER(PROCHE(conductiviteA25C(10.0, 25.0), 10.0, 1e-6), "25 C : inchange");
  VERIFIER(PROCHE(conductiviteA25C(9.0, 20.0), 10.0, 1e-6), "20 C : +2 %/degre ramene a 25 C");
  VERIFIER(conductiviteA25C(10.0, 35.0) < 10.0, "eau chaude : on retire l'effet");
  VERIFIER(PROCHE(concentrationDepuisConductivite(60.0), 34.8, 0.01), "60 mS/cm = 34,8 g/L");
  VERIFIER(PROCHE(concentrationDepuisConductivite(0), 0, 1e-6), "0");
}
static void test_calibrationMath() {
  double K = 7.3;
  double R = resistancePourConcentration(10.0, K);
  float kTrouve = calculerConstanteCellule(conductanceMilliSiemens(R), 10.0, TEMPERATURE_EAU_C);
  VERIFIER(PROCHE(kTrouve, K, 0.01), "la calibration retrouve K");
  VERIFIER(calculerConstanteCellule(0, 10, 20) == CONSTANTE_CELLULE_PAR_CM, "pas de division par zero");
}
static void test_categories() {
  VERIFIER(strcmp(categorieEau(0.1), "Eau douce") == 0, "eau douce");
  VERIFIER(strcmp(categorieEau(2), "Peu salee") == 0, "peu salee");
  VERIFIER(strcmp(categorieEau(10), "Saumatre") == 0, "saumatre");
  VERIFIER(strcmp(categorieEau(35), "Eau de mer") == 0, "mer");
  VERIFIER(strcmp(categorieEau(100), "Saumure") == 0, "saumure");
  VERIFIER(strlen(categorieEau(35)) <= 16, "tient sur l'ecran");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_ALIMENTATION] == OUTPUT && mockEtatBroche[PIN_ALIMENTATION] == LOW, "pont coupe au depart");
  VERIFIER(mockModeBroche[PIN_BOUTON_CALIBRATION] == INPUT_PULLUP, "bouton");
}
static void test_mesures() {
  double cas[] = {0.5, 1.0, 5.0, 10.0, 20.0, 35.0, 50.0};
  for (double c : cas) {
    reinit(); eau(c); avancer(1200);
    VERIFIER(PROCHE(concentrationGParL, c, c * 0.06 + 0.1), "concentration retrouvee a ~6 %");
  }
}
static void test_ecran() {
  reinit(); eau(35); avancer(1200);
  VERIFIER(ecran.lignes[0].find("Sel: 3") == 0 && ecran.lignes[0].find("g/L") != std::string::npos, "ligne 1 : Sel: 3x.x g/L");
  VERIFIER(ecran.lignes[1].find("Eau de mer") == 0, "ligne 2 : Eau de mer");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_eauPure() {
  reinit(); resistanceEau = 5e6; avancer(1200);
  VERIFIER(concentrationGParL == 0.0 && ecran.lignes[1].find("Eau douce") == 0, "eau pure : 0 g/L");
}
static void test_courtCircuit() {
  reinit(); resistanceEau = 0.5; avancer(1200);
  VERIFIER(ecran.lignes[0].find("Court-circuit") == 0, "message court-circuit");
}
static void test_horsPlage() {
  reinit(); eau(100); avancer(1200);
  VERIFIER(ecran.lignes[1].find("Hors plage") == 0, "mer Morte : hors plage fiable");
}
static void test_courantCoupeEntreLesMesures() {
  reinit(); eau(35); nbMillisAlimentee = nbMillisTotal = 0; nbPassagesAlim = 0;
  avancer(10000);
  VERIFIER(mockEtatBroche[PIN_ALIMENTATION] == LOW || alimentationActive, "etat coherent");
  VERIFIER(nbPassagesAlim >= 19 && nbPassagesAlim <= 21, "une mesure toutes les 500 ms");
  double dutyPourcent = 100.0 * nbMillisAlimentee / nbMillisTotal;
  VERIFIER(dutyPourcent < 6.0, "courant dans l'eau moins de 6 % du temps (anti-electrolyse)");
  VERIFIER(dutyPourcent > 2.0, "mais il y a bien des mesures");
}
static void test_calibrationBouton() {
  reinit();
  double Kvrai = 8.0;
  resistanceEau = resistancePourConcentration(10.0, Kvrai);       // solution de reference a 10 g/L
  avancer(700);
  VERIFIER(concentrationGParL < 6.5 || concentrationGParL > 13.5, "avant calibration : mesure fausse (K par defaut)");
  mockEtatBroche[PIN_BOUTON_CALIBRATION] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON_CALIBRATION] = HIGH; avancer(700);
  VERIFIER(PROCHE(constanteCellule, Kvrai, 0.15), "K calibre");
  VERIFIER(ecran.lignes[0].find("Calibre !") == 0, "message");
  VERIFIER(mockSerialSortie.find("Calibration : K") != std::string::npos, "serie");
  avancer(3000);
  VERIFIER(PROCHE(concentrationGParL, 10.0, 0.7), "apres calibration : 10 g/L");
  resistanceEau = resistancePourConcentration(30.0, Kvrai); avancer(1200);
  VERIFIER(PROCHE(concentrationGParL, 30.0, 2.0), "30 g/L mesure correctement apres calibration");
}
static void test_calibrationDansLAirRefusee() {
  reinit(); resistanceEau = 1e9; avancer(700);
  float kAvant = constanteCellule;
  mockEtatBroche[PIN_BOUTON_CALIBRATION] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON_CALIBRATION] = HIGH; avancer(700);
  VERIFIER(constanteCellule == kAvant && !messageCalibration, "calibration refusee dans l'air");
}

int main() {
  test_resistance(); test_conductance(); test_temperatureEtConcentration(); test_calibrationMath();
  test_categories(); test_setup(); test_mesures(); test_ecran(); test_eauPure(); test_courtCircuit();
  test_horsPlage(); test_courantCoupeEntreLesMesures(); test_calibrationBouton(); test_calibrationDansLAirRefusee();
  printf("TP17 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
