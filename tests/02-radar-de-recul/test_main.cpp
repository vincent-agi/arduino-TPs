// Tests unitaires du TP 02 - Radar de recul.
#include "Arduino.h"
#include "../../02-radar-de-recul/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockMillis = 0; mockPulseDuree = 0; mockNbPulseIn = 0; mockNbTone = 0; mockSerialSortie.clear();
  derniereMesureMs = debutBipMs = dernierBipMs = 0;
  distanceCm = -1; niveauActuel = NIVEAU_AUCUN;
  setup();
}
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 5) { mockMillis += 5; loop(); } }
// Simule un obstacle à "cm" centimètres : durée = distance x 2 / vitesse
static void obstacleA(float cm) { mockPulseDuree = (unsigned long)(cm * 2.0 / VITESSE_SON_CM_PAR_US); }

static void test_conversion() {
  VERIFIER(dureeVersDistanceCm(0) == -1.0, "0 = pas d'echo");
  VERIFIER(PROCHE(dureeVersDistanceCm(5831), 100.0, 0.1), "5831 us = 100 cm");
  VERIFIER(PROCHE(dureeVersDistanceCm(583), 10.0, 0.1), "583 us = 10 cm");
  VERIFIER(PROCHE(dureeVersDistanceCm(2915), 50.0, 0.1), "2915 us = 50 cm");
}
static void test_niveaux() {
  VERIFIER(calculerNiveau(-1) == NIVEAU_AUCUN, "aucun");
  VERIFIER(calculerNiveau(150) == NIVEAU_VERT, "150 vert");
  VERIFIER(calculerNiveau(50) == NIVEAU_VERT, "50 vert (borne)");
  VERIFIER(calculerNiveau(49.9) == NIVEAU_ORANGE, "49,9 orange");
  VERIFIER(calculerNiveau(20) == NIVEAU_ORANGE, "20 orange (borne)");
  VERIFIER(calculerNiveau(19.9) == NIVEAU_ROUGE, "19,9 rouge");
  VERIFIER(calculerNiveau(8) == NIVEAU_ROUGE, "8 rouge (borne)");
  VERIFIER(calculerNiveau(7.9) == NIVEAU_COLLISION, "7,9 collision");
  VERIFIER(calculerNiveau(0) == NIVEAU_COLLISION, "0 collision");
}
static void test_pauseBips() {
  VERIFIER(pauseEntreBipsMs(NIVEAU_AUCUN) == 0, "muet");
  VERIFIER(pauseEntreBipsMs(NIVEAU_VERT) == 0, "muet vert");
  VERIFIER(pauseEntreBipsMs(NIVEAU_ORANGE) > pauseEntreBipsMs(NIVEAU_ROUGE), "orange plus lent que rouge");
  VERIFIER(pauseEntreBipsMs(NIVEAU_ROUGE) > 0, "rouge bipe");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_TRIG] == OUTPUT && mockModeBroche[PIN_ECHO] == INPUT, "TRIG sortie, ECHO entree");
  VERIFIER(mockModeBroche[PIN_BUZZER] == OUTPUT, "buzzer sortie");
}
static void test_ledsParDistance() {
  float cas[][2] = {{150, 1}, {35, 2}, {12, 3}, {4, 4}};
  for (auto& c : cas) {
    reinit(); obstacleA(c[0]); avancer(200);
    int v = mockEtatBroche[PIN_LED_VERTE], o = mockEtatBroche[PIN_LED_ORANGE], r = mockEtatBroche[PIN_LED_ROUGE];
    int niveau = (int)c[1];
    VERIFIER(v == (niveau == 1), "led verte");
    VERIFIER(o == (niveau == 2), "led orange");
    VERIFIER(r == (niveau >= 3), "led rouge");
    VERIFIER(PROCHE(distanceCm, c[0], 0.5), "distance mesuree");
  }
}
static void test_aucunObstacle() {
  reinit(); mockPulseDuree = 0; avancer(300);
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] + mockEtatBroche[PIN_LED_ORANGE] + mockEtatBroche[PIN_LED_ROUGE] == 0, "tout eteint");
  VERIFIER(mockFrequenceTone[PIN_BUZZER] == 0 && mockNbTone == 0, "silence");
  VERIFIER(mockSerialSortie.find("aucun obstacle") != std::string::npos, "message sans obstacle");
}
static void test_cadenceMesure() {
  reinit(); obstacleA(80); avancer(1000);
  VERIFIER(mockNbPulseIn >= 15 && mockNbPulseIn <= 17, "environ 1 mesure / 60 ms");
}
static void test_buzzerCollision() {
  reinit(); obstacleA(4); avancer(300);
  VERIFIER(mockFrequenceTone[PIN_BUZZER] == FREQUENCE_BIP_HZ, "bip continu actif");
  avancer(500);
  VERIFIER(mockFrequenceTone[PIN_BUZZER] == FREQUENCE_BIP_HZ, "toujours actif");
}
static void test_buzzerCadence() {
  // On compte les bips en 3 s : rouge (200 ms) doit bipper plus que orange (600 ms)
  reinit(); obstacleA(12); mockNbTone = 0; avancer(3000);
  int bipsRouge = mockNbTone;
  reinit(); obstacleA(35); mockNbTone = 0; avancer(3000);
  int bipsOrange = mockNbTone;
  VERIFIER(bipsRouge > bipsOrange * 2, "rouge bipe bien plus vite");
  VERIFIER(bipsOrange >= 4 && bipsOrange <= 6, "orange ~5 bips en 3 s");
  VERIFIER(bipsRouge >= 14 && bipsRouge <= 16, "rouge ~15 bips en 3 s");
}
static void test_bipCourtEtSilenceEntre() {
  reinit(); obstacleA(35); avancer(1000);
  // juste apres un bip il sonne, puis se tait avant le suivant
  bool aSonne = false, aEteint = false;
  for (int i = 0; i < 400; i++) {
    avancer(5);
    if (mockFrequenceTone[PIN_BUZZER] != 0) aSonne = true; else aEteint = true;
  }
  VERIFIER(aSonne && aEteint, "bips courts avec silences");
}
static void test_buzzerSeTaitSiObstacleDisparait() {
  reinit(); obstacleA(4); avancer(300);
  mockPulseDuree = 0; avancer(300);
  VERIFIER(mockFrequenceTone[PIN_BUZZER] == 0, "buzzer coupe");
}
static void test_ledRougeEtCollision() {
  reinit(); obstacleA(35); avancer(200);
  VERIFIER(mockEtatBroche[PIN_LED_ORANGE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "orange seul");
  obstacleA(150); avancer(200);
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ORANGE] == LOW, "retour vert");
}

int main() {
  test_conversion(); test_niveaux(); test_pauseBips(); test_setup(); test_ledsParDistance();
  test_aucunObstacle(); test_cadenceMesure(); test_buzzerCollision(); test_buzzerCadence();
  test_bipCourtEtSilenceEntre(); test_buzzerSeTaitSiObstacleDisparait(); test_ledRougeEtCollision();
  printf("TP02 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
