// Tests unitaires du TP 40 - Qualité de l'eau (turbidité, température, conductivité simulées).
#include "Arduino.h"
#include "OneWire.h"
#include "DallasTemperature.h"
#include "LiquidCrystal_I2C.h"
#include "../../40-qualite-eau-mare/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static double resistanceEau = 1e9;
static void majLecture() {
  mockEtatBroche[PIN_CONDUCTIVITE] = (mockEtatBroche[PIN_ALIM_CONDUCTIVITE] == HIGH) ? (int)lround(1023.0 * resistanceEau / (RESISTANCE_REFERENCE_OHMS + resistanceEau)) : 0;
}
static int nbMillisAlimentee = 0, nbMillisTotal = 0;
static void avancer(unsigned long ms) {
  for (unsigned long t = 0; t < ms; t += 10) { majLecture(); mockMillis += 10; loop(); majLecture(); nbMillisTotal++; if (mockEtatBroche[PIN_ALIM_CONDUCTIVITE] == HIGH) nbMillisAlimentee++; }
}
static int brutPourNtu(double ntu) {          // inverse de la courbe du fabricant : on cherche la tension qui donne ce NTU
  if (ntu <= 0) return 1000;
  double tension = 4.2;
  for (double v = 4.2; v >= 2.5; v -= 0.0005) { if (tensionVersNtu(v) >= ntu) { tension = v; break; } }
  return (int)lround(tension * 1023.0 / 5.0);
}
static double resistancePourConductivite(double us, double tempC, double K) {
  double sigma = us * (1.0 + COEFF_TEMPERATURE * (tempC - 25.0));
  return 1000000.0 * K / sigma;
}
static void eau(double ntu, double tempC, double us) {
  mockEtatBroche[PIN_TURBIDITE] = brutPourNtu(ntu); mockDsTemperature = tempC;
  resistanceEau = resistancePourConductivite(us, tempC, CONSTANTE_CELLULE_PAR_CM);
}

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear(); mockDsNbSondes = 1; mockDsTemperature = 15;
  constanteCellule = CONSTANTE_CELLULE_PAR_CM; conversionEnCours = false; alimentationActive = false; derniereMesureMs = 0; dernierChangementMs = 0;
  calibrationEnAttente = false; messageCalibration = false; pageAffichee = 0; boutonPrecedent = HIGH; dernierAppuiMs = 0; redessiner = true;
  nbMillisAlimentee = nbMillisTotal = 0; resistanceEau = 1e9;
  ecran.clear(); setup();
}

static void test_turbidite() {
  VERIFIER(PROCHE(brutVersTension(1023), 5.0, 1e-4) && PROCHE(brutVersTension(512), 2.5, 0.01), "conversion tension");
  VERIFIER(tensionVersNtu(4.2) < 2.0 && tensionVersNtu(4.5) == 0.0, "eau claire : ~0 NTU");
  VERIFIER(tensionVersNtu(2.4) == 3000.0, "tres boueuse : plafond");
  VERIFIER(PROCHE(tensionVersNtu(4.19), 38.0, 5.0), "4,19 V : ~ 38 NTU");
  VERIFIER(PROCHE(tensionVersNtu(3.5), 1120.4 * -12.25 + 5742.3 * 3.5 - 4352.9, 0.5), "formule du fabricant a 3,5 V");
  for (float v = 2.6; v < 4.2; v += 0.1) VERIFIER(tensionVersNtu(v) >= tensionVersNtu(v + 0.1) - 1.0, "plus la tension baisse, plus c'est trouble");
}
static void test_conductivite() {
  VERIFIER(PROCHE(conductiviteUsParCm(10000, 5.0, 25.0), 500.0, 0.1), "10 kohms, K = 5 : 500 uS/cm");
  VERIFIER(PROCHE(conductiviteUsParCm(10000, 5.0, 20.0), 500.0 / 0.9, 0.5), "compensation de temperature");
  VERIFIER(conductiviteUsParCm(0, 5.0, 25.0) == 0.0, "pas de division par zero");
  double K = 7.5; double R = resistancePourConductivite(1000, 18.0, K);
  VERIFIER(PROCHE(calculerConstanteCellule(R, 1000.0, 18.0), K, 0.01), "la calibration retrouve K");
}
static void test_notes() {
  VERIFIER(noteTurbidite(0) == 100 && noteTurbidite(5) == 100 && noteTurbidite(100) == 0 && PROCHE(noteTurbidite(52.5), 50, 0.1), "turbidite");
  VERIFIER(noteTemperature(10) == 100 && noteTemperature(16) == 100 && noteTemperature(28) == 0 && PROCHE(noteTemperature(22), 50, 0.1), "temperature");
  VERIFIER(noteConductivite(30) == 70 && noteConductivite(400) == 100 && noteConductivite(800) == 100 && noteConductivite(2000) == 0 && PROCHE(noteConductivite(1400), 50, 0.1), "conductivite");
  VERIFIER(PROCHE(noteGlobaleSur100(100, 100, 100), 100, 1e-4) && PROCHE(noteGlobaleSur100(0, 0, 0), 0, 1e-4), "note globale : bornes");
  VERIFIER(PROCHE(noteGlobaleSur100(100, 0, 0), 40, 1e-4) && PROCHE(noteGlobaleSur100(0, 100, 0), 30, 1e-4), "ponderation 40 / 30 / 30");
  VERIFIER(strcmp(verdict(70), "Bonne") == 0 && strcmp(verdict(69.9), "Moyenne") == 0 && strcmp(verdict(40), "Moyenne") == 0 && strcmp(verdict(39.9), "Mauvaise") == 0, "verdicts");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_ALIM_CONDUCTIVITE] == OUTPUT && mockEtatBroche[PIN_ALIM_CONDUCTIVITE] == LOW, "pont de conductivite coupe au repos");
  VERIFIER(sondePresente, "sonde detectee");
}
static void test_eauDeRiviereClaire() {
  reinit(); eau(2.0, 12.0, 350); avancer(5000);
  VERIFIER(PROCHE(temperatureC, 12.0, 0.01), "temperature");
  VERIFIER(turbiditeNtu < 10, "claire");
  VERIFIER(PROCHE(conductiviteUsCm, 350, 25), "conductivite ~ 350 uS/cm");
  VERIFIER(noteGlobale >= 90 && strcmp(verdict(noteGlobale), "Bonne") == 0, "eau de bonne qualite");
  VERIFIER(mockSerialSortie.find("qualite") != std::string::npos && mockSerialSortie.find("Bonne") != std::string::npos, "serie");
}
static void test_eauDeMareTrouble() {
  reinit(); eau(300.0, 26.0, 1800); avancer(5000);
  VERIFIER(turbiditeNtu > 100 && noteGlobale < 40 && strcmp(verdict(noteGlobale), "Mauvaise") == 0, "mare boueuse, chaude et salee : mauvaise");
}
static void test_eauMoyenne() {
  reinit(); eau(50.0, 24.0, 1200); avancer(5000);
  VERIFIER(noteGlobale >= 40 && noteGlobale < 70 && strcmp(verdict(noteGlobale), "Moyenne") == 0, "eau moyenne");
}
static void test_pages() {
  reinit(); eau(2.0, 12.0, 350);
  bool p0 = false, p1 = false, p2 = false;
  for (int i = 0; i < 100; i++) {
    avancer(100);
    if (ecran.lignes[0].find("Temp: 12.0 C") == 0 && ecran.lignes[1].find("Turbidite:") == 0) p0 = true;
    if (ecran.lignes[0].find("Conductivite:") == 0 && ecran.lignes[1].find("uS/cm") != std::string::npos) p1 = true;
    if (ecran.lignes[0].find("Qualite: ") == 0 && ecran.lignes[1].find("Bonne") == 0) p2 = true;
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  }
  VERIFIER(p0 && p1 && p2, "les 3 pages defilent");
}
static void test_courantCoupe() {
  reinit(); eau(2.0, 12.0, 350); nbMillisAlimentee = nbMillisTotal = 0; avancer(20000);
  double duty = 100.0 * nbMillisAlimentee / nbMillisTotal;
  VERIFIER(duty > 0.5 && duty < 3.0, "conductivite : courant dans l'eau moins de 3 % du temps");
}
static void test_calibrationBouton() {
  reinit();
  double Kvrai = 9.0; resistanceEau = resistancePourConductivite(1000, 15.0, Kvrai); mockDsTemperature = 15; mockEtatBroche[PIN_TURBIDITE] = 850;
  avancer(3000);
  VERIFIER(fabs(conductiviteUsCm - 1000) > 300, "avant calibration : mesure fausse");
  mockEtatBroche[PIN_BOUTON] = LOW; avancer(100); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(4000);
  VERIFIER(PROCHE(constanteCellule, Kvrai, 0.3), "K calibre");
  VERIFIER(mockSerialSortie.find("Calibration : K") != std::string::npos, "serie");
  avancer(6000);
  VERIFIER(PROCHE(conductiviteUsCm, 1000, 60), "apres calibration : 1000 uS/cm");
}
static void test_sondeAbsente() {
  reinit(); mockDsTemperature = DEVICE_DISCONNECTED_C; avancer(4000);
  VERIFIER(!sondePresente && ecran.lignes[0].find("Sonde absente") == 0, "sonde absente");
}

int main() {
  test_turbidite(); test_conductivite(); test_notes(); test_setup(); test_eauDeRiviereClaire(); test_eauDeMareTrouble();
  test_eauMoyenne(); test_pages(); test_courantCoupe(); test_calibrationBouton(); test_sondeAbsente();
  printf("TP40 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
