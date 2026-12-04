// Tests unitaires du TP 27 - Alerte pluie (capteur de gouttes simulé).
#include "Arduino.h"
#include "../../27-alerte-pluie/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
static void capteur(int v) { mockEtatBroche[PIN_CAPTEUR_PLUIE] = v; }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0;
  etat = ETAT_SEC; etatCandidat = ETAT_SEC; debutCandidatMs = 0; derniereLectureMs = 0; valeurCapteur = 1023;
  debutPluieMs = 0; dureeDernierePluieMs = 0; nbPluies = 0; alerteEnCours = false; bipsRestants = 0; bipActif = false;
  capteur(1020); setup(); avancer(200);
}

static void test_calculerEtat() {
  VERIFIER(calculerEtat(1020, ETAT_SEC) == ETAT_SEC && calculerEtat(801, ETAT_SEC) == ETAT_SEC, "sec");
  VERIFIER(calculerEtat(799, ETAT_SEC) == ETAT_HUMIDE && calculerEtat(501, ETAT_SEC) == ETAT_HUMIDE, "humide");
  VERIFIER(calculerEtat(499, ETAT_SEC) == ETAT_PLUIE && calculerEtat(0, ETAT_SEC) == ETAT_PLUIE, "pluie");
}
static void test_hysteresis() {
  VERIFIER(calculerEtat(520, ETAT_PLUIE) == ETAT_PLUIE, "reste en pluie a 520");
  VERIFIER(calculerEtat(541, ETAT_PLUIE) == ETAT_HUMIDE, "redevient humide a 541");
  VERIFIER(calculerEtat(830, ETAT_HUMIDE) == ETAT_HUMIDE, "reste humide a 830");
  VERIFIER(calculerEtat(841, ETAT_HUMIDE) == ETAT_SEC, "redevient sec a 841");
  VERIFIER(calculerEtat(830, ETAT_PLUIE) == ETAT_HUMIDE, "pluie -> humide (pas directement sec)");
}
static void test_confirmation() {
  VERIFIER(delaiDeConfirmation(ETAT_SEC, ETAT_PLUIE) == CONFIRMATION_PLUIE_MS, "debut rapide");
  VERIFIER(delaiDeConfirmation(ETAT_SEC, ETAT_HUMIDE) == CONFIRMATION_PLUIE_MS, "debut rapide (humide)");
  VERIFIER(delaiDeConfirmation(ETAT_PLUIE, ETAT_SEC) == CONFIRMATION_SEC_MS, "fin lente");
  VERIFIER(delaiDeConfirmation(ETAT_PLUIE, ETAT_HUMIDE) == CONFIRMATION_SEC_MS, "baisse lente");
  VERIFIER(minutesDe(185000) == 3 && secondesDe(185000) == 5, "3 min 5 s");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BUZZER] == OUTPUT && mockModeBroche[PIN_LED_ROUGE] == OUTPUT, "sorties");
  VERIFIER(etat == ETAT_SEC && mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "sec : LED verte");
}
static void test_debutDePluie() {
  reinit();
  capteur(300); avancer(500);
  VERIFIER(etat == ETAT_SEC, "pas avant 1 s de confirmation");
  avancer(800);
  VERIFIER(etat == ETAT_PLUIE && nbPluies == 1, "pluie confirmee");
  VERIFIER(mockSerialSortie.find("PLUIE ! Rentre le linge") != std::string::npos, "message");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == LOW, "LED verte eteinte");
  VERIFIER(mockNbTone >= 1, "les bips commencent");
}
static void test_troisBips() {
  reinit(); capteur(300);
  int nbTonesVus = 0, sonAvant = 0;
  for (int i = 0; i < 300; i++) { avancer(10); int son = mockFrequenceTone[PIN_BUZZER]; if (son && !sonAvant) nbTonesVus++; sonAvant = son; }
  VERIFIER(nbTonesVus == 3, "3 bips exactement");
  VERIFIER(mockFrequenceTone[PIN_BUZZER] == 0, "buzzer silencieux ensuite");
}
static void test_ledClignoteEtResteRouge() {
  reinit(); capteur(300); avancer(1500);
  int fronts = 0, avant = 0;
  for (int i = 0; i < 400; i++) { avancer(10); int r = mockEtatBroche[PIN_LED_ROUGE]; if (r && !avant) fronts++; avant = r; }
  VERIFIER(fronts >= 3, "la LED rouge clignote pendant l'alerte");
  avancer(12000);
  int toujoursAllumee = 1; for (int i = 0; i < 100; i++) { avancer(10); if (!mockEtatBroche[PIN_LED_ROUGE]) toujoursAllumee = 0; }
  VERIFIER(toujoursAllumee, "puis LED rouge fixe tant qu'il pleut");
}
static void test_gouttesIsolees() {
  reinit();
  capteur(300); avancer(400); capteur(1020); avancer(2000);
  VERIFIER(etat == ETAT_SEC && nbPluies == 0 && mockNbTone == 0, "une goutte isolee ne declenche rien");
}
static void test_finDePluieEtDuree() {
  reinit(); capteur(300); avancer(61000);                 // 1 min de pluie
  capteur(1020); avancer(5000);
  VERIFIER(etat == ETAT_PLUIE, "pas fini apres 5 s de sec (les gouttes s'evaporent)");
  avancer(7000);
  VERIFIER(etat == ETAT_SEC, "fin de pluie apres 10 s de sec");
  VERIFIER(mockSerialSortie.find("Fin de la pluie. Duree : 1 min") != std::string::npos, "duree ~1 min affichee");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "LED verte revenue");
}
static void test_pluieQuiHesite() {
  reinit(); capteur(300); avancer(2000);
  for (int i = 0; i < 40; i++) { capteur(i % 2 ? 530 : 470); avancer(100); }
  VERIFIER(etat == ETAT_PLUIE, "valeurs autour du seuil : etat stable (hysteresis)");
}
static void test_deuxiemePluie() {
  reinit(); capteur(300); avancer(3000); capteur(1020); avancer(12000);
  mockNbTone = 0; capteur(250); avancer(3000);
  VERIFIER(nbPluies == 2 && mockNbTone >= 1, "une nouvelle alerte pour la 2e averse");
}
static void test_humidePuisPluie() {
  reinit(); capteur(700); avancer(2500);
  VERIFIER(etat == ETAT_HUMIDE, "humide");
  capteur(300); avancer(2500);
  VERIFIER(etat == ETAT_PLUIE && nbPluies == 1, "la pluie s'intensifie sans nouvelle alerte");
  VERIFIER(mockSerialSortie.find("s'intensifie") != std::string::npos, "message");
}

int main() {
  test_calculerEtat(); test_hysteresis(); test_confirmation(); test_setup(); test_debutDePluie(); test_troisBips();
  test_ledClignoteEtResteRouge(); test_gouttesIsolees(); test_finDePluieEtDuree(); test_pluieQuiHesite();
  test_deuxiemePluie(); test_humidePuisPluie();
  printf("TP27 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
