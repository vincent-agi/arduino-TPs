// Tests unitaires du TP 34 - Indice de chaleur (capteur DHT22 simulé).
#include "Arduino.h"
#include "DHT.h"
#include "LiquidCrystal_I2C.h"
#include "../../34-indice-chaleur-canicule/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 50) { mockMillis += 50; loop(); } }
static void meteo(float t, float h) { mockDhtTemperature = t; mockDhtHumidite = h; }

static void reinit(float t = 22, float h = 50) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0; meteo(t, h);
  niveau = NIVEAU_NORMAL; mesureValide = false; erreurCapteur = false; derniereMesureMs = 0; dernierChangementMs = 0;
  afficherConseil = false; bipsRestants = 0; bipActif = false; redessiner = true;
  ecran.clear(); setup(); avancer(2500);
}

static void test_conversions() {
  VERIFIER(PROCHE(celsiusVersFahrenheit(100), 212, 1e-4) && PROCHE(celsiusVersFahrenheit(0), 32, 1e-4) && PROCHE(celsiusVersFahrenheit(-40), -40, 1e-4), "C -> F");
  VERIFIER(PROCHE(fahrenheitVersCelsius(212), 100, 1e-4) && PROCHE(fahrenheitVersCelsius(95), 35, 1e-4), "F -> C");
}
static void test_indiceChaleur() {
  // Valeurs du tableau officiel du NOAA (en °F) : 90 F / 50 % -> 95 F ; 100 F / 40 % -> 109 F ; 80 F / 40 % -> 80 F
  VERIFIER(PROCHE(indiceChaleurC(fahrenheitVersCelsius(90), 50), fahrenheitVersCelsius(95), 0.6), "90 F, 50 % : 95 F (35 C)");
  VERIFIER(PROCHE(indiceChaleurC(fahrenheitVersCelsius(100), 40), fahrenheitVersCelsius(109), 0.6), "100 F, 40 % : 109 F");
  VERIFIER(PROCHE(indiceChaleurC(fahrenheitVersCelsius(80), 40), fahrenheitVersCelsius(80), 0.6), "80 F, 40 % : 80 F");
  VERIFIER(PROCHE(indiceChaleurC(20, 50), 20, 0.1) && PROCHE(indiceChaleurC(15, 90), 15, 0.1), "pas de chaleur etouffante en dessous de 27 C : ressenti = temperature");
  VERIFIER(indiceChaleurC(32, 80) > indiceChaleurC(32, 40) && indiceChaleurC(32, 40) > indiceChaleurC(32, 10), "plus il est humide, plus on a chaud");
  VERIFIER(indiceChaleurC(35, 60) > 35 && indiceChaleurC(35, 60) < 55, "35 C / 60 % : ressenti plausible");
  for (float t = 27; t < 40; t += 1) VERIFIER(indiceChaleurC(t + 1, 60) >= indiceChaleurC(t, 60), "croit avec la temperature");
  VERIFIER(indiceChaleurC(38, 5) < 40 && indiceChaleurC(38, 5) > 25, "air tres sec : pas d'emballement");
}
static void test_niveaux() {
  VERIFIER(calculerNiveau(26.9) == NIVEAU_NORMAL && calculerNiveau(27) == NIVEAU_PRUDENCE && calculerNiveau(31.9) == NIVEAU_PRUDENCE, "normal / prudence");
  VERIFIER(calculerNiveau(32) == NIVEAU_VIGILANCE && calculerNiveau(40.9) == NIVEAU_VIGILANCE && calculerNiveau(41) == NIVEAU_DANGER && calculerNiveau(60) == NIVEAU_DANGER, "vigilance / danger");
  VERIFIER(strcmp(nomNiveau(3), "DANGER") == 0 && strcmp(conseil(1), "Bois de l'eau") == 0 && strlen(conseil(3)) <= 16, "textes");
  VERIFIER(mesureValable(20, 50) && !mesureValable(NAN, 50) && !mesureValable(20, NAN) && !mesureValable(20, 120), "mesure valable");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BUZZER] == OUTPUT && mockModeBroche[PIN_LED_ROUGE] == OUTPUT, "sorties");
  VERIFIER(mesureValide && niveau == NIVEAU_NORMAL && mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "normal : verte");
  VERIFIER(ecran.lignes[0].find("22C 50% res:22C") == 0, "ecran : T, H, ressenti");
}
static void test_niveauxEnDirect() {
  reinit(); meteo(30, 55); avancer(2500);
  VERIFIER(niveau == NIVEAU_PRUDENCE && mockEtatBroche[PIN_LED_ORANGE] == HIGH && mockEtatBroche[PIN_LED_VERTE] == LOW, "prudence : orange");
  meteo(32, 50); avancer(2500);
  VERIFIER(niveau == NIVEAU_VIGILANCE && mockEtatBroche[PIN_LED_ORANGE] == HIGH, "vigilance : orange");
  VERIFIER(mockNbTone == 1, "1 bip en vigilance");
  meteo(38, 70); avancer(2500);
  VERIFIER(niveau == NIVEAU_DANGER && mockEtatBroche[PIN_LED_ROUGE] == HIGH && mockEtatBroche[PIN_LED_ORANGE] == LOW, "danger : rouge");
  VERIFIER(mockNbTone == 4, "3 bips en danger (1 + 3)");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  VERIFIER(mockSerialSortie.find("DANGER : Reste a l'ombre!") != std::string::npos, "serie");
}
static void test_pasDeBipsRepetes() {
  reinit(); meteo(38, 70); avancer(3000);
  int n = mockNbTone; avancer(30000);
  VERIFIER(n == 3 && mockNbTone == n, "3 bips une fois, pas en boucle");
}
static void test_alternanceNomConseil() {
  reinit(); meteo(36, 65); avancer(2500);
  bool vuNom = false, vuConseil = false;
  for (int i = 0; i < 200; i++) { avancer(50); if (ecran.lignes[1].find("DANGER") == 0 || ecran.lignes[1].find("Vigilance") == 0) vuNom = true; if (ecran.lignes[1].find("Evite l'effort") == 0 || ecran.lignes[1].find("Reste a l'ombre!") == 0) vuConseil = true; }
  VERIFIER(vuNom && vuConseil, "la ligne 2 alterne : niveau / conseil");
}
static void test_capteurEnPanne() {
  reinit(); meteo(NAN, NAN); avancer(2500);
  VERIFIER(erreurCapteur && !mesureValide && ecran.lignes[0].find("Capteur DHT ?") == 0, "message d'erreur");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] + mockEtatBroche[PIN_LED_ORANGE] + mockEtatBroche[PIN_LED_ROUGE] == 0, "LED eteintes");
  VERIFIER(mockSerialSortie.find("ERREUR") != std::string::npos, "serie");
  meteo(24, 50); avancer(2500);
  VERIFIER(!erreurCapteur && mesureValide, "reprise");
}
static void test_depart_en_danger() {
  reinit(41, 70);
  VERIFIER(niveau == NIVEAU_DANGER && mockNbTone >= 1, "demarrage en plein danger : alerte tout de suite");
}

int main() {
  test_conversions(); test_indiceChaleur(); test_niveaux(); test_setup(); test_niveauxEnDirect(); test_pasDeBipsRepetes();
  test_alternanceNomConseil(); test_capteurEnPanne(); test_depart_en_danger();
  printf("TP34 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
