// Tests unitaires du TP 03 - Station météo connectée (Cloud et capteur simulés).
#include "Arduino.h"
#include "../../03-station-meteo-connectee/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void reinit() {
  mockMillis = 0; mockSerialSortie.clear();
  mockDhtTemperature = 20.0; mockDhtHumidite = 50.0; mockDhtNbLectures = 0;
  mockCloudNbProprietes = 0; mockCloudNbUpdate = 0; mockCloudDemarre = false;
  temperature = temperatureMoyenne = humidite = pointRosee = 0; alerteGel = false;
  nbMesuresStockees = 0; prochaineCase = 0; nbErreursLecture = 0; derniereMesureMs = 0;
  setup();
}
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }

static void test_pointRosee() {
  VERIFIER(PROCHE(calculerPointRosee(20, 50), 9.3, 0.2), "20 C / 50 % -> 9,3 C");
  VERIFIER(PROCHE(calculerPointRosee(25, 100), 25.0, 0.01), "100 % -> point de rosee = temperature");
  VERIFIER(PROCHE(calculerPointRosee(30, 70), 23.9, 0.3), "30 C / 70 % -> 23,9 C");
  VERIFIER(calculerPointRosee(20, 30) < calculerPointRosee(20, 60), "air plus sec = rosee plus basse");
  VERIFIER(!isnan(calculerPointRosee(20, 0)), "humidite 0 sans plantage");
  VERIFIER(calculerPointRosee(15, 40) < 15, "rosee <= temperature");
}
static void test_moyenne() {
  reinit();
  VERIFIER(calculerMoyenne() == 0.0, "pas de mesure = 0");
  ajouterMesure(10); ajouterMesure(20);
  VERIFIER(PROCHE(calculerMoyenne(), 15.0, 1e-6), "moyenne de 2");
  ajouterMesure(30); ajouterMesure(40); ajouterMesure(50);
  VERIFIER(PROCHE(calculerMoyenne(), 30.0, 1e-6), "moyenne de 5");
  ajouterMesure(60);                       // écrase le 10
  VERIFIER(nbMesuresStockees == 5, "memoire limitee a 5");
  VERIFIER(PROCHE(calculerMoyenne(), 40.0, 1e-6), "moyenne glissante (20..60)");
}
static void test_confort() {
  VERIFIER(strcmp(decrireConfort(-2, 50), "Il gele !") == 0, "gel");
  VERIFIER(strcmp(decrireConfort(0, 50), "Il gele !") == 0, "0 C = gel");
  VERIFIER(strcmp(decrireConfort(35, 50), "Il fait tres chaud") == 0, "canicule");
  VERIFIER(strcmp(decrireConfort(20, 20), "Air sec") == 0, "sec");
  VERIFIER(strcmp(decrireConfort(20, 85), "Air humide") == 0, "humide");
  VERIFIER(strcmp(decrireConfort(20, 50), "Confortable") == 0, "confortable");
}
static void test_mesureValable() {
  VERIFIER(mesureValable(20, 50), "valable");
  VERIFIER(!mesureValable(NAN, 50), "temp NaN");
  VERIFIER(!mesureValable(20, NAN), "hum NaN");
}
static void test_setupCloud() {
  reinit();
  VERIFIER(mockCloudDemarre, "Cloud demarre");
  VERIFIER(mockCloudNbProprietes == 5, "5 proprietes declarees");
  VERIFIER(mockDhtNbLectures == 0, "pas de mesure avant 2 s");
}
static void test_boucleCloudEtCadence() {
  reinit();
  avancer(10000);
  VERIFIER(mockCloudNbUpdate >= 990, "ArduinoCloud.update() appele a chaque loop");
  VERIFIER(mockDhtNbLectures == 5, "1 mesure toutes les 2 s");
}
static void test_mesureNormale() {
  reinit(); mockDhtTemperature = 22.5; mockDhtHumidite = 45;
  avancer(2100);
  VERIFIER(PROCHE(temperature, 22.5, 1e-4) && PROCHE(humidite, 45, 1e-4), "valeurs recopiees");
  VERIFIER(PROCHE(temperatureMoyenne, 22.5, 1e-4), "moyenne");
  VERIFIER(PROCHE(pointRosee, calculerPointRosee(22.5, 45), 1e-4), "point de rosee");
  VERIFIER(!alerteGel, "pas de gel");
  VERIFIER(mockSerialSortie.find("Confortable") != std::string::npos, "message confort");
}
static void test_alerteGel() {
  reinit(); mockDhtTemperature = -3; avancer(2100);
  VERIFIER(alerteGel, "alerte gel");
  mockDhtTemperature = 8; avancer(2000);
  VERIFIER(!alerteGel, "alerte levee");
}
static void test_erreurCapteur() {
  reinit(); avancer(2100);
  float tAvant = temperature;
  mockDhtTemperature = NAN; mockDhtHumidite = NAN; avancer(4000);
  VERIFIER(nbErreursLecture == 2, "2 erreurs comptees");
  VERIFIER(temperature == tAvant, "anciennes valeurs conservees");
  VERIFIER(mockSerialSortie.find("Erreur de lecture") != std::string::npos, "message d'erreur");
  mockDhtTemperature = 18; mockDhtHumidite = 55; avancer(2100);
  VERIFIER(PROCHE(temperature, 18, 1e-4), "reprise apres erreur");
}
static void test_moyenneGlissanteEnDirect() {
  reinit();
  float temps[] = {10, 12, 14, 16, 18, 20};
  for (float t : temps) { mockDhtTemperature = t; avancer(2000); }
  VERIFIER(PROCHE(temperatureMoyenne, 16.0, 1e-3), "moyenne des 5 dernieres (12..20)");
}

int main() {
  test_pointRosee(); test_moyenne(); test_confort(); test_mesureValable(); test_setupCloud();
  test_boucleCloudEtCadence(); test_mesureNormale(); test_alerteGel(); test_erreurCapteur();
  test_moyenneGlissanteEnDirect();
  printf("TP03 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
