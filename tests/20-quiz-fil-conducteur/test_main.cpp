// Tests unitaires du TP 20 - Quiz du fil conducteur (cartes à résistances simulées).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../20-quiz-fil-conducteur/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 5) { mockMillis += 5; loop(); } }
// Valeur de la prise quand la carte N est branchée (avec la vraie tolérance des résistances en option).
static int brutCarte(int n, double tolerance = 0.0) {
  double rx = RESISTANCES_CARTES[n - 1] * (1.0 + tolerance);
  return (int)lround(1023.0 * rx / (RESISTANCE_FIXE_OHMS + rx));
}
static void brancher(int n, double tolerance = 0.0) { mockEtatBroche[PIN_PRISE] = brutCarte(n, tolerance); }
static void retirer() { mockEtatBroche[PIN_PRISE] = 1023; }
// Répond à la question en cours avec la carte n, attend le message, retire la carte et passe à la suite.
static void repondre(int n) { brancher(n); avancer(300); retirer(); avancer(2200); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockEtatBroche[PIN_PRISE] = 1023;
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0;
  carteStable = carteCandidate = 0; debutCandidateMs = 0; attendreRetrait = false; melodieEnCours = false;
  ecran.clear(); setup(); avancer(300);
}

static void test_valeursAttendues() {
  VERIFIER(brutAttendu(1) == 93 && brutAttendu(2) == 184 && brutAttendu(3) == 327 && brutAttendu(4) == 512 && brutAttendu(5) == 703, "valeurs du pont diviseur");
  for (int c = 1; c < NB_CARTES; c++) VERIFIER(brutAttendu(c) < brutAttendu(c + 1), "cartes bien separees");
}
static void test_reconnaissance() {
  for (int c = 1; c <= NB_CARTES; c++) VERIFIER(reconnaitreCarte(brutAttendu(c)) == c, "carte exacte reconnue");
  for (int c = 1; c <= NB_CARTES; c++) {
    VERIFIER(reconnaitreCarte(brutCarte(c, +0.05)) == c, "carte +5 % reconnue");
    VERIFIER(reconnaitreCarte(brutCarte(c, -0.05)) == c, "carte -5 % reconnue");
    VERIFIER(reconnaitreCarte(brutCarte(c, +0.10)) == c, "carte +10 % reconnue");
    VERIFIER(reconnaitreCarte(brutCarte(c, -0.10)) == c, "carte -10 % reconnue");
  }
  VERIFIER(reconnaitreCarte(1023) == 0 && reconnaitreCarte(960) == 0, "prise ouverte : aucune carte");
  VERIFIER(reconnaitreCarte(0) == 0 && reconnaitreCarte(10) == 0, "court-circuit : aucune carte");
  VERIFIER(reconnaitreCarte(250) == 2 || reconnaitreCarte(250) == 3, "valeur entre 2 cartes : la plus proche");
}
static void test_messageFinal() {
  VERIFIER(strcmp(messageFinal(5), "Champion !") == 0 && strcmp(messageFinal(3), "Bien joue !") == 0, "messages");
  VERIFIER(strcmp(messageFinal(1), "Courage !") == 0 && strcmp(messageFinal(0), "Reessaie !") == 0, "messages 2");
}
static void test_questionsTiennentSurLEcran() {
  for (int q = 0; q < NB_QUESTIONS; q++) {
    char t[32]; snprintf(t, sizeof(t), "%d.%s", q + 1, QUESTIONS_LIGNE1[q]);
    VERIFIER(strlen(t) <= 16, "ligne 1 <= 16");
    VERIFIER(strlen(QUESTIONS_LIGNE2[q]) <= 16, "ligne 2 <= 16");
    VERIFIER(BONNES_REPONSES[q] >= 1 && BONNES_REPONSES[q] <= 4, "reponse parmi les cartes 1 a 4");
  }
}
static void test_setup() {
  reinit();
  VERIFIER(etat == ETAT_QUESTION && questionActuelle == 0 && score == 0, "debut de partie");
  VERIFIER(ecran.lignes[0].find("1.Qui conduit ?") == 0 && ecran.lignes[1].find("1Bois 2Fer 3Pvc") == 0, "question 1 affichee");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_bonneReponse() {
  reinit(); brancher(2); avancer(300);
  VERIFIER(score == 1 && ecran.lignes[1].find("Bravo") == 0, "bonne reponse : point + message");
  VERIFIER(mockNbTone >= 1 && mockSerialSortie.find("Carte 2 : juste") != std::string::npos, "son + serie");
}
static void test_mauvaiseReponse() {
  reinit(); brancher(1); avancer(300);
  VERIFIER(score == 0 && ecran.lignes[1].find("Rate") == 0, "mauvaise reponse");
  VERIFIER(mockFrequenceTone[PIN_BUZZER] < 400, "son grave");
}
static void test_carteLaisseeBranchee() {
  reinit(); brancher(2); avancer(5000);               // on laisse la carte branchee
  VERIFIER(score == 1 && questionActuelle == 1, "passe a la question 2 sans compter 2 fois");
  VERIFIER(ecran.lignes[0].find("2.Pile: bornes ?") == 0, "question 2 affichee");
  avancer(2000);
  VERIFIER(score == 1 && questionActuelle == 1, "la carte encore branchee ne repond pas a la question 2");
  retirer(); avancer(500);
  brancher(2); avancer(300);
  VERIFIER(score == 2, "apres retrait : la reponse compte");
}
static void test_fauxContact() {
  reinit();
  for (int i = 0; i < 8; i++) { brancher(2); avancer(60); retirer(); avancer(60); }    // contact qui vibre
  VERIFIER(score == 0 && etat == ETAT_QUESTION, "faux contacts ignores");
  brancher(2); avancer(300);
  VERIFIER(score == 1, "contact stable : valide");
}
static void test_carte5Passer() {
  reinit(); brancher(5); avancer(300);
  VERIFIER(score == 0 && ecran.lignes[1].find("On passe") == 0, "carte 5 : on passe");
  retirer(); avancer(2200);
  VERIFIER(questionActuelle == 1, "question suivante");
}
static void test_partieParfaite() {
  reinit();
  for (int q = 0; q < NB_QUESTIONS; q++) repondre(BONNES_REPONSES[q]);
  VERIFIER(etat == ETAT_FIN && score == 5, "partie parfaite");
  VERIFIER(ecran.lignes[0].find("Score : 5/5") == 0 && ecran.lignes[1].find("Champion") == 0, "ecran final");
  VERIFIER(mockSerialSortie.find("Score : 5/5") != std::string::npos, "serie");
}
static void test_partieMoyenne() {
  reinit();
  int reponses[] = {BONNES_REPONSES[0], 1, BONNES_REPONSES[2], 4, BONNES_REPONSES[4]};
  for (int q = 0; q < NB_QUESTIONS; q++) repondre(reponses[q]);
  VERIFIER(etat == ETAT_FIN && score == 3, "3/5");
  VERIFIER(ecran.lignes[1].find("Bien joue") == 0, "message 3/5");
}
static void test_rejouer() {
  reinit();
  for (int q = 0; q < NB_QUESTIONS; q++) repondre(BONNES_REPONSES[q]);
  avancer(1500);
  brancher(1); avancer(400);
  VERIFIER(etat == ETAT_QUESTION && questionActuelle == 0 && score == 0, "nouvelle partie");
  VERIFIER(ecran.lignes[0].find("1.") == 0, "question 1");
  avancer(1000);
  VERIFIER(score == 0 && questionActuelle == 0, "la carte qui a relance ne repond pas a la 1re question");
  retirer(); avancer(500); brancher(2); avancer(300);
  VERIFIER(score == 1, "puis on peut repondre");
}
static void test_tousLesCardsToleranceReelle() {
  reinit(); brancher(BONNES_REPONSES[0], -0.05); avancer(300);
  VERIFIER(score == 1, "resistance a -5 % reconnue en jeu");
}

int main() {
  test_valeursAttendues(); test_reconnaissance(); test_messageFinal(); test_questionsTiennentSurLEcran(); test_setup();
  test_bonneReponse(); test_mauvaiseReponse(); test_carteLaisseeBranchee(); test_fauxContact(); test_carte5Passer();
  test_partieParfaite(); test_partieMoyenne(); test_rejouer(); test_tousLesCardsToleranceReelle();
  printf("TP20 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
