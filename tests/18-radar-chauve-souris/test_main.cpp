// Tests unitaires du TP 18 - Radar chauve-souris (HC-SR04 simulé).
#include "Arduino.h"
#include "../../18-radar-chauve-souris/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void obstacleA(float cm) { mockPulseDuree = (cm <= 0) ? 0 : (unsigned long)(cm * 2.0 / 0.0343); }
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t++) { mockMillis += 1; loop(); } }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0; mockPulseDuree = 0;
  distanceCm = distancePrecedenteCm = -1; derniereMesureMs = dernierClicMs = debutClicMs = 0; clicEnCours = false;
  nbInsectes = 0; instantMesurePrecedentMs = 0;
  setup();
}
static int compterClics(float cm, unsigned long dureeMs) {
  reinit(); obstacleA(cm); avancer(200); mockNbTone = 0; avancer(dureeMs); return mockNbTone;
}

static void test_distance() {
  VERIFIER(retardVersDistanceCm(0) == -1.0, "pas d'echo");
  VERIFIER(PROCHE(retardVersDistanceCm(5831), 100, 0.1), "100 cm");
  VERIFIER(PROCHE(retardVersDistanceCm(2915), 50, 0.1), "50 cm");
  VERIFIER(PROCHE(retardVersDistanceCm(583), 10, 0.1), "10 cm");
}
static void test_portee() {
  VERIFIER(distanceUtile(3) && distanceUtile(250) && distanceUtile(100), "dans la portee");
  VERIFIER(!distanceUtile(2.9) && !distanceUtile(251) && !distanceUtile(-1), "hors portee");
}
static void test_interpolation() {
  VERIFIER(PROCHE(interpoler(15, 10, 100), 10, 1e-4), "proche = valeur proche");
  VERIFIER(PROCHE(interpoler(250, 10, 100), 100, 1e-4), "loin = valeur loin");
  VERIFIER(PROCHE(interpoler(132.5, 10, 100), 55, 1e-3), "milieu");
  VERIFIER(interpoler(5, 10, 100) == 10 && interpoler(400, 10, 100) == 100, "bornes");
}
static void test_rythmeEtHauteur() {
  VERIFIER(pauseEntreClicsMs(250) == PAUSE_LOIN_MS && pauseEntreClicsMs(15) == PAUSE_PROCHE_MS, "bornes de la pause");
  VERIFIER(frequenceClicHz(15) == FREQUENCE_PROCHE_HZ && frequenceClicHz(250) == FREQUENCE_LOIN_HZ, "bornes de frequence");
  for (float d = 20; d < 250; d += 10) {
    VERIFIER(pauseEntreClicsMs(d) <= pauseEntreClicsMs(d + 10), "plus loin = pause plus longue");
    VERIFIER(frequenceClicHz(d) >= frequenceClicHz(d + 10), "plus pres = plus aigu");
  }
}
static void test_vitesse() {
  VERIFIER(PROCHE(vitesseApproche(100, 90, 100), 1.0, 1e-4), "10 cm en 0,1 s = 1 m/s");
  VERIFIER(PROCHE(vitesseApproche(90, 100, 100), -1.0, 1e-4), "s'eloigne : negatif");
  VERIFIER(vitesseApproche(100, 90, 0) == 0.0, "duree nulle");
}
static void test_insecte() {
  VERIFIER(ciblePetiteEtRapide(100, 80) && ciblePetiteEtRapide(80, 100), "saut de 20 cm");
  VERIFIER(!ciblePetiteEtRapide(100, 95), "deplacement lent");
  VERIFIER(!ciblePetiteEtRapide(-1, 80) && !ciblePetiteEtRapide(80, -1), "pas de mesure");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_TRIG] == OUTPUT && mockModeBroche[PIN_ECHO] == INPUT && mockModeBroche[PIN_BUZZER] == OUTPUT, "modes");
}
static void test_silenceSansObstacle() {
  reinit(); obstacleA(0); avancer(2000);
  VERIFIER(mockNbTone == 0 && mockFrequenceTone[PIN_BUZZER] == 0, "silence sans echo");
  VERIFIER(mockSerialSortie.find("Aucun echo") != std::string::npos, "message");
}
static void test_plusPresPlusDeClics() {
  int loin = compterClics(200, 3000);
  int moyen = compterClics(100, 3000);
  int proche = compterClics(20, 3000);
  VERIFIER(loin >= 4 && loin <= 6, "~5 clics en 3 s a 200 cm");
  VERIFIER(moyen > loin, "100 cm : plus de clics");
  VERIFIER(proche > 2 * moyen, "20 cm : beaucoup plus de clics");
  int buzz = compterClics(10, 3000);
  VERIFIER(buzz >= 50, "buzz final : plus de 50 clics en 3 s");
}
static void test_hauteurDuClic() {
  reinit(); obstacleA(200); avancer(1500);
  int fLoin = 0; for (int i = 0; i < 700; i++) { avancer(1); if (mockFrequenceTone[PIN_BUZZER] > 0) fLoin = mockFrequenceTone[PIN_BUZZER]; }
  reinit(); obstacleA(20); avancer(500);
  int fPres = 0; for (int i = 0; i < 300; i++) { avancer(1); if (mockFrequenceTone[PIN_BUZZER] > 0) fPres = mockFrequenceTone[PIN_BUZZER]; }
  VERIFIER(fLoin > 0 && fPres > fLoin, "plus pres : plus aigu");
  VERIFIER(fPres <= FREQUENCE_PROCHE_HZ && fLoin >= FREQUENCE_LOIN_HZ, "dans la plage prevue");
}
static void test_clicCourt() {
  reinit(); obstacleA(150); avancer(300);
  int msSon = 0; for (int i = 0; i < 1000; i++) { avancer(1); if (mockFrequenceTone[PIN_BUZZER] > 0) msSon++; }
  VERIFIER(msSon > 0 && msSon < 100, "les clics sont courts (pas de son continu)");
}
static void test_buzzFinalMessage() {
  reinit(); obstacleA(10); avancer(300);
  VERIFIER(mockSerialSortie.find("BUZZ FINAL") != std::string::npos, "message buzz final");
  reinit(); obstacleA(100); avancer(300);
  VERIFIER(mockSerialSortie.find("BUZZ FINAL") == std::string::npos, "pas de buzz final a 100 cm");
}
static void test_insecteEnDirect() {
  reinit(); obstacleA(150); avancer(300);
  obstacleA(100); avancer(150);                 // saut de 50 cm : un insecte traverse
  VERIFIER(nbInsectes >= 1, "insecte detecte");
  VERIFIER(mockSerialSortie.find("Cible rapide") != std::string::npos, "message");
}
static void test_vitesseEnDirect() {
  reinit(); obstacleA(150); avancer(200);
  for (int i = 0; i < 20; i++) { obstacleA(150 - i * 3.0); avancer(60); }    // 3 cm / 60 ms = 0,5 m/s
  VERIFIER(PROCHE(vitesseApprocheMS, 0.5, 0.1), "vitesse d'approche ~0,5 m/s");
}
static void test_obstacleDisparait() {
  reinit(); obstacleA(30); avancer(500);
  obstacleA(0); avancer(300);
  VERIFIER(mockFrequenceTone[PIN_BUZZER] == 0, "buzzer coupe quand l'obstacle disparait");
}

int main() {
  test_distance(); test_portee(); test_interpolation(); test_rythmeEtHauteur(); test_vitesse(); test_insecte();
  test_setup(); test_silenceSansObstacle(); test_plusPresPlusDeClics(); test_hauteurDuClic(); test_clicCourt();
  test_buzzFinalMessage(); test_insecteEnDirect(); test_vitesseEnDirect(); test_obstacleDisparait();
  printf("TP18 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
