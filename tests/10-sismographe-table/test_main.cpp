// Tests unitaires du TP 10 - Sismographe de table (MPU-6050 simulé sur le bus I2C).
#include "Arduino.h"
#include "Wire.h"
#include "../../10-sismographe-table/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

// Place des accélérations (en g) dans les registres du faux capteur.
static void mettreRegistre(int index, double g) {
  int16_t v = (int16_t)lround(g * UNITES_PAR_G);
  mockWireRegistres[index] = (v >> 8) & 0xFF;
  mockWireRegistres[index + 1] = v & 0xFF;
}
static void accel(double x, double y, double z) { mettreRegistre(0, x); mettreRegistre(2, y); mettreRegistre(4, z); }
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 5) { mockMillis += 5; loop(); } }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0;
  mockWireCapteurAbsent = false; mockWireNbEcritures = 0;
  referenceG = 1.0; sommeCalibration = 0; nbMesuresCalibration = 0; calibrationFinie = false;
  intensiteMg = 0; niveauActuel = NIVEAU_CALME; secousseEnCours = false; intensiteMaxMg = 0; nbSecousses = 0;
  erreurCapteurSignalee = false; derniereMesureMs = 0; dernierMouvementMs = 0; debutSecousseMs = 0;
  for (int i = 0; i < 14; i++) mockWireRegistres[i] = 0;
  accel(0, 0, 1);
  setup();
}
static void reinitEtCalibrer() { reinit(); avancer(1500); }

static void test_assembler16() {
  VERIFIER(assembler16Bits(0x40, 0x00) == 16384, "0x4000 = 16384");
  VERIFIER(assembler16Bits(0x00, 0x01) == 1, "1");
  VERIFIER(assembler16Bits(0xFF, 0xFF) == -1, "negatif : 0xFFFF = -1");
  VERIFIER(assembler16Bits(0xC0, 0x00) == -16384, "-1 g");
  VERIFIER(assembler16Bits(0x7F, 0xFF) == 32767, "max");
}
static void test_brutVersG() {
  VERIFIER(PROCHE(brutVersG(16384), 1.0, 1e-6), "16384 = 1 g");
  VERIFIER(PROCHE(brutVersG(-8192), -0.5, 1e-6), "-0,5 g");
  VERIFIER(brutVersG(0) == 0.0, "0");
}
static void test_norme() {
  VERIFIER(PROCHE(calculerNormeG(0, 0, 1), 1.0, 1e-6), "a plat = 1 g");
  VERIFIER(PROCHE(calculerNormeG(1, 0, 0), 1.0, 1e-6), "sur la tranche = 1 g");
  VERIFIER(PROCHE(calculerNormeG(0, -1, 0), 1.0, 1e-6), "retourne = 1 g");
  VERIFIER(PROCHE(calculerNormeG(3, 4, 12), 13.0, 1e-5), "Pythagore 3D : 3-4-12-13");
  VERIFIER(PROCHE(calculerNormeG(0.577350, 0.577350, 0.577350), 1.0, 1e-4), "diagonale");
}
static void test_intensiteEtNiveau() {
  VERIFIER(PROCHE(calculerIntensiteMg(1.0, 1.0), 0, 1e-3), "repos = 0");
  VERIFIER(PROCHE(calculerIntensiteMg(1.1, 1.0), 100, 0.01), "+0,1 g = 100 mg");
  VERIFIER(PROCHE(calculerIntensiteMg(0.9, 1.0), 100, 0.01), "-0,1 g = 100 mg (valeur absolue)");
  VERIFIER(calculerNiveau(0) == NIVEAU_CALME && calculerNiveau(29.9) == NIVEAU_CALME, "calme");
  VERIFIER(calculerNiveau(30) == NIVEAU_FAIBLE && calculerNiveau(149) == NIVEAU_FAIBLE, "faible");
  VERIFIER(calculerNiveau(150) == NIVEAU_MODERE && calculerNiveau(399) == NIVEAU_MODERE, "modere");
  VERIFIER(calculerNiveau(400) == NIVEAU_FORT && calculerNiveau(5000) == NIVEAU_FORT, "fort");
  VERIFIER(strcmp(nomNiveau(NIVEAU_FORT), "FORTE") == 0, "nom");
}
static void test_frequenceBuzzer() {
  VERIFIER(frequenceBuzzer(150) == FREQUENCE_MIN_HZ, "150 mg = grave");
  VERIFIER(frequenceBuzzer(400) == FREQUENCE_MAX_HZ, "400 mg = aigu");
  VERIFIER(frequenceBuzzer(2000) == FREQUENCE_MAX_HZ, "plafonne");
  VERIFIER(frequenceBuzzer(10) == FREQUENCE_MIN_HZ, "plancher");
  VERIFIER(frequenceBuzzer(300) > frequenceBuzzer(200), "plus fort = plus aigu");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BUZZER] == OUTPUT, "buzzer en sortie");
  VERIFIER(mockWireNbEcritures >= 2 && mockWireEcritures[0] == REGISTRE_ALIMENTATION && mockWireEcritures[1] == 0, "capteur reveille (registre 0x6B = 0)");
  VERIFIER(mockSerialSortie.find("Calibration") != std::string::npos, "message");
}
static void test_calibration() {
  reinit(); accel(0, 0, 1.02);          // le capteur lit 1,02 g au repos (petite erreur)
  avancer(500);
  VERIFIER(!calibrationFinie, "pas finie a 0,5 s");
  avancer(800);
  VERIFIER(calibrationFinie, "finie apres 50 mesures");
  VERIFIER(PROCHE(referenceG, 1.02, 0.002), "reference = 1,02 g");
  VERIFIER(mockSerialSortie.find("Pret") != std::string::npos, "message pret");
}
static void test_calme() {
  reinitEtCalibrer(); mockNbTone = 0; avancer(3000);
  VERIFIER(niveauActuel == NIVEAU_CALME && intensiteMg < 5, "calme au repos");
  VERIFIER(mockNbTone == 0 && mockFrequenceTone[PIN_BUZZER] == 0, "buzzer silencieux");
  VERIFIER(nbSecousses == 0 && !secousseEnCours, "aucune secousse");
}
static void test_orientationSansEffet() {
  reinit(); accel(0, 0, 1); avancer(1500);
  accel(1, 0, 0); avancer(2000);          // on pose le capteur sur la tranche
  VERIFIER(niveauActuel == NIVEAU_CALME && intensiteMg < 10, "changer d'orientation ne declenche rien (norme = 1 g)");
  accel(0.7071, 0, 0.7071); avancer(1000);   // incline a 45 degres
  VERIFIER(niveauActuel == NIVEAU_CALME, "incline : toujours calme");
}
static void test_secousseEtBuzzer() {
  reinitEtCalibrer();
  // On simule une vibration : la composante z oscille entre 0,6 g et 1,4 g (±400 mg)
  for (int i = 0; i < 100; i++) { accel(0, 0, (i % 2) ? 1.4 : 0.6); avancer(20); }
  VERIFIER(secousseEnCours, "secousse detectee");
  VERIFIER(niveauActuel == NIVEAU_FORT, "niveau fort");
  VERIFIER(intensiteMaxMg >= 390, "record enregistre");
  VERIFIER(mockFrequenceTone[PIN_BUZZER] >= FREQUENCE_MAX_HZ - 100, "buzzer aigu");
  VERIFIER(mockSerialSortie.find("Secousse detectee") != std::string::npos, "message debut");
  accel(0, 0, 1); avancer(500);
  VERIFIER(mockFrequenceTone[PIN_BUZZER] == 0, "buzzer coupe des le retour au calme");
  VERIFIER(secousseEnCours, "pas encore terminee (< 2 s)");
  avancer(2500);
  VERIFIER(!secousseEnCours && nbSecousses == 1, "secousse terminee et comptee");
  VERIFIER(mockSerialSortie.find("Secousse terminee") != std::string::npos && mockSerialSortie.find("FORTE") != std::string::npos, "bilan affiche");
}
static void test_deuxSecousses() {
  reinitEtCalibrer();
  for (int fois = 0; fois < 2; fois++) {
    for (int i = 0; i < 25; i++) { accel(0, 0, (i % 2) ? 1.2 : 0.8); avancer(20); }
    accel(0, 0, 1); avancer(2600);
  }
  VERIFIER(nbSecousses == 2, "2 secousses distinctes");
}
static void test_faibleSansBuzzer() {
  reinitEtCalibrer(); mockNbTone = 0;
  for (int i = 0; i < 50; i++) { accel(0, 0, (i % 2) ? 1.06 : 0.94); avancer(20); }   // ±60 mg
  VERIFIER(niveauActuel == NIVEAU_FAIBLE, "faible");
  VERIFIER(mockNbTone == 0, "pas de buzzer pour une faible secousse");
}
static void test_courbeSerie() {
  reinitEtCalibrer(); mockSerialSortie.clear(); avancer(200);
  VERIFIER(mockSerialSortie.find("intensite_mg:") != std::string::npos && mockSerialSortie.find(",seuil_alarme:150") != std::string::npos, "format du Traceur Serie");
}
static void test_capteurAbsent() {
  reinit(); mockWireCapteurAbsent = true; mockSerialSortie.clear();
  avancer(1000);
  VERIFIER(mockSerialSortie.find("ERREUR") != std::string::npos, "erreur affichee");
  size_t premier = mockSerialSortie.find("ERREUR");
  VERIFIER(mockSerialSortie.find("ERREUR", premier + 1) == std::string::npos, "erreur affichee une seule fois");
  VERIFIER(!calibrationFinie, "pas de calibration sans capteur");
  mockWireCapteurAbsent = false; avancer(1500);
  VERIFIER(calibrationFinie, "reprise quand le capteur revient");
}
static void test_derive() {
  reinitEtCalibrer();
  // dérive lente (température) : +0,02 g sur 60 s doit être absorbée par la référence
  for (int s = 0; s < 120; s++) { accel(0, 0, 1.0 + 0.02 * s / 120.0); avancer(500); }
  VERIFIER(niveauActuel == NIVEAU_CALME, "derive lente ignoree");
}

int main() {
  test_assembler16(); test_brutVersG(); test_norme(); test_intensiteEtNiveau(); test_frequenceBuzzer();
  test_setup(); test_calibration(); test_calme(); test_orientationSansEffet(); test_secousseEtBuzzer();
  test_deuxSecousses(); test_faibleSansBuzzer(); test_courbeSerie(); test_capteurAbsent(); test_derive();
  printf("TP10 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
