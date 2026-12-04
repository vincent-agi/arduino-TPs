// Tests unitaires du TP 13 - Alcootest à levures (capteur de gaz simulé).
#include "Arduino.h"
#include "../../13-alcootest-levures/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
// Valeur lue pour une résistance de capteur Rs donnée (pont diviseur avec RL)
static int brutPourRs(double rsKohms) { return (int)lround(1023.0 * RESISTANCE_CHARGE_KOHMS / (rsKohms + RESISTANCE_CHARGE_KOHMS)); }
static int ledsAllumees() { int n = 0; for (int i = 0; i < NB_LEDS; i++) n += mockEtatBroche[PINS_LEDS[i]]; return n; }

static void reinit(int brut = 300) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON_CALIBRATION] = HIGH;
  mockEtatBroche[PIN_CAPTEUR_GAZ] = brut;
  mockMillis = 1000; mockSerialSortie.clear();
  boutonPrecedent = HIGH; dernierAppuiMs = 0; derniereMesureMs = 0; dernierAffichageMs = 0;
  niveauActuel = 0; rapportActuel = 1; indiceActuel = 0; indiceMax = 0; erreurSignalee = false;
  setup();
}
static void reinitPret(int brutAirPropre = 300) { reinit(brutAirPropre); avancer(31000); }

static void test_resistance() {
  VERIFIER(brutVersResistanceKohms(0) == -1.0, "0 : impossible");
  VERIFIER(brutVersResistanceKohms(1023) == 0.0, "1023 : 0 ohm");
  VERIFIER(PROCHE(brutVersResistanceKohms(512), 10.0 * 511.0 / 512.0, 1e-3), "milieu = RL");
  VERIFIER(PROCHE(brutVersResistanceKohms(brutPourRs(25)), 25, 0.3), "25 kohms retrouves");
  VERIFIER(PROCHE(brutVersResistanceKohms(brutPourRs(2)), 2, 0.05), "2 kohms retrouves");
  VERIFIER(brutVersResistanceKohms(800) < brutVersResistanceKohms(300), "plus de gaz = brut plus haut = Rs plus bas");
}
static void test_rapport() {
  VERIFIER(PROCHE(calculerRapport(10, 10), 1.0, 1e-6), "air propre");
  VERIFIER(PROCHE(calculerRapport(5, 10), 0.5, 1e-6), "moitie");
  VERIFIER(calculerRapport(5, 0) == 1.0, "R0 inconnu");
  VERIFIER(calculerRapport(-1, 10) == 1.0, "Rs invalide");
}
static void test_niveaux() {
  VERIFIER(niveauDepuisRapport(1.0) == 0 && niveauDepuisRapport(0.85) == 0, "air propre");
  VERIFIER(niveauDepuisRapport(0.84) == 1 && niveauDepuisRapport(0.65) == 1, "niveau 1");
  VERIFIER(niveauDepuisRapport(0.64) == 2 && niveauDepuisRapport(0.45) == 2, "niveau 2");
  VERIFIER(niveauDepuisRapport(0.44) == 3 && niveauDepuisRapport(0.25) == 3, "niveau 3");
  VERIFIER(niveauDepuisRapport(0.24) == 4 && niveauDepuisRapport(0.0) == 4, "niveau 4");
  VERIFIER(niveauDepuisRapport(1.5) == 0, "au-dessus de 1 : air propre");
}
static void test_indice() {
  VERIFIER(indiceGazPourcent(1.0) == 0.0, "0 %");
  VERIFIER(PROCHE(indiceGazPourcent(0.5), 50, 1e-4), "50 %");
  VERIFIER(indiceGazPourcent(0.0) == 100.0, "100 %");
  VERIFIER(indiceGazPourcent(1.4) == 0.0 && indiceGazPourcent(-1) == 100.0, "bornes");
}
static void test_chauffe() {
  reinit();
  VERIFIER(etat == ETAT_CHAUFFE, "chauffe au demarrage");
  int fronts = 0, avant = 0;
  for (int i = 0; i < 400; i++) {            // 4 s : la LED 1 clignote, les autres restent eteintes
    avancer(10);
    int l1 = mockEtatBroche[PINS_LEDS[0]];
    if (l1 && !avant) fronts++;
    avant = l1;
    VERIFIER(mockEtatBroche[PINS_LEDS[1]] + mockEtatBroche[PINS_LEDS[2]] + mockEtatBroche[PINS_LEDS[3]] == 0, "autres LED eteintes");
  }
  VERIFIER(fronts >= 3, "LED 1 clignote pendant la chauffe");
  VERIFIER(etat == ETAT_CHAUFFE, "toujours en chauffe a 4 s");
  VERIFIER(mockSerialSortie.find("Chauffe") != std::string::npos, "message chauffe");
}
static void test_calibration() {
  reinit(300); avancer(31000);
  VERIFIER(etat == ETAT_MESURE, "mesure apres 30 s");
  VERIFIER(PROCHE(resistanceAirR0, brutVersResistanceKohms(300), 0.3), "R0 = Rs de l'air propre");
  VERIFIER(mockSerialSortie.find("Pret !") != std::string::npos, "message pret");
  avancer(1000);
  VERIFIER(ledsAllumees() == 0, "air propre : aucune LED");
}
static void test_barreDeLed() {
  int rs[] = {24, 20, 14, 8, 3};     // R0 = 24,1 kohms
  int attendu[] = {0, 1, 2, 3, 4};
  for (int i = 0; i < 5; i++) {
    reinitPret(300);
    mockEtatBroche[PIN_CAPTEUR_GAZ] = brutPourRs(rs[i]); avancer(500);
    VERIFIER(niveauActuel == attendu[i], "niveau attendu");
    VERIFIER(ledsAllumees() == attendu[i], "nombre de LED = niveau");
    for (int l = 0; l < NB_LEDS; l++)
      VERIFIER(mockEtatBroche[PINS_LEDS[l]] == (l < attendu[i] ? HIGH : LOW), "les N premieres LED");
  }
}
static void test_fermentationEvolution() {
  reinitPret(300);
  int niveaux[] = {0, 1, 2, 3, 4, 3, 1, 0};
  int rs[] = {24, 19, 13, 8, 3, 8, 19, 24};
  for (int i = 0; i < 8; i++) {
    mockEtatBroche[PIN_CAPTEUR_GAZ] = brutPourRs(rs[i]); avancer(400);
    VERIFIER(ledsAllumees() == niveaux[i], "la barre suit la fermentation");
  }
  VERIFIER(indiceMax > 80, "indice max memorise");
}
static void test_sortieCsv() {
  reinitPret(300); mockSerialSortie.clear();
  mockEtatBroche[PIN_CAPTEUR_GAZ] = brutPourRs(8); avancer(6500);
  VERIFIER(mockSerialSortie.find(",") != std::string::npos, "lignes CSV");
  int lignes = 0; for (char c : mockSerialSortie) if (c == '\n') lignes++;
  VERIFIER(lignes >= 3 && lignes <= 4, "une ligne toutes les 2 s");
}
static void test_recalibration() {
  reinitPret(300);
  mockEtatBroche[PIN_CAPTEUR_GAZ] = brutPourRs(8); avancer(300);
  VERIFIER(ledsAllumees() == 3, "niveau 3 avant");
  mockEtatBroche[PIN_BOUTON_CALIBRATION] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON_CALIBRATION] = HIGH; avancer(100);
  VERIFIER(etat == ETAT_CHAUFFE, "bouton : nouvelle calibration");
  avancer(31000);
  VERIFIER(etat == ETAT_MESURE && PROCHE(resistanceAirR0, 8, 0.3), "nouvelle reference = ancien gaz");
  avancer(500);
  VERIFIER(ledsAllumees() == 0, "devient le nouveau zero");
}
static void test_capteurAbsent() {
  reinit(0); avancer(1000);
  VERIFIER(etat == ETAT_ERREUR, "erreur");
  VERIFIER(mockSerialSortie.find("ERREUR") != std::string::npos, "message erreur");
  size_t p = mockSerialSortie.find("ERREUR");
  avancer(5000);
  VERIFIER(mockSerialSortie.find("ERREUR", p + 1) == std::string::npos, "message une seule fois");
  bool toutes = false;
  for (int i = 0; i < 120; i++) { avancer(10); if (ledsAllumees() == 4) toutes = true; }
  VERIFIER(toutes, "toutes les LED clignotent en erreur");
  mockEtatBroche[PIN_CAPTEUR_GAZ] = 300; avancer(500);
  VERIFIER(etat == ETAT_CHAUFFE, "retour du capteur : on recommence la chauffe");
}

int main() {
  test_resistance(); test_rapport(); test_niveaux(); test_indice(); test_chauffe(); test_calibration();
  test_barreDeLed(); test_fermentationEvolution(); test_sortieCsv(); test_recalibration(); test_capteurAbsent();
  printf("TP13 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
