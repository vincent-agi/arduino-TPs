// Tests unitaires du TP 23 - Cardio-fréquencemètre (signal de pouls synthétique).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../23-cardio-frequencemetre/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

// Génère un faux signal de pouls : sinusoïde de période 60000/bpm ms, amplitude 150, plus un petit bruit.
static double bpmSimule = 72.0;
static double phase = 0.0;
static int bruitIndex = 0;
static int amplitudeBruit = 5;                       // bruit électrique : ±5 par défaut
static int signalPouls() {
  int bruit = ((bruitIndex++ * 7919) % (2 * amplitudeBruit + 1)) - amplitudeBruit;
  return 512 + (int)lround(150.0 * sin(phase)) + bruit;
}
static bool doigtPresent = true;
static void avancer(unsigned long ms) {
  for (unsigned long t = 0; t < ms; t++) {
    mockMillis += 1;
    if (doigtPresent) { phase += 2.0 * M_PI * bpmSimule / 60000.0; mockEtatBroche[PIN_PULSE] = signalPouls(); }
    else mockEtatBroche[PIN_PULSE] = 512 + ((bruitIndex++ * 7919) % 5) - 2;      // pas de pouls : presque plat
    loop();
  }
}

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON_MODE] = HIGH; mockEtatBroche[PIN_PULSE] = 512;
  mockMillis = 1000; mockSerialSortie.clear();
  phase = 0; bruitIndex = 0; amplitudeBruit = 5; doigtPresent = true; bpmSimule = 72;
  remettreAZeroDetection(); ibiMs = 600; dernierBattementMs = 0; derniereEchantillonMs = 0; ledAllumee = false;
  modeActuel = MODE_REPOS; sommeBpm[0] = sommeBpm[1] = 0; nbMesuresBpm[0] = nbMesuresBpm[1] = 0;
  boutonPrecedent = HIGH; dernierAppuiMs = 0; dernierAffichageMs = 0;
  ecran.clear(); setup();
}

static void test_calculs() {
  VERIFIER(bpmDepuisIbi(800) == 75 && bpmDepuisIbi(1000) == 60 && bpmDepuisIbi(500) == 120, "BPM = 60000 / IBI");
  VERIFIER(bpmDepuisIbi(0) == 0, "pas de division par zero");
  int v[5] = {800, 820, 780, 800, 800};
  VERIFIER(moyenneIbi(v, 5) == 800 && moyenneIbi(v, 0) == 0 && moyenneIbi(v, 1) == 800, "moyenne des IBI");
  VERIFIER(bpmPlausible(35) && bpmPlausible(230) && !bpmPlausible(34) && !bpmPlausible(231) && !bpmPlausible(0), "plausibilite");
}
static void test_zones() {
  VERIFIER(frequenceCardiaqueMax(13) == 207 && frequenceCardiaqueMax(40) == 180, "FCmax = 220 - age");
  VERIFIER(pourcentageFcMax(104, 13) == 50 && pourcentageFcMax(207, 13) == 100 && pourcentageFcMax(72, 13) == 34, "pourcentage");
  VERIFIER(strcmp(zoneEffort(34), "Repos") == 0 && strcmp(zoneEffort(50), "Moderee") == 0, "zones 1");
  VERIFIER(strcmp(zoneEffort(70), "Intense") == 0 && strcmp(zoneEffort(85), "Maximale") == 0 && strcmp(zoneEffort(100), "Maximale") == 0, "zones 2");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_LED] == OUTPUT && mockModeBroche[PIN_BOUTON_MODE] == INPUT_PULLUP, "modes");
  VERIFIER(bpm == 0 && ecran.lignes[0].find("BPM: --") == 0 && ecran.lignes[1].find("Pose le doigt") == 0, "attente du doigt");
}
static void test_detecteBpmRepos() {
  double cas[] = {50, 60, 72, 90, 110};
  for (double c : cas) {
    reinit(); bpmSimule = c; avancer(15000);
    VERIFIER(PROCHE(bpm, c, 3), "BPM detecte a +-3");
  }
}
static void test_detecteEffort() {
  reinit(); bpmSimule = 160; avancer(15000);
  VERIFIER(PROCHE(bpm, 160, 4), "160 BPM detectes");
  VERIFIER(ecran.lignes[1].find("77% Intense") == 0, "zone intense affichee");
}
static void test_ecran() {
  reinit(); bpmSimule = 72; avancer(15000);
  VERIFIER(ecran.lignes[0].find("BPM: 7") == 0 && ecran.lignes[0].find("Repos") != std::string::npos, "ligne 1");
  VERIFIER(ecran.lignes[1].find("%") != std::string::npos && ecran.lignes[1].find("Repos") != std::string::npos, "ligne 2 : zone repos");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_ledClignote() {
  reinit(); bpmSimule = 72; avancer(12000);
  int fronts = 0, avant = 0;
  for (int i = 0; i < 6000; i++) { avancer(1); int l = mockEtatBroche[PIN_LED]; if (l && !avant) fronts++; avant = l; }
  VERIFIER(fronts >= 6 && fronts <= 8, "~7 battements en 6 s (72 BPM = 1,2 Hz)");
  int msAllumee = 0; for (int i = 0; i < 3000; i++) { avancer(1); if (mockEtatBroche[PIN_LED]) msAllumee++; }
  VERIFIER(msAllumee > 200 && msAllumee < 500, "la LED ne reste allumee que 80 ms par battement");
}
static void test_doigtRetire() {
  reinit(); avancer(15000);
  VERIFIER(bpm > 0, "mesure en cours");
  doigtPresent = false; avancer(4000);
  VERIFIER(bpm == 0 && ecran.lignes[1].find("Pose le doigt") == 0, "doigt retire : plus de mesure");
  doigtPresent = true; avancer(15000);
  VERIFIER(PROCHE(bpm, 72, 3), "reprise de la mesure");
}
static void test_changementDeRythme() {
  reinit(); bpmSimule = 70; avancer(12000);
  VERIFIER(PROCHE(bpm, 70, 3), "repos");
  bpmSimule = 140; avancer(15000);
  VERIFIER(PROCHE(bpm, 140, 5), "apres l'effort : 140 BPM");
}
static void test_modeReposEffortEtMoyennes() {
  reinit(); bpmSimule = 65; avancer(15000);
  mockEtatBroche[PIN_BOUTON_MODE] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON_MODE] = HIGH; avancer(400);
  VERIFIER(modeActuel == MODE_EFFORT, "mode effort");
  VERIFIER(mockSerialSortie.find("Mode Repos : moyenne") != std::string::npos, "moyenne repos affichee");
  int moyReposAvant = moyenneBpmDuMode(MODE_REPOS);
  VERIFIER(PROCHE(moyReposAvant, 65, 4), "moyenne repos ~65");
  bpmSimule = 150; avancer(18000);
  mockEtatBroche[PIN_BOUTON_MODE] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON_MODE] = HIGH; avancer(400);
  VERIFIER(modeActuel == MODE_REPOS, "retour en repos");
  int moyEffort = moyenneBpmDuMode(MODE_EFFORT);
  VERIFIER(moyEffort > 120 && moyEffort < 160, "moyenne effort entre 120 et 160");
  VERIFIER(mockSerialSortie.find("Difference effort - repos") != std::string::npos, "difference affichee");
  VERIFIER(moyEffort - moyReposAvant > 50, "l'effort accelere le coeur de plus de 50 BPM");
}
static void test_bruitSeulNeCompteRien() {
  reinit(); doigtPresent = false; avancer(10000);
  VERIFIER(bpm == 0, "du bruit ne fait pas de BPM");
}
static void test_signalBruite() {
  int niveaux[] = {5, 8, 12};
  for (int a : niveaux) {
    reinit(); amplitudeBruit = a; bpmSimule = 75; avancer(15000);
    VERIFIER(PROCHE(bpm, 75, 4), "BPM correct meme avec du bruit (+-12 sur une vague de +-150)");
  }
}
static void test_pasDeDoubleComptage() {
  reinit(); bpmSimule = 72; avancer(15000);
  VERIFIER(bpm < 100, "pas de double comptage (BPM pas double)");
  VERIFIER(bpm > 50, "pas de battement oublie");
}

int main() {
  test_calculs(); test_zones(); test_setup(); test_detecteBpmRepos(); test_detecteEffort(); test_ecran();
  test_ledClignote(); test_doigtRetire(); test_changementDeRythme(); test_modeReposEffortEtMoyennes();
  test_bruitSeulNeCompteRien(); test_signalBruite(); test_pasDeDoubleComptage();
  printf("TP23 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
