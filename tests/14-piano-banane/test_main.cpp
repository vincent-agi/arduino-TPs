// Tests unitaires du TP 14 - Piano banane (fruits simulés par des tensions sur A0..A5).
#include "Arduino.h"
#include "../../14-piano-banane/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 5) { mockMillis += 5; loop(); } }
static void toucher(int fruit) { mockEtatBroche[PINS_TOUCHES[fruit]] = 250; }     // un doigt : la valeur chute
static void lacher(int fruit) { mockEtatBroche[PINS_TOUCHES[fruit]] = 1020; }
static int frequenceJouee() { return mockFrequenceTone[PIN_BUZZER]; }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  for (int i = 0; i < NB_TOUCHES; i++) mockEtatBroche[PINS_TOUCHES[i]] = 1020;
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0;
  calibrationFinie = false; nbLecturesCalibration = 0; toucheActive = -1; derniereLectureMs = 0;
  setup();
}
static void reinitPret() { reinit(); avancer(1500); }

static void test_frequences() {
  VERIFIER(frequenceNote(0) == 440, "La = 440");
  VERIFIER(frequenceNote(-9) == 262, "Do = 262 (261,63)");
  VERIFIER(frequenceNote(-7) == 294, "Re = 294");
  VERIFIER(frequenceNote(-5) == 330, "Mi = 330");
  VERIFIER(frequenceNote(-4) == 349, "Fa = 349");
  VERIFIER(frequenceNote(-2) == 392, "Sol = 392");
  VERIFIER(frequenceNote(12) == 880, "octave au-dessus = x2");
  VERIFIER(frequenceNote(-12) == 220, "octave en dessous = /2");
  VERIFIER(PROCHE((double)frequenceNote(1) / frequenceNote(0), 1.0595, 0.003), "demi-ton = x1,0595");
  for (int i = 0; i + 1 < NB_TOUCHES; i++) VERIFIER(frequenceNote(DEMI_TONS_DEPUIS_LA[i]) < frequenceNote(DEMI_TONS_DEPUIS_LA[i + 1]), "notes de plus en plus aigues");
}
static void test_estTouche() {
  VERIFIER(!estTouche(1000, 1000, false), "repos");
  VERIFIER(!estTouche(860, 1000, false), "chute de 140 : pas assez");
  VERIFIER(estTouche(849, 1000, false), "chute de 151 : touche");
  VERIFIER(estTouche(900, 1000, true), "deja touche : on reste touche (hysteresis)");
  VERIFIER(!estTouche(930, 1000, true), "remonte assez : relache");
  VERIFIER(!estTouche(900, 1000, false), "meme valeur 900 : pas touche si on ne l'etait pas");
}
static void test_choisirTouche() {
  bool v[NB_TOUCHES] = {false}, w[NB_TOUCHES] = {false};
  VERIFIER(choisirTouche(v, w, -1) == -1, "silence");
  bool a[NB_TOUCHES] = {false, false, true, false, false, false};
  VERIFIER(choisirTouche(a, v, -1) == 2, "nouvelle touche 2");
  VERIFIER(choisirTouche(a, a, 2) == 2, "la touche active continue");
  bool b[NB_TOUCHES] = {false, false, true, false, true, false};
  VERIFIER(choisirTouche(b, a, 2) == 4, "une nouvelle touche prend la main");
  VERIFIER(choisirTouche(b, b, 4) == 4, "reste sur la derniere");
  bool c[NB_TOUCHES] = {false, false, true, false, false, false};
  VERIFIER(choisirTouche(c, b, 4) == 2, "on lache la 4 : retour sur la 2 qui est encore touchee");
  VERIFIER(choisirTouche(v, c, 2) == -1, "tout lache : silence");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BUZZER] == OUTPUT, "buzzer en sortie");
  for (int i = 0; i < NB_TOUCHES; i++) VERIFIER(mockModeBroche[PINS_TOUCHES[i]] == INPUT, "entrees");
  VERIFIER(!calibrationFinie, "calibration en cours");
}
static void test_calibration() {
  reinit(); toucher(0); avancer(300); lacher(0);   // un doigt qui passe pendant la calibration reste sans effet sonore
  VERIFIER(frequenceJouee() == 0 && mockNbTone == 0, "silence pendant la calibration");
  avancer(1500);
  VERIFIER(calibrationFinie, "calibration finie");
  VERIFIER(mockSerialSortie.find("Pret") != std::string::npos, "message pret");
  VERIFIER(valeurRepos[0] > BASE_MINIMALE && valeurRepos[0] < 900, "doigt passe : valeur de repos un peu basse...");
  avancer(4000);
  for (int i = 0; i < NB_TOUCHES; i++) VERIFIER(valeurRepos[i] > 950, "...mais elle remonte toute seule (suivi lent)");
  toucher(0); avancer(100);
  VERIFIER(frequenceJouee() == frequenceNote(-9), "la touche marche");
}
static void test_fruitTouchePendantCalibration() {
  reinit(); toucher(3); avancer(1500);
  VERIFIER(calibrationFinie, "finie");
  VERIFIER(mockSerialSortie.find("Fa semble touche") != std::string::npos, "avertissement");
  VERIFIER(valeurRepos[3] == BASE_PAR_DEFAUT, "valeur par defaut utilisee");
  lacher(3); avancer(200);
  VERIFIER(frequenceJouee() == 0, "pas de note une fois lache");
}
static void test_chaqueFruitJoueSaNote() {
  for (int f = 0; f < NB_TOUCHES; f++) {
    reinitPret();
    toucher(f); avancer(100);
    VERIFIER(frequenceJouee() == frequenceNote(DEMI_TONS_DEPUIS_LA[f]), "bonne frequence");
    lacher(f); avancer(100);
    VERIFIER(frequenceJouee() == 0, "silence apres lachage");
  }
  reinitPret(); toucher(0); avancer(100);
  VERIFIER(mockSerialSortie.find("Do : 262 Hz") != std::string::npos, "message serie");
}
static void test_deuxFruitsEnMemeTemps() {
  reinitPret();
  toucher(1); avancer(100); VERIFIER(frequenceJouee() == frequenceNote(-7), "Re");
  toucher(4); avancer(100); VERIFIER(frequenceJouee() == frequenceNote(-2), "Sol prend la main");
  lacher(4); avancer(100);  VERIFIER(frequenceJouee() == frequenceNote(-7), "retour sur Re (encore touche)");
  lacher(1); avancer(100);  VERIFIER(frequenceJouee() == 0, "silence");
}
static void test_pasDeRedemarrageDuSon() {
  reinitPret(); toucher(2); avancer(100);
  int n = mockNbTone; avancer(2000);
  VERIFIER(mockNbTone == n, "le son n'est pas relance tant que la note tient");
}
static void test_tremblement() {
  reinitPret(); toucher(5); avancer(100);
  // la valeur oscille autour du seuil : 810 (touche) <-> 880 (encore dans la zone d'hysteresis)
  for (int i = 0; i < 100; i++) { mockEtatBroche[PINS_TOUCHES[5]] = (i % 2) ? 810 : 880; avancer(20); }
  VERIFIER(frequenceJouee() == frequenceNote(0), "la note ne grésille pas autour du seuil");
}
static void test_deriveLente() {
  reinitPret();
  for (int v = 1020; v >= 900; v--) { for (int i = 0; i < NB_TOUCHES; i++) mockEtatBroche[PINS_TOUCHES[i]] = v; avancer(300); }
  VERIFIER(frequenceJouee() == 0, "une derive lente (humidite) ne declenche aucune note");
  toucher(0); avancer(100);
  VERIFIER(frequenceJouee() == frequenceNote(-9), "la touche fonctionne toujours apres la derive");
}
static void test_gamme() {
  reinitPret();
  int attendu[] = {262, 294, 330, 349, 392, 440};
  for (int f = 0; f < NB_TOUCHES; f++) { toucher(f); avancer(100); VERIFIER(frequenceJouee() == attendu[f], "gamme de do"); lacher(f); avancer(100); }
}

int main() {
  test_frequences(); test_estTouche(); test_choisirTouche(); test_setup(); test_calibration();
  test_fruitTouchePendantCalibration(); test_chaqueFruitJoueSaNote(); test_deuxFruitsEnMemeTemps();
  test_pasDeRedemarrageDuSon(); test_tremblement(); test_deriveLente(); test_gamme();
  printf("TP14 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
