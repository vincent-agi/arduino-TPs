// Tests unitaires du TP 01 - Dé électronique.
// Le croquis .ino est inclus tel quel : on teste le vrai code du TP.
#include "Arduino.h"
#include "../../01-de-electronique/src/main.ino"

#include <cstdio>
#include <cstdlib>

static int nbEchecs = 0;
static int nbTests = 0;

#define VERIFIER(condition, message)                                   \
  do {                                                                 \
    nbTests++;                                                         \
    if (!(condition)) {                                                \
      nbEchecs++;                                                      \
      printf("  ECHEC ligne %d : %s\n", __LINE__, message);            \
    }                                                                  \
  } while (0)

// ---- Outils de simulation ----
static void reinitialiserCarte() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockModeBroche[i] = 0; }
  mockMillis = 0;
  mockSerialSortie.clear();
  // remise à zéro des variables du croquis
  etat = ETAT_ATTENTE;
  lectureBrutePrecedente = LOW;
  etatBoutonStable = LOW;
  dernierChangementMs = 0;
  for (int i = 0; i < 7; i++) compteurs[i] = 0;
  totalTirages = 0;
  derniereFace = 0;
  setup();
}

// Fait passer le temps par pas de 5 ms en appelant loop() à chaque pas.
static void avancer(unsigned long dureeMs) {
  for (unsigned long t = 0; t < dureeMs; t += 5) {
    mockMillis += 5;
    loop();
  }
}

static int ledsAllumees() {
  int n = 0;
  for (int i = 0; i < NB_LEDS; i++) n += mockEtatBroche[PINS_LEDS[i]];
  return n;
}

static void appuiPropre() {          // appui de 100 ms puis relâchement
  mockEtatBroche[PIN_BOUTON] = HIGH;
  avancer(100);
  mockEtatBroche[PIN_BOUTON] = LOW;
  avancer(100);
}

// ---- Les tests ----
static void test_nombreLedsAllumees() {
  for (int f = 1; f <= 6; f++) VERIFIER(nombreLedsAllumees(f) == f, "face N -> N LED");
  VERIFIER(nombreLedsAllumees(0) == 0, "0 -> 0 LED");
  VERIFIER(nombreLedsAllumees(-3) == 0, "negatif -> 0 LED");
  VERIFIER(nombreLedsAllumees(9) == 6, "trop grand -> 6 LED max");
}

static void test_setup() {
  reinitialiserCarte();
  for (int i = 0; i < NB_LEDS; i++) {
    VERIFIER(mockModeBroche[PINS_LEDS[i]] == OUTPUT, "LED en sortie");
    VERIFIER(mockEtatBroche[PINS_LEDS[i]] == LOW, "LED eteinte au depart");
  }
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT, "bouton en entree");
}

static void test_brochesDistinctes() {
  for (int i = 0; i < NB_LEDS; i++) {
    VERIFIER(PINS_LEDS[i] != PIN_BOUTON, "bouton != LED");
    for (int j = i + 1; j < NB_LEDS; j++) VERIFIER(PINS_LEDS[i] != PINS_LEDS[j], "LED distinctes");
  }
}

static void test_tirerFace_dansLesBornes_etEquitable() {
  reinitialiserCarte();
  srand(12345);
  const int N = 6000;
  int sorties[7] = {0};
  for (int i = 0; i < N; i++) {
    int f = tirerFace();
    VERIFIER(f >= 1 && f <= 6, "face entre 1 et 6");
    if (f >= 1 && f <= 6) sorties[f]++;
  }
  // Attendu : 1000 par face. On tolère +-15 % (largement plus que le hasard normal).
  for (int f = 1; f <= 6; f++) VERIFIER(sorties[f] > 850 && sorties[f] < 1150, "equiprobabilite");
}

static void test_statistiques() {
  reinitialiserCarte();
  VERIFIER(frequencePourcent(3) == 0.0, "pas de division par zero");
  enregistrerTirage(2); enregistrerTirage(2); enregistrerTirage(5); enregistrerTirage(6);
  enregistrerTirage(0);   // ignoré
  enregistrerTirage(7);   // ignoré
  VERIFIER(totalTirages == 4, "4 tirages valides");
  VERIFIER(frequencePourcent(2) == 50.0, "2 sorti 2/4 = 50 %");
  VERIFIER(frequencePourcent(5) == 25.0, "5 sorti 1/4 = 25 %");
  VERIFIER(frequencePourcent(1) == 0.0, "1 jamais sorti");
  float somme = 0;
  for (int f = 1; f <= 6; f++) somme += frequencePourcent(f);
  VERIFIER(somme > 99.99 && somme < 100.01, "somme des frequences = 100 %");
}

static void test_afficherFace() {
  reinitialiserCarte();
  for (int f = 0; f <= 6; f++) {
    afficherFace(f);
    VERIFIER(ledsAllumees() == f, "N LED allumees");
    for (int i = 0; i < NB_LEDS; i++)   // ce sont bien les N premieres
      VERIFIER(mockEtatBroche[PINS_LEDS[i]] == (i < f ? HIGH : LOW), "LED 1..N allumees");
  }
}

static void test_cycleComplet() {
  reinitialiserCarte();
  avancer(200);
  VERIFIER(etat == ETAT_ATTENTE && ledsAllumees() == 0, "attente sans appui");
  appuiPropre();
  VERIFIER(etat == ETAT_ROULEMENT, "appui -> roulement");
  VERIFIER(totalTirages == 0, "pas de resultat pendant le roulement");
  avancer(600);
  VERIFIER(ledsAllumees() >= 1 && ledsAllumees() <= 6, "animation en cours");
  avancer(1500);
  VERIFIER(etat == ETAT_ATTENTE, "retour a l'attente");
  VERIFIER(totalTirages == 1, "un seul tirage enregistre");
  VERIFIER(derniereFace >= 1 && derniereFace <= 6, "resultat valide");
  VERIFIER(ledsAllumees() == derniereFace, "LED = resultat");
  VERIFIER(mockSerialSortie.find("Tirage numero 1") != std::string::npos, "stats affichees");
}

static void test_antiRebond() {
  reinitialiserCarte();
  mockEtatBroche[PIN_BOUTON] = HIGH; avancer(10);   // parasite de 10 ms
  mockEtatBroche[PIN_BOUTON] = LOW;  avancer(100);
  VERIFIER(etat == ETAT_ATTENTE, "parasite ignore");
  // rebonds puis appui franc
  for (int i = 0; i < 4; i++) {
    mockEtatBroche[PIN_BOUTON] = HIGH; avancer(5);
    mockEtatBroche[PIN_BOUTON] = LOW;  avancer(5);
  }
  VERIFIER(etat == ETAT_ATTENTE, "rebonds ignores");
  mockEtatBroche[PIN_BOUTON] = HIGH; avancer(100);
  VERIFIER(etat == ETAT_ROULEMENT, "appui franc detecte");
}

static void test_appuiMaintenuEtAppuiPendantRoulement() {
  reinitialiserCarte();
  mockEtatBroche[PIN_BOUTON] = HIGH;
  avancer(4000);                       // bouton maintenu longtemps
  VERIFIER(totalTirages == 1, "bouton maintenu = 1 seul tirage");
  mockEtatBroche[PIN_BOUTON] = LOW; avancer(100);
  mockEtatBroche[PIN_BOUTON] = HIGH; avancer(100);   // 2e appui -> 2e tirage
  mockEtatBroche[PIN_BOUTON] = LOW;  avancer(100);
  mockEtatBroche[PIN_BOUTON] = HIGH; avancer(100);   // 3e appui pendant le roulement
  mockEtatBroche[PIN_BOUTON] = LOW;  avancer(2000);
  VERIFIER(totalTirages == 2, "appui pendant roulement ignore");
}

static void test_loiGrandsNombres() {
  reinitialiserCarte();
  srand(7);
  for (int i = 0; i < 600; i++) { appuiPropre(); avancer(1500); }
  VERIFIER(totalTirages == 600, "600 lancers");
  for (int f = 1; f <= 6; f++) {
    float p = frequencePourcent(f);
    VERIFIER(p > 10.0 && p < 24.0, "frequence proche de 16,67 %");
  }
}

int main() {
  test_nombreLedsAllumees();
  test_setup();
  test_brochesDistinctes();
  test_tirerFace_dansLesBornes_etEquitable();
  test_statistiques();
  test_afficherFace();
  test_cycleComplet();
  test_antiRebond();
  test_appuiMaintenuEtAppuiPendantRoulement();
  test_loiGrandsNombres();
  printf("TP01 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs == 0 ? 0 : 1;
}
