// Tests unitaires du TP 04 - Gardien de plante.
#include "Arduino.h"
#include "../../04-gardien-plante-intelligent/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void reinit(int brut = 600) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockMillis = 0; mockSerialSortie.clear();
  etatPlante = ETAT_OK; humiditePourcent = 0; valeurBrute = 0;
  capteurAlimente = false; debutAlimentationMs = 0; derniereMesureMs = 0;
  setup();
  mockEtatBroche[PIN_CAPTEUR] = brut;
}
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 2) { mockMillis += 2; loop(); } }

static void test_conversion() {
  VERIFIER(PROCHE(brutVersPourcent(800), 0, 1e-4), "sec = 0 %");
  VERIFIER(PROCHE(brutVersPourcent(400), 100, 1e-4), "eau = 100 %");
  VERIFIER(PROCHE(brutVersPourcent(600), 50, 1e-4), "milieu = 50 %");
  VERIFIER(PROCHE(brutVersPourcent(700), 25, 1e-4), "700 = 25 %");
  VERIFIER(brutVersPourcent(1023) == 0, "plafonne a 0 %");
  VERIFIER(brutVersPourcent(0) == 100, "plafonne a 100 %");
}
static void test_etats() {
  VERIFIER(calculerEtat(10, ETAT_OK) == ETAT_SOIF, "10 % soif");
  VERIFIER(calculerEtat(29.9, ETAT_OK) == ETAT_SOIF, "29,9 soif");
  VERIFIER(calculerEtat(30, ETAT_OK) == ETAT_OK, "30 ok");
  VERIFIER(calculerEtat(50, ETAT_OK) == ETAT_OK, "50 ok");
  VERIFIER(calculerEtat(70, ETAT_OK) == ETAT_OK, "70 ok");
  VERIFIER(calculerEtat(70.1, ETAT_OK) == ETAT_TROP_ARROSE, "70,1 trop");
  VERIFIER(calculerEtat(95, ETAT_OK) == ETAT_TROP_ARROSE, "95 trop");
}
static void test_hysteresis() {
  VERIFIER(calculerEtat(31, ETAT_SOIF) == ETAT_SOIF, "reste soif a 31 %");
  VERIFIER(calculerEtat(32.9, ETAT_SOIF) == ETAT_SOIF, "reste soif a 32,9");
  VERIFIER(calculerEtat(33, ETAT_SOIF) == ETAT_OK, "sort de soif a 33");
  VERIFIER(calculerEtat(68, ETAT_TROP_ARROSE) == ETAT_TROP_ARROSE, "reste trop a 68");
  VERIFIER(calculerEtat(67, ETAT_TROP_ARROSE) == ETAT_OK, "sort de trop a 67");
}
static void test_messages() {
  VERIFIER(strstr(messageEtat(ETAT_SOIF), "soif") != NULL, "msg soif");
  VERIFIER(strstr(messageEtat(ETAT_TROP_ARROSE), "trop") != NULL, "msg trop");
  VERIFIER(strstr(messageEtat(ETAT_OK), "bien") != NULL, "msg ok");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_ALIM_CAPTEUR] == OUTPUT, "alim en sortie");
  VERIFIER(mockEtatBroche[PIN_ALIM_CAPTEUR] == LOW, "capteur eteint");
  VERIFIER(mockModeBroche[PIN_LED_ROUGE] == OUTPUT && mockModeBroche[PIN_LED_VERTE] == OUTPUT && mockModeBroche[PIN_LED_BLEUE] == OUTPUT, "LED en sortie");
}
static void test_ledsParMesure() {
  int brut[] = {780, 600, 420};
  int rouge[] = {1, 0, 0}, vert[] = {0, 1, 0}, bleu[] = {0, 0, 1};
  for (int i = 0; i < 3; i++) {
    reinit(brut[i]); avancer(1100);
    VERIFIER(mockEtatBroche[PIN_LED_ROUGE] == rouge[i], "led rouge");
    VERIFIER(mockEtatBroche[PIN_LED_VERTE] == vert[i], "led verte");
    VERIFIER(mockEtatBroche[PIN_LED_BLEUE] == bleu[i], "led bleue");
  }
}
static void test_alimentationCapteur() {
  reinit(600);
  bool aEteSouslTension = false; int nbAllume = 0; int precedent = LOW;
  for (int i = 0; i < 1100; i++) {            // 2,2 secondes par pas de 2 ms
    avancer(2);
    int a = mockEtatBroche[PIN_ALIM_CAPTEUR];
    if (a == HIGH) aEteSouslTension = true;
    if (a == HIGH && precedent == LOW) nbAllume++;
    precedent = a;
  }
  VERIFIER(aEteSouslTension, "capteur alimente pendant la mesure");
  VERIFIER(nbAllume == 2, "2 mesures en 2,2 s");
}
static void test_capteurCoupeEntreMesures() {
  reinit(600); avancer(1100);               // une mesure terminée
  avancer(300);
  VERIFIER(mockEtatBroche[PIN_ALIM_CAPTEUR] == LOW, "capteur coupe entre les mesures");
}
static void test_messageSerie() {
  reinit(780); avancer(1100);
  VERIFIER(mockSerialSortie.find("Valeur brute : 780") != std::string::npos, "valeur brute affichee");
  VERIFIER(mockSerialSortie.find("soif") != std::string::npos, "message soif");
}
static void test_scenarioArrosage() {
  reinit(780); avancer(1100);
  VERIFIER(mockEtatBroche[PIN_LED_ROUGE] == HIGH, "debut : soif");
  mockEtatBroche[PIN_CAPTEUR] = 600; avancer(1100);
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "arrose : ok");
  mockEtatBroche[PIN_CAPTEUR] = 410; avancer(1100);
  VERIFIER(mockEtatBroche[PIN_LED_BLEUE] == HIGH, "trop arrose : bleu");
}

int main() {
  test_conversion(); test_etats(); test_hysteresis(); test_messages(); test_setup();
  test_ledsParMesure(); test_alimentationCapteur(); test_capteurCoupeEntreMesures();
  test_messageSerie(); test_scenarioArrosage();
  printf("TP04 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
