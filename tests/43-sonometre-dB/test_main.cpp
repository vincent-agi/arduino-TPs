// Tests unitaires du TP 43 - Sonomètre (signal sonore sinusoïdal simulé).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../43-sonometre-dB/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

// Faux micro : sinusoïde de crête "amplitude" autour de 512, avec un petit décalage constant optionnel.
static double amplitude = 0.0, phase = 0.0; static int decalageMicro = 0;
static int micro(int) { phase += 0.7; return 512 + decalageMicro + (int)lround(amplitude * sin(phase)); }
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t++) { for (int k = 0; k < 8; k++) loop(); mockMillis += 1; } }
static void son(double rmsVoulu) { amplitude = rmsVoulu * M_SQRT2; }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH; mockMillis = 1000; mockSerialSortie.clear();
  decalageDb = DECALAGE_DB_PAR_DEFAUT; nbEchantillons = 0; sommeEcarts = sommeCarres = 0; niveauDb = DECIBELS_PLANCHER; maxDb = DECIBELS_PLANCHER;
  nbSecondes = 0; indexSeconde = 0; energieSeconde = 0; nbFenetresSeconde = 0; dernierRms = 0; boutonPrecedent = HIGH; appuiEnCours = false;
  dernierAffichageMs = 0; amplitude = 0; phase = 0; decalageMicro = 0;
  mockAnalogHook = micro; ecran.clear(); setup(); avancer(700);
}
static void appui(unsigned long ms) { mockEtatBroche[PIN_BOUTON] = LOW; avancer(ms); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(200); }

static void test_rms() {
  VERIFIER(valeurEfficace(0, 0, 0) == 0.0 && valeurEfficace(0, 0, 100) == 0.0, "silence : 0");
  VERIFIER(PROCHE(valeurEfficace(100 * 100, 0, 100), 10.0, 1e-4), "signal constant de +-10 alterne : rms 10");
  VERIFIER(PROCHE(valeurEfficace(400, 40, 4), sqrt(100 - 100), 1e-4) , "signal constant : ecart-type nul");
  // 4 valeurs : +10, -10, +10, -10 : carres 100 x 4 = 400, somme 0 -> rms = 10
  VERIFIER(PROCHE(valeurEfficace(400, 0, 4), 10.0, 1e-4), "+10 -10 +10 -10 : rms 10");
}
static void test_decibels() {
  VERIFIER(PROCHE(rmsVersDecibels(10, 30), 50.0, 1e-3) && PROCHE(rmsVersDecibels(100, 30), 70.0, 1e-3) && PROCHE(rmsVersDecibels(1000, 30), 90.0, 1e-3), "x10 en amplitude = +20 dB");
  VERIFIER(PROCHE(rmsVersDecibels(20, 30) - rmsVersDecibels(10, 30), 6.02, 0.01), "x2 en amplitude = +6 dB");
  VERIFIER(rmsVersDecibels(0, 30) == DECIBELS_PLANCHER && rmsVersDecibels(0.5, 30) == DECIBELS_PLANCHER, "plancher");
  VERIFIER(PROCHE(calculerDecalage(10, 60), 40.0, 1e-3) && PROCHE(rmsVersDecibels(10, calculerDecalage(10, 60)), 60.0, 1e-3), "calibration : 60 dB retrouves");
}
static void test_energie() {
  VERIFIER(PROCHE(decibelsVersEnergie(0), 1.0, 1e-4) && PROCHE(decibelsVersEnergie(10), 10.0, 1e-3) && PROCHE(decibelsVersEnergie(30), 1000.0, 1e-2), "10^(dB/10)");
  VERIFIER(PROCHE(energieVersDecibels(100), 20.0, 1e-3) && energieVersDecibels(0) == DECIBELS_PLANCHER, "retour en dB");
  VERIFIER(PROCHE(energieVersDecibels(decibelsVersEnergie(60) * 2), 63.01, 0.01), "60 dB + 60 dB = 63 dB (pas 120 !)");
  VERIFIER(PROCHE(energieVersDecibels(decibelsVersEnergie(60) * 10), 70.0, 1e-3), "10 sources de 60 dB = 70 dB");
  float niveaux[2] = {50, 70};
  VERIFIER(PROCHE(niveauMoyenLeq(niveaux, 2), 67.0, 0.1), "Leq de 50 et 70 dB = 67 dB (pas 60 !)");
  float egaux[5] = {55, 55, 55, 55, 55};
  VERIFIER(PROCHE(niveauMoyenLeq(egaux, 5), 55.0, 1e-3) && niveauMoyenLeq(egaux, 0) == DECIBELS_PLANCHER, "Leq constant");
  VERIFIER(strcmp(nomNiveau(39), "Calme") == 0 && strcmp(nomNiveau(40), "Normal") == 0 && strcmp(nomNiveau(60), "Bruyant") == 0 && strcmp(nomNiveau(70), "Tres fort") == 0 && strcmp(nomNiveau(85), "DANGER") == 0, "noms");
  VERIFIER(strlen(nomNiveau(75)) <= 12, "nom tient a cote du niveau");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP && mockModeBroche[PIN_LED_ROUGE] == OUTPUT, "modes");
  VERIFIER(PROCHE(niveauDb, 35.0, 0.5) && mockEtatBroche[PIN_LED_VERTE] == HIGH, "silence : ~ 35 dB (bruit de fond), LED verte");
  VERIFIER(ecran.lignes[0].find("35 dB Calme") == 0, "ecran : 35 dB Calme");
}
static void test_niveaux() {
  struct Cas { double rms; double dbAttendu; const char* nom; int led; };
  Cas cas[] = {{1.5, 38.5, "Calme", PIN_LED_VERTE}, {10.0, 55.0, "Normal", PIN_LED_VERTE}, {40.0, 67.0, "Bruyant", PIN_LED_VERTE},
               {150.0, 78.5, "Tres fort", PIN_LED_ORANGE}, {250.0, 83.0, "Tres fort", PIN_LED_ORANGE}, {360.0, 86.1, "DANGER", PIN_LED_ROUGE}};
  for (auto& c : cas) {
    reinit(); son(c.rms); avancer(700);
    VERIFIER(PROCHE(niveauDb, c.dbAttendu, 1.2), "niveau en dB");
    VERIFIER(ecran.lignes[0].find(c.nom) != std::string::npos, "nom du niveau");
    VERIFIER(mockEtatBroche[c.led] == HIGH && mockEtatBroche[PIN_LED_VERTE] + mockEtatBroche[PIN_LED_ORANGE] + mockEtatBroche[PIN_LED_ROUGE] == 1, "une seule LED");
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  }
}
static void test_decalageContinuIgnore() {
  reinit(); son(10); decalageMicro = 15; avancer(400);                      // micro un peu decale : l'ecart-type l'ignore
  VERIFIER(PROCHE(niveauDb, 55.0, 1.0), "un decalage constant du micro ne change pas le niveau");
}
static void test_maxEtLeq() {
  reinit(); son(10); avancer(5000); son(300); avancer(500); son(10); avancer(5000);
  VERIFIER(maxDb > 80, "le maximum garde le pic de bruit");
  VERIFIER(niveauDb < 60, "le niveau instantane est redescendu");
  VERIFIER(nbSecondes >= 10, "10 secondes d'historique");
  float leq = niveauMoyenLeq(niveauxSeconde, nbSecondes);
  VERIFIER(leq > niveauDb + 4 && leq < maxDb, "Leq : entre le calme et le pic (l'energie du pic pese lourd)");
  VERIFIER(ecran.lignes[1].find("Leq") == 0 && ecran.lignes[1].find("Max") != std::string::npos, "ecran : Leq et Max");
}
static void test_calibrationBouton() {
  reinit(); son(40.0);                                                     // un son que le telephone mesure a 60 dB
  avancer(500);
  VERIFIER(fabs(niveauDb - 60.0) > 3.0, "avant calibration : fausse (67 dB)");
  appui(200); avancer(500);
  VERIFIER(PROCHE(niveauDb, 60.0, 1.0), "apres calibration : 60 dB");
  VERIFIER(mockSerialSortie.find("Calibration : decalage") != std::string::npos, "serie");
  son(80.0); avancer(500);
  VERIFIER(PROCHE(niveauDb, 66.0, 1.0), "x2 en amplitude : +6 dB");
}
static void test_appuiLongRemetAZero() {
  reinit(); son(350); avancer(2000); son(10); avancer(1000);
  VERIFIER(maxDb > 80 && nbSecondes > 0, "des mesures");
  appui(1800);
  VERIFIER(maxDb < 60 && nbSecondes <= 1, "appui long : maximum et Leq remis a zero");
  VERIFIER(mockSerialSortie.find("remis a zero") != std::string::npos, "serie");
}
static void test_dangerNOubliePas() {
  reinit(); son(360); avancer(700);
  VERIFIER(mockEtatBroche[PIN_LED_ROUGE] == HIGH && ecran.lignes[0].find("DANGER") != std::string::npos, "danger au-dessus de 85 dB");
  son(5); avancer(700);
  VERIFIER(mockEtatBroche[PIN_LED_ROUGE] == LOW && mockEtatBroche[PIN_LED_VERTE] == HIGH, "retour au calme");
}

int main() {
  test_rms(); test_decibels(); test_energie(); test_setup(); test_niveaux(); test_decalageContinuIgnore(); test_maxEtLeq();
  test_calibrationBouton(); test_appuiLongRemetAZero(); test_dangerNOubliePas();
  mockAnalogHook = nullptr;
  printf("TP43 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
