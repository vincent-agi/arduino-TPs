// Tests unitaires du TP 07 - Détecteur de mensonges (peau simulée par une résistance).
#include "Arduino.h"
#include "../../07-detecteur-mensonges/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

// Valeur analogRead qu'on obtiendrait avec une peau de "R" ohms (pont diviseur).
static int brutPourPeau(double rOhms) { return (int)lround(1023.0 * rOhms / (RESISTANCE_REFERENCE_OHMS + rOhms)); }
static void peau(double rOhms) { mockEtatBroche[PIN_PEAU] = brutPourPeau(rOhms); }
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockMillis = 0; mockSerialSortie.clear(); mockNbTone = 0;
  niveauStress = NIVEAU_PAS_DE_DOIGTS; derniereMesureMs = dernierAffichageMs = 0;
  conductanceCalme = 0; dernierBrut = 0;
  setup();
}
static void reinitEtCalibrer(double rCalme) { reinit(); peau(rCalme); avancer(5500); }

static void test_resistance() {
  VERIFIER(PROCHE(brutVersResistanceOhms(512), 100000 * 512.0 / 511.0, 1), "milieu = R de reference");
  VERIFIER(PROCHE(brutVersResistanceOhms(brutPourPeau(500000)), 500000, 5000), "500 kohms retrouves");
  VERIFIER(PROCHE(brutVersResistanceOhms(brutPourPeau(50000)), 50000, 1000), "50 kohms retrouves");
  VERIFIER(brutVersResistanceOhms(0) == 0.0, "0 -> 0 ohm");
  VERIFIER(brutVersResistanceOhms(1023) > 1e8, "1023 -> quasi infini");
  VERIFIER(brutVersResistanceOhms(300) < brutVersResistanceOhms(600), "plus de tension = plus de resistance");
}
static void test_conductance() {
  VERIFIER(PROCHE(resistanceVersConductanceMicroSiemens(1000000), 1.0, 1e-6), "1 Mohm = 1 uS");
  VERIFIER(PROCHE(resistanceVersConductanceMicroSiemens(500000), 2.0, 1e-6), "500 kohms = 2 uS");
  VERIFIER(PROCHE(resistanceVersConductanceMicroSiemens(100000), 10.0, 1e-6), "100 kohms = 10 uS");
  VERIFIER(resistanceVersConductanceMicroSiemens(0) == 0.0, "pas de division par zero");
}
static void test_doigts() {
  VERIFIER(doigtsPresents(600), "doigts presents");
  VERIFIER(!doigtsPresents(1023), "rien : brut 1023");
  VERIFIER(!doigtsPresents(1015), "borne haute");
  VERIFIER(doigtsPresents(1014), "juste sous la borne");
  VERIFIER(!doigtsPresents(0), "court-circuit");
  VERIFIER(!doigtsPresents(5), "borne basse");
}
static void test_niveaux() {
  VERIFIER(calculerNiveau(2.0, 2.0) == NIVEAU_CALME, "identique = calme");
  VERIFIER(calculerNiveau(1.5, 2.0) == NIVEAU_CALME, "baisse = calme");
  VERIFIER(calculerNiveau(2.2, 2.0) == NIVEAU_CALME, "+10 % = calme");
  VERIFIER(calculerNiveau(2.3, 2.0) == NIVEAU_MOYEN, "+15 % = moyen");
  VERIFIER(calculerNiveau(2.7, 2.0) == NIVEAU_MOYEN, "+35 % = moyen");
  VERIFIER(calculerNiveau(2.8, 2.0) == NIVEAU_FORT, "+40 % = fort");
  VERIFIER(calculerNiveau(5.0, 2.0) == NIVEAU_FORT, "x2,5 = fort");
  VERIFIER(calculerNiveau(2.0, 0.0) == NIVEAU_PAS_DE_DOIGTS, "pas de reference");
}
static void test_lissage() {
  reinit(); nbMesuresLissage = 0; prochaineCase = 0;
  VERIFIER(PROCHE(ajouterEtLisser(10), 10, 1e-6), "1 valeur");
  VERIFIER(PROCHE(ajouterEtLisser(20), 15, 1e-6), "2 valeurs");
  for (int i = 0; i < 8; i++) ajouterEtLisser(10);
  VERIFIER(nbMesuresLissage == 10, "10 max");
  float m = ajouterEtLisser(110);     // écrase le premier 10
  VERIFIER(PROCHE(m, 21.0, 1e-4), "moyenne glissante : (10 valeurs dont 20 et 110) / 10 = 21");
}
static void test_buzzer() {
  VERIFIER(!buzzerDoitSonner(NIVEAU_CALME, 0), "calme muet");
  VERIFIER(!buzzerDoitSonner(NIVEAU_MOYEN, 0), "moyen muet");
  VERIFIER(buzzerDoitSonner(NIVEAU_FORT, 0), "fort : son");
  VERIFIER(!buzzerDoitSonner(NIVEAU_FORT, 150), "fort : silence");
  VERIFIER(buzzerDoitSonner(NIVEAU_FORT, 300), "fort : son");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_LED_VERTE] == OUTPUT && mockModeBroche[PIN_LED_ORANGE] == OUTPUT && mockModeBroche[PIN_LED_ROUGE] == OUTPUT && mockModeBroche[PIN_BUZZER] == OUTPUT, "sorties");
}
static void test_sansDoigts() {
  reinit(); mockEtatBroche[PIN_PEAU] = 1023; avancer(2000);
  VERIFIER(niveauStress == NIVEAU_PAS_DE_DOIGTS, "pas de doigts");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] + mockEtatBroche[PIN_LED_ORANGE] + mockEtatBroche[PIN_LED_ROUGE] == 0, "LED eteintes");
  VERIFIER(mockSerialSortie.find("Pas de doigts") != std::string::npos, "message");
}
static void test_calibration() {
  reinit(); peau(500000); avancer(2000);
  VERIFIER(!calibrationFinie, "pas finie a 2 s");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == LOW, "pas de verdict pendant la calibration");
  avancer(3500);
  VERIFIER(calibrationFinie, "finie apres 5 s");
  VERIFIER(PROCHE(conductanceCalme, 2.0, 0.1), "calme = ~2 uS");
  VERIFIER(niveauStress == NIVEAU_CALME && mockEtatBroche[PIN_LED_VERTE] == HIGH, "calme : verte");
}
static void test_calibrationRedemarreSiDoigtsRetires() {
  reinit(); peau(500000); avancer(3000);
  mockEtatBroche[PIN_PEAU] = 1023; avancer(500);
  peau(500000); avancer(3000);
  VERIFIER(!calibrationFinie, "calibration repartie de zero");
  avancer(2500);
  VERIFIER(calibrationFinie, "puis terminee");
}
static void test_stressMoyenEtFort() {
  reinitEtCalibrer(500000);
  peau(400000); avancer(1500);          // 2,5 uS = +25 %
  VERIFIER(niveauStress == NIVEAU_MOYEN && mockEtatBroche[PIN_LED_ORANGE] == HIGH, "orange");
  peau(250000); avancer(1500);          // 4 uS = x2
  VERIFIER(niveauStress == NIVEAU_FORT && mockEtatBroche[PIN_LED_ROUGE] == HIGH, "rouge");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == LOW && mockEtatBroche[PIN_LED_ORANGE] == LOW, "une seule LED");
  peau(500000); avancer(1500);
  VERIFIER(niveauStress == NIVEAU_CALME && mockEtatBroche[PIN_LED_VERTE] == HIGH, "retour au calme");
}
static void test_buzzerEnStressFort() {
  reinitEtCalibrer(500000);
  mockNbTone = 0; peau(500000); avancer(1000);
  VERIFIER(mockNbTone == 0, "silence tant que calme");
  peau(200000); avancer(1500);
  mockNbTone = 0; avancer(3000);
  VERIFIER(mockNbTone >= 8, "bips repetes en stress fort");
  peau(500000); avancer(2000);
  VERIFIER(mockFrequenceTone[PIN_BUZZER] == 0, "buzzer coupe");
}
static void test_lissageAbsorbeUnPic() {
  reinitEtCalibrer(500000);
  peau(100000); avancer(100);           // un pic de 100 ms seulement
  peau(500000); avancer(1500);
  VERIFIER(niveauStress == NIVEAU_CALME, "un pic isole n'affole pas");
}
static void test_peauSeche() {
  reinitEtCalibrer(1500000);            // peau tres seche : 0,67 uS
  VERIFIER(calibrationFinie && PROCHE(conductanceCalme, 0.67, 0.1), "calibration peau seche");
  peau(900000); avancer(1500);          // 1,11 uS = x1,67
  VERIFIER(niveauStress == NIVEAU_FORT, "fort en relatif");
}

int main() {
  test_resistance(); test_conductance(); test_doigts(); test_niveaux(); test_lissage(); test_buzzer();
  test_setup(); test_sansDoigts(); test_calibration(); test_calibrationRedemarreSiDoigtsRetires();
  test_stressMoyenEtFort(); test_buzzerEnStressFort(); test_lissageAbsorbeUnPic(); test_peauSeche();
  printf("TP07 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
