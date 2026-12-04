// Tests unitaires du TP 37 - Détecteur de gel et de verglas (DHT22 simulé).
#include "Arduino.h"
#include "DHT.h"
#include "LiquidCrystal_I2C.h"
#include "../../37-detecteur-gel-verglas/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 50) { mockMillis += 50; loop(); } }
static void meteo(float t, float h) { mockDhtTemperature = t; mockDhtHumidite = h; }

static void reinit(float t = 12, float h = 60) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0; meteo(t, h);
  niveau = NIVEAU_AUCUN; mesureValide = false; erreurCapteur = false; derniereMesureMs = 0; dernierChangementMs = 0;
  afficherConseil = false; bipsRestants = 0; bipActif = false; redessiner = true;
  ecran.clear(); setup(); avancer(2500);
}

static void test_pointRosee() {
  VERIFIER(PROCHE(calculerPointRosee(20, 50), 9.3, 0.2), "20 C / 50 % : 9,3 C");
  VERIFIER(PROCHE(calculerPointRosee(5, 100), 5.0, 0.01), "100 % : point de rosee = temperature");
  VERIFIER(PROCHE(calculerPointRosee(0, 90), -1.4, 0.2), "0 C / 90 % : -1,4 C");
  VERIFIER(calculerPointRosee(-3, 70) < -3.0, "rosee toujours sous la temperature");
  VERIFIER(!isnan(calculerPointRosee(10, 0)), "humidite 0 : pas de plantage");
}
static void test_niveaux() {
  VERIFIER(calculerNiveau(10, 50) == NIVEAU_AUCUN && calculerNiveau(4.1, 99) == NIVEAU_AUCUN, "pas de gel");
  VERIFIER(calculerNiveau(4, 50) == NIVEAU_RISQUE && calculerNiveau(1.1, 99) == NIVEAU_RISQUE, "risque");
  VERIFIER(calculerNiveau(1, 60) == NIVEAU_GEL && calculerNiveau(-5, 30) == NIVEAU_GEL && calculerNiveau(-5, 84.9) == NIVEAU_GEL, "gel probable (air sec)");
  VERIFIER(calculerNiveau(1, 85) == NIVEAU_VERGLAS && calculerNiveau(-2, 95) == NIVEAU_VERGLAS, "verglas (air humide)");
  VERIFIER(strcmp(nomNiveau(3), "VERGLAS !") == 0 && strlen(nomNiveau(1)) <= 16 && strlen(conseil(3)) <= 16, "textes tiennent sur l'ecran");
  VERIFIER(mesureValable(5, 60) && !mesureValable(NAN, 60) && !mesureValable(5, 130), "mesure valable");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_LED_BLEUE] == OUTPUT && mockModeBroche[PIN_BUZZER] == OUTPUT, "sorties");
  VERIFIER(niveau == NIVEAU_AUCUN && mockEtatBroche[PIN_LED_BLEUE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "pas de gel : LED bleue");
  VERIFIER(ecran.lignes[0].find("12C 60% Td4") == 0, "ecran : T, H et point de rosee");
}
static void test_chaqueNiveauEnDirect() {
  reinit(); meteo(3, 70); avancer(2500);
  VERIFIER(niveau == NIVEAU_RISQUE && mockEtatBroche[PIN_LED_ORANGE] == HIGH && mockEtatBroche[PIN_LED_BLEUE] == LOW, "risque : orange");
  VERIFIER(mockNbTone == 0, "pas de bip pour un simple risque");
  meteo(-2, 40); avancer(2500);
  VERIFIER(niveau == NIVEAU_GEL && mockEtatBroche[PIN_LED_ROUGE] == HIGH && mockEtatBroche[PIN_LED_ORANGE] == LOW, "gel : rouge");
  VERIFIER(mockNbTone == 1, "1 bip");
  meteo(-2, 95); avancer(2500);
  VERIFIER(niveau == NIVEAU_VERGLAS && mockEtatBroche[PIN_LED_ROUGE] == HIGH, "verglas : rouge");
  VERIFIER(mockNbTone == 4, "3 bips de plus pour le verglas");
  VERIFIER(mockSerialSortie.find("VERGLAS ! : Roule doucement") != std::string::npos, "serie");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_gelee_blanche() {
  reinit(); meteo(-1.0, 96); avancer(2500);
  VERIFIER(mockSerialSortie.find("Gelee blanche probable") != std::string::npos, "message de gelee blanche");
}
static void test_pasDeBipsRepetes() {
  reinit(-3, 96); avancer(3000);
  int n = mockNbTone; avancer(40000);
  VERIFIER(n == 3 && mockNbTone == n, "3 bips une fois");
}
static void test_retourAuBeauTemps() {
  reinit(-3, 96); avancer(3000);
  meteo(9, 55); avancer(2500);
  VERIFIER(niveau == NIVEAU_AUCUN && mockEtatBroche[PIN_LED_BLEUE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "retour au beau temps");
}
static void test_alternance() {
  reinit(-3, 96);
  bool nom = false, conseilVu = false;
  for (int i = 0; i < 200; i++) { avancer(50); if (ecran.lignes[1].find("VERGLAS !") == 0) nom = true; if (ecran.lignes[1].find("Roule doucement") == 0) conseilVu = true; }
  VERIFIER(nom && conseilVu, "ligne 2 alterne : niveau / conseil");
}
static void test_capteurEnPanne() {
  reinit(); meteo(NAN, NAN); avancer(2500);
  VERIFIER(erreurCapteur && ecran.lignes[0].find("Capteur DHT ?") == 0, "erreur affichee");
  VERIFIER(mockEtatBroche[PIN_LED_BLEUE] + mockEtatBroche[PIN_LED_ORANGE] + mockEtatBroche[PIN_LED_ROUGE] == 0, "LED eteintes");
  meteo(8, 50); avancer(2500);
  VERIFIER(!erreurCapteur && niveau == NIVEAU_AUCUN, "reprise");
}
static void test_negatifsAffiches() {
  reinit(-12.4, 80); avancer(2500);
  VERIFIER(ecran.lignes[0].find("-12C 80% Td-15") == 0, "temperatures negatives");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}

int main() {
  test_pointRosee(); test_niveaux(); test_setup(); test_chaqueNiveauEnDirect(); test_gelee_blanche();
  test_pasDeBipsRepetes(); test_retourAuBeauTemps(); test_alternance(); test_capteurEnPanne(); test_negatifsAffiches();
  printf("TP37 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
