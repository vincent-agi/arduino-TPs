// Tests unitaires du TP 21 - Inspecteur de la chaîne du froid (sonde DS18B20 simulée).
#include "Arduino.h"
#include "OneWire.h"
#include "DallasTemperature.h"
#include "../../21-inspecteur-chaine-froid/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancerMs(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 50) { mockMillis += 50; loop(); } }
static void avancerMin(double minutes) { avancerMs((unsigned long)(minutes * 60000.0)); }

static void reinit(float temp = 3.0) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockMillis = 1000; mockSerialSortie.clear(); mockDsTemperature = temp; mockDsNbRequetes = 0;
  temperatureC = 0; temperatureConnue = false; conversionEnCours = false; derniereMesureMs = 0; dernierEchantillonMs = 0;
  dernierAffichageMs = 0; cumulHorsFroidMinutes = 0; nbDoublementsBacteries = 0; statut = STATUT_OK; nbErreursSonde = 0;
  temperatureMin = 100; temperatureMax = -100; penteCParMinute = 0; dernierePenteMs = 0;
  setup();
}

static void test_horsFroid() {
  VERIFIER(!estHorsFroid(4.0) && !estHorsFroid(-18) && !estHorsFroid(0), "4 C : encore au froid");
  VERIFIER(estHorsFroid(4.1) && estHorsFroid(20) && estHorsFroid(70), "au-dessus de 4 C");
}
static void test_doublement() {
  VERIFIER(tempsDoublementMinutes(3) == 0 && tempsDoublementMinutes(-20) == 0, "au froid : pas de croissance");
  VERIFIER(tempsDoublementMinutes(8) == 180, "8 C : 3 h");
  VERIFIER(tempsDoublementMinutes(15) == 90, "15 C : 1 h 30");
  VERIFIER(tempsDoublementMinutes(25) == 40, "25 C : 40 min");
  VERIFIER(tempsDoublementMinutes(37) == 20, "37 C : 20 min (le plus rapide)");
  VERIFIER(tempsDoublementMinutes(70) == 0, "au-dessus de 60 C : bacteries detruites");
  VERIFIER(tempsDoublementMinutes(37) < tempsDoublementMinutes(15) && tempsDoublementMinutes(15) < tempsDoublementMinutes(8), "plus chaud = plus rapide");
}
static void test_puissance() {
  VERIFIER(facteurMultiplication(0) == 1.0, "0 doublement = x1");
  VERIFIER(facteurMultiplication(3) == 8.0, "3 doublements = x8");
  VERIFIER(facteurMultiplication(10) == 1024.0, "10 doublements = x1024");
  VERIFIER(PROCHE(facteurMultiplication(0.5), 1.4142, 0.001), "demi-doublement = x1,41");
}
static void test_statut() {
  VERIFIER(calculerStatut(3, 0) == STATUT_OK, "au froid");
  VERIFIER(calculerStatut(10, 30) == STATUT_ALERTE, "hors froid, temps ok");
  VERIFIER(calculerStatut(10, 119.9) == STATUT_ALERTE, "juste avant 2 h");
  VERIFIER(calculerStatut(10, 120) == STATUT_ROMPUE, "2 h : rompue");
  VERIFIER(calculerStatut(2, 150) == STATUT_ROMPUE, "rompue meme si redescendu au froid");
}
static void test_conversionsEtPente() {
  VERIFIER(PROCHE(millisecondesVersMinutes(60000), 1.0, 1e-9), "60 s = 1 min (facteur 1)");
  VERIFIER(PROCHE(millisecondesVersMinutes(90000), 1.5, 1e-9), "90 s = 1,5 min");
  VERIFIER(PROCHE(calculerPente(4.0, 10.0, 60000), 6.0, 1e-4), "+6 C en 1 min");
  VERIFIER(PROCHE(calculerPente(10.0, 7.0, 120000), -1.5, 1e-4), "-3 C en 2 min");
  VERIFIER(calculerPente(5, 5, 0) == 0.0, "duree nulle");
  VERIFIER(temperatureValable(3.5) && !temperatureValable(-127.0) && !temperatureValable(200.0), "temperatures valables");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_LED_BLEUE] == OUTPUT && mockModeBroche[PIN_LED_ROUGE] == OUTPUT, "LED en sortie");
  VERIFIER(mockSerialSortie.find("introuvable") == std::string::npos, "sonde detectee");
  reinit(-127.0);
  VERIFIER(mockSerialSortie.find("introuvable") != std::string::npos, "sonde absente signalee");
}
static void test_aliment_au_froid() {
  reinit(3.0); avancerMin(10);
  VERIFIER(statut == STATUT_OK && cumulHorsFroidMinutes == 0.0, "au froid : OK");
  VERIFIER(mockEtatBroche[PIN_LED_BLEUE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "LED bleue");
  VERIFIER(PROCHE(temperatureC, 3.0, 1e-4), "temperature lue");
  VERIFIER(mockSerialSortie.find("CHAINE DU FROID OK") != std::string::npos, "message OK");
}
static void test_cadenceMesure() {
  reinit(3.0); avancerMs(20000);
  VERIFIER(mockDsNbRequetes >= 9 && mockDsNbRequetes <= 11, "une mesure toutes les 2 s");
}
static void test_cumulEtBacteries() {
  reinit(3.0); avancerMin(5);
  mockDsTemperature = 8.0; avancerMin(30);                  // 30 min a 8 C
  VERIFIER(PROCHE(cumulHorsFroidMinutes, 30.0, 0.5), "cumul ~30 min");
  VERIFIER(statut == STATUT_ALERTE && mockEtatBroche[PIN_LED_ROUGE] == HIGH && mockEtatBroche[PIN_LED_BLEUE] == LOW, "LED rouge");
  VERIFIER(PROCHE(nbDoublementsBacteries, 30.0 / 180.0, 0.01), "30 min / 3 h = 1/6 doublement");
  mockDsTemperature = 3.0; avancerMin(20);                  // retour au froid : le temps cumule ne bouge plus
  VERIFIER(PROCHE(cumulHorsFroidMinutes, 30.0, 1.0), "cumul conserve apres retour au froid");
  VERIFIER(statut == STATUT_OK && mockEtatBroche[PIN_LED_BLEUE] == HIGH, "bleue de nouveau");
}
static void test_chaineRompue() {
  reinit(3.0); avancerMin(2);
  mockDsTemperature = 22.0; avancerMin(125);               // plus de 2 h a 22 C
  VERIFIER(statut == STATUT_ROMPUE, "rompue apres 2 h");
  VERIFIER(cumulHorsFroidMinutes >= 120, "cumul >= 120");
  VERIFIER(mockSerialSortie.find("ROMPUE") != std::string::npos, "message rompue");
  int fronts = 0, avant = 0;
  for (int i = 0; i < 200; i++) { avancerMs(50); int r = mockEtatBroche[PIN_LED_ROUGE]; if (r && !avant) fronts++; avant = r; }
  VERIFIER(fronts >= 8 && mockEtatBroche[PIN_LED_BLEUE] == LOW, "LED rouge clignote, bleue eteinte");
  mockDsTemperature = 2.0; avancerMin(10);
  VERIFIER(statut == STATUT_ROMPUE, "une chaine rompue reste rompue meme au froid");
}
static void test_croissanceChaude() {
  reinit(3.0); avancerMin(1);
  mockDsTemperature = 37.0; avancerMin(60);                // 1 h a 37 C : 3 doublements
  VERIFIER(PROCHE(nbDoublementsBacteries, 3.0, 0.1), "1 h a 37 C = 3 doublements");
  VERIFIER(PROCHE(facteurMultiplication(nbDoublementsBacteries), 8.0, 0.8), "bacteries x8");
}
static void test_erreurSonde() {
  reinit(3.0); avancerMin(1);
  mockDsTemperature = DEVICE_DISCONNECTED_C; avancerMs(6000);
  VERIFIER(statut == STATUT_ERREUR && nbErreursSonde >= 1, "erreur detectee");
  VERIFIER(mockSerialSortie.find("ERREUR") != std::string::npos, "message");
  bool bleueVue = false, rougeVue = false;
  for (int i = 0; i < 40; i++) { avancerMs(50); if (mockEtatBroche[PIN_LED_BLEUE]) bleueVue = true; if (mockEtatBroche[PIN_LED_ROUGE]) rougeVue = true; }
  VERIFIER(bleueVue && rougeVue, "bleue et rouge alternent");
  mockDsTemperature = 3.0; avancerMs(6000);
  VERIFIER(statut == STATUT_OK, "reprise apres erreur");
}
static void test_erreurNeComptePasLeTemps() {
  reinit(10.0); avancerMin(5);
  float avant = cumulHorsFroidMinutes;
  mockDsTemperature = DEVICE_DISCONNECTED_C; avancerMin(10);
  VERIFIER(PROCHE(cumulHorsFroidMinutes, avant, 0.01), "pas de temps ajoute pendant une erreur");
}
static void test_penteEtInertie() {
  reinit(2.0); avancerMin(1.2);
  mockDsTemperature = 2.0; avancerMin(1.2);
  VERIFIER(PROCHE(penteCParMinute, 0.0, 0.05), "pente nulle si stable");
  for (int m = 0; m < 6; m++) { mockDsTemperature = 2.0 + (m + 1) * 1.0; avancerMin(1); }   // +1 C par minute
  VERIFIER(PROCHE(penteCParMinute, 1.0, 0.3), "pente ~ +1 C/min");
}
static void test_minMax() {
  reinit(3.0); avancerMin(2); mockDsTemperature = 12.0; avancerMin(2); mockDsTemperature = 6.0; avancerMin(2);
  VERIFIER(PROCHE(temperatureMin, 3.0, 1e-4) && PROCHE(temperatureMax, 12.0, 1e-4), "min / max");
}

int main() {
  test_horsFroid(); test_doublement(); test_puissance(); test_statut(); test_conversionsEtPente(); test_setup();
  test_aliment_au_froid(); test_cadenceMesure(); test_cumulEtBacteries(); test_chaineRompue(); test_croissanceChaude();
  test_erreurSonde(); test_erreurNeComptePasLeTemps(); test_penteEtInertie(); test_minMax();
  printf("TP21 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
