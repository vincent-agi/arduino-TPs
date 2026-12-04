// Tests unitaires du TP 22 - Testeur d'oreille (potentiomètre, buzzer et écran simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../22-testeur-oreille-acoustique/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
static void pot(int brut) { mockEtatBroche[PIN_POTENTIOMETRE] = brut; avancer(60); }
static int son() { return mockFrequenceTone[PIN_BUZZER]; }
static void appuyer() { mockEtatBroche[PIN_BOUTON] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(400); }

static void reinit(int brut = 500) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockEtatBroche[PIN_BOUTON] = HIGH; mockEtatBroche[PIN_POTENTIOMETRE] = brut;
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0;
  brutStable = 0; frequenceHz = FREQUENCE_MIN_HZ; frequenceJoueeHz = 0; limiteHauteHz = 0;
  derniereLectureMs = 0; dernierMouvementMs = 0; messageLimite = false; redessiner = false; boutonPrecedent = HIGH; dernierAppuiMs = 0; enRepos = false;
  ecran.clear(); setup(); avancer(100);
}

static void test_echelleLogarithmique() {
  VERIFIER(potentiometreVersFrequence(0) == 31, "butee gauche : 31 Hz");
  VERIFIER(potentiometreVersFrequence(1023) == 20000, "butee droite : 20 000 Hz");
  int milieu = potentiometreVersFrequence(512);
  VERIFIER(milieu > 770 && milieu < 800, "milieu ~ 787 Hz (moyenne GEOMETRIQUE de 31 et 20 000)");
  VERIFIER(potentiometreVersFrequence(-10) == 31 && potentiometreVersFrequence(5000) == 20000, "bornes");
  for (int b = 1; b <= 1023; b++) VERIFIER(potentiometreVersFrequence(b) >= potentiometreVersFrequence(b - 1), "croissant");
  // Même écart de position = même rapport de fréquences (échelle log) : 3 octaves ~ 1/3 de la plage
  double r1 = (double)potentiometreVersFrequence(300) / potentiometreVersFrequence(100);
  double r2 = (double)potentiometreVersFrequence(700) / potentiometreVersFrequence(500);
  VERIFIER(PROCHE(r1, r2, r1 * 0.03), "meme ecart de position = meme rapport de frequences");
}
static void test_periode() {
  VERIFIER(periodeMicrosecondes(1000) == 1000, "1000 Hz : 1000 us = 1 ms");
  VERIFIER(periodeMicrosecondes(440) == 2272, "440 Hz : 2272 us");
  VERIFIER(periodeMicrosecondes(20000) == 50, "20 kHz : 50 us");
  VERIFIER(periodeMicrosecondes(31) == 32258, "31 Hz : 32,26 ms");
  VERIFIER(periodeMicrosecondes(0) == 0, "pas de division par zero");
  for (int f = 100; f < 20000; f += 997) VERIFIER(PROCHE(periodeMicrosecondes(f) * f, 1000000.0, f), "T x f = 1 s");
}
static void test_categories() {
  VERIFIER(strcmp(categorieFrequence(100), "Grave") == 0 && strcmp(categorieFrequence(440), "Medium") == 0 && strcmp(categorieFrequence(5000), "Aigu") == 0, "categories");
  VERIFIER(strcmp(appreciationLimite(19000), "Oreille de jeune !") == 0 && strcmp(appreciationLimite(15000), "Oreille normale") == 0, "appreciation haute");
  VERIFIER(strcmp(appreciationLimite(11000), "Un peu fatiguee") == 0 && strcmp(appreciationLimite(5000), "Bruit ? Verifie") == 0, "appreciation basse");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP && mockModeBroche[PIN_BUZZER] == OUTPUT, "modes");
  VERIFIER(son() == frequenceHz && son() > 0, "le buzzer joue la frequence du potentiometre");
}
static void test_buzzerSuitLePotentiometre() {
  reinit(0);
  int bruts[] = {0, 200, 400, 600, 800, 1000, 1023};
  int precedente = 0;
  for (int b : bruts) {
    pot(b);
    VERIFIER(son() == potentiometreVersFrequence(b), "frequence jouee = frequence calculee");
    VERIFIER(son() >= precedente, "plus on tourne, plus c'est aigu");
    precedente = son();
  }
  VERIFIER(son() == 20000, "jusqu'a 20 kHz");
}
static void test_ecran() {
  reinit(); pot(1023);
  VERIFIER(ecran.lignes[0].find("20000 Hz Aigu") == 0, "ligne 1 : 20000 Hz Aigu");
  VERIFIER(ecran.lignes[1].find("T=50 us") == 0, "ligne 2 : T=50 us");
  pot(0);
  VERIFIER(ecran.lignes[0].find("31 Hz Grave") == 0 && ecran.lignes[1].find("T=32.25 ms") == 0, "grave : 31 Hz, T en ms");
  int bruts[] = {100, 330, 520, 700, 880};
  for (int b : bruts) {
    pot(b);
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
    char attendu[20]; snprintf(attendu, sizeof(attendu), "%d Hz", potentiometreVersFrequence(b));
    VERIFIER(ecran.lignes[0].find(attendu) == 0, "frequence affichee");
  }
}
static void test_formatPeriode() {
  reinit(); mockEtatBroche[PIN_POTENTIOMETRE] = 0;
  for (int b = 0; b <= 1023; b += 31) { pot(b); VERIFIER(ecran.lignes[1].find("T=") == 0, "toujours une periode affichee"); VERIFIER(ecran.nbDebordements == 0, "sans debordement"); }
}
static void test_zoneMorte() {
  reinit(500); pot(500);
  int f = son(); int nb = mockNbTone;
  for (int i = 0; i < 100; i++) { mockEtatBroche[PIN_POTENTIOMETRE] = 500 + (i % 2 ? 2 : -2); avancer(20); }
  VERIFIER(son() == f && mockNbTone == nb, "petit tremblement ignore : tone() n'est pas relance");
}
static void test_pasDeToneInutile() {
  reinit(500); int n = mockNbTone; avancer(3000);
  VERIFIER(mockNbTone == n, "tone() n'est pas rappele quand rien ne change");
}
static void test_limiteEtBouton() {
  reinit(900); pot(900);
  int f = potentiometreVersFrequence(900);
  appuyer();
  VERIFIER(limiteHauteHz == f, "limite enregistree");
  VERIFIER(ecran.lignes[1].find("Limite:") == 0, "affichee a l'ecran");
  VERIFIER(mockSerialSortie.find("Limite enregistree") != std::string::npos, "serie");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  avancer(4000);
  VERIFIER(ecran.lignes[1].find("T=") == 0, "retour a la periode apres le message");
}
static void test_limiteSelonAge() {
  reinit(1023); pot(1023); appuyer();
  VERIFIER(mockSerialSortie.find("Oreille de jeune") != std::string::npos, "20 kHz = oreille de jeune");
  reinit(800); pot(800); appuyer();
  VERIFIER(mockSerialSortie.find("Limite enregistree") != std::string::npos, "autre limite");
}
static void test_boutonMaintenu() {
  reinit(700); pot(700);
  mockEtatBroche[PIN_BOUTON] = LOW; avancer(3000);
  size_t premier = mockSerialSortie.find("Limite enregistree");
  VERIFIER(premier != std::string::npos && mockSerialSortie.find("Limite enregistree", premier + 1) == std::string::npos, "un seul enregistrement");
}
static void test_reposDesOreilles() {
  reinit(600); pot(600);
  VERIFIER(son() > 0, "il joue");
  avancer(11000);
  VERIFIER(son() == 0 && enRepos, "son coupe apres 10 s sans mouvement");
  VERIFIER(ecran.lignes[1].find("Son coupe: repos") == 0, "message de repos");
  pot(800);
  VERIFIER(son() == potentiometreVersFrequence(800) && !enRepos, "le son reprend des qu'on tourne");
}

int main() {
  test_echelleLogarithmique(); test_periode(); test_categories(); test_setup(); test_buzzerSuitLePotentiometre();
  test_ecran(); test_formatPeriode(); test_zoneMorte(); test_pasDeToneInutile(); test_limiteEtBouton();
  test_limiteSelonAge(); test_boutonMaintenu(); test_reposDesOreilles();
  printf("TP22 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
