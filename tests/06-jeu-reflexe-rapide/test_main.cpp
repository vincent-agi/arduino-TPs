// Tests unitaires du TP 06 - Jeu de réflexe.
#include "Arduino.h"
#include "../../06-jeu-reflexe-rapide/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)

static void reinit() {
  mockMillis = 0; mockSerialSortie.clear();
  mockEtatBroche[PIN_BOUTON_J1] = HIGH; mockEtatBroche[PIN_BOUTON_J2] = HIGH;   // relâchés (pull-up)
  boutonPrecedent[0] = boutonPrecedent[1] = HIGH;
  gagnant = 0; victoires[1] = victoires[2] = 0; meilleurTempsMs = 0; dernierTempsMs = 0;
  etat = ETAT_PRET; debutEtatMs = 0;
  setup();
}
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t++) { mockMillis += 1; loop(); } }
static void presser(int pin, unsigned long ms = 60) {
  mockEtatBroche[pin] = LOW; avancer(ms); mockEtatBroche[pin] = HIGH; avancer(5);
}
// Lance une manche et avance jusqu'au vert (ou presque).
static void lancerManche() { presser(PIN_BOUTON_J1); }
static void attendreLeVert() {
  for (int i = 0; i < 6000 && etat != ETAT_GO; i++) avancer(1);
}

static void test_evaluerReaction() {
  VERIFIER(strstr(evaluerReaction(100), "Eclair") != NULL, "<150");
  VERIFIER(strstr(evaluerReaction(200), "Excellent") != NULL, "<250");
  VERIFIER(strstr(evaluerReaction(300), "Bon") != NULL, "<400");
  VERIFIER(strstr(evaluerReaction(500), "Moyen") != NULL, "<700");
  VERIFIER(strstr(evaluerReaction(900), "Zzz") != NULL, ">=700");
  VERIFIER(strstr(evaluerReaction(150), "Excellent") != NULL, "borne 150");
}
static void test_autreJoueur() {
  VERIFIER(autreJoueur(1) == 2 && autreJoueur(2) == 1, "adversaire");
}
static void test_tirerDelai() {
  srand(3);
  unsigned long mini = 99999, maxi = 0;
  for (int i = 0; i < 2000; i++) { unsigned long d = tirerDelaiMs(); if (d < mini) mini = d; if (d > maxi) maxi = d; }
  VERIFIER(mini >= 2000 && maxi <= 5000, "delai entre 2 et 5 s");
  VERIFIER(maxi - mini > 2500, "delais varies");
}
static void test_clignotement() {
  VERIFIER(ledAllumeePendantClignotement(2, 0), "debut allume");
  VERIFIER(ledAllumeePendantClignotement(2, 299), "allume 299");
  VERIFIER(!ledAllumeePendantClignotement(2, 300), "eteint 300");
  VERIFIER(!ledAllumeePendantClignotement(2, 599), "eteint 599");
  VERIFIER(ledAllumeePendantClignotement(2, 600), "2e clignotement");
  VERIFIER(!ledAllumeePendantClignotement(2, 1200), "fini apres 2 clignotements");
  VERIFIER(!ledAllumeePendantClignotement(0, 0), "0 clignotement");
  int fronts = 0; bool avant = false;
  for (unsigned long t = 0; t < 3600; t++) { bool a = ledAllumeePendantClignotement(3, t); if (a && !avant) fronts++; avant = a; }
  VERIFIER(fronts == 3, "3 clignotements comptes");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON_J1] == INPUT_PULLUP && mockModeBroche[PIN_BOUTON_J2] == INPUT_PULLUP, "boutons en INPUT_PULLUP");
  VERIFIER(mockEtatBroche[PIN_LED_JAUNE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW && mockEtatBroche[PIN_LED_VERTE] == LOW, "jaune au depart");
  VERIFIER(etat == ETAT_PRET, "etat pret");
}
static void test_deroulementNormal() {
  reinit(); srand(1);
  lancerManche();
  VERIFIER(etat == ETAT_ATTENTE, "manche lancee");
  VERIFIER(mockEtatBroche[PIN_LED_ROUGE] == HIGH && mockEtatBroche[PIN_LED_JAUNE] == LOW, "rouge");
  unsigned long avantMs = mockMillis;
  attendreLeVert();
  unsigned long dureeRougeMs = mockMillis - avantMs;
  VERIFIER(etat == ETAT_GO && mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "vert");
  VERIFIER(dureeRougeMs >= 1900 && dureeRougeMs <= 5100, "rouge entre 2 et 5 s");
  avancer(250);
  presser(PIN_BOUTON_J2);
  VERIFIER(etat == ETAT_RESULTAT && gagnant == 2, "joueur 2 gagne");
  VERIFIER(dernierTempsMs >= 240 && dernierTempsMs <= 260, "temps de reaction ~250 ms");
  VERIFIER(victoires[2] == 1 && victoires[1] == 0, "score");
  VERIFIER(meilleurTempsMs == dernierTempsMs, "record");
  VERIFIER(mockSerialSortie.find("Le joueur 2 gagne en") != std::string::npos, "message");
}
static void test_fauxDepart() {
  reinit(); srand(2);
  lancerManche(); avancer(500);
  presser(PIN_BOUTON_J2);
  VERIFIER(etat == ETAT_RESULTAT, "faux depart termine la manche");
  VERIFIER(gagnant == 1, "l'adversaire gagne");
  VERIFIER(mockSerialSortie.find("Faux depart du joueur 2") != std::string::npos, "message faux depart");
  VERIFIER(meilleurTempsMs == 0, "pas de record sur faux depart");
  VERIFIER(ledResultat == PIN_LED_ROUGE && nbClignotementsResultat == 3, "rouge x3");
}
static void test_rebondAuLancementIgnore() {
  reinit(); srand(4);
  mockEtatBroche[PIN_BOUTON_J1] = LOW; avancer(10);
  mockEtatBroche[PIN_BOUTON_J1] = HIGH; avancer(5);     // rebond (J1 relâche 5 ms)
  mockEtatBroche[PIN_BOUTON_J1] = LOW; avancer(10);     // re-contact
  mockEtatBroche[PIN_BOUTON_J1] = HIGH; avancer(300);
  VERIFIER(etat == ETAT_ATTENTE, "toujours en attente : pas de faux depart par rebond");
}
static void test_pasDeReaction() {
  reinit(); srand(5);
  lancerManche(); attendreLeVert();
  avancer(3100);
  VERIFIER(etat == ETAT_RESULTAT && gagnant == 0, "manche annulee");
  VERIFIER(victoires[1] == 0 && victoires[2] == 0, "aucune victoire");
  VERIFIER(mockSerialSortie.find("annulee") != std::string::npos, "message");
}
static void test_boutonMaintenuNeCompteQuUneFois() {
  reinit(); srand(6);
  lancerManche(); attendreLeVert();
  mockEtatBroche[PIN_BOUTON_J1] = LOW; avancer(200);   // maintenu
  VERIFIER(victoires[1] == 1 && etat == ETAT_RESULTAT, "1 victoire");
  avancer(4000);                                         // toujours maintenu pendant et apres le resultat
  VERIFIER(victoires[1] == 1, "pas de double comptage");
}
static void test_clignotementsDuGagnant() {
  for (int joueur = 1; joueur <= 2; joueur++) {
    reinit(); srand(7 + joueur);
    lancerManche(); attendreLeVert(); avancer(300);
    presser(joueur == 1 ? PIN_BOUTON_J1 : PIN_BOUTON_J2);
    int fronts = 0; int avant = LOW;
    for (int i = 0; i < 2500; i++) {
      avancer(1);
      int v = mockEtatBroche[PIN_LED_VERTE];
      if (v == HIGH && avant == LOW && etat == ETAT_RESULTAT) fronts++;
      avant = v;
    }
    VERIFIER(fronts == joueur, "N clignotements verts pour le joueur N");
  }
}
static void test_retourAuDebutEtPlusieursManches() {
  reinit(); srand(11);
  for (int manche = 0; manche < 3; manche++) {
    lancerManche(); attendreLeVert(); avancer(200 + 50 * manche);
    presser(PIN_BOUTON_J1);
    avancer(3100);
    VERIFIER(etat == ETAT_PRET && mockEtatBroche[PIN_LED_JAUNE] == HIGH, "retour a l'etat pret (jaune)");
  }
  VERIFIER(victoires[1] == 3, "3 victoires");
  VERIFIER(meilleurTempsMs >= 190 && meilleurTempsMs <= 270, "record = plus petit temps");
}
static void test_dernierLedEteintes() {
  reinit(); srand(12);
  lancerManche();
  VERIFIER(mockEtatBroche[PIN_LED_ROUGE] + mockEtatBroche[PIN_LED_JAUNE] + mockEtatBroche[PIN_LED_VERTE] == 1, "une seule LED allumee");
}

int main() {
  test_evaluerReaction(); test_autreJoueur(); test_tirerDelai(); test_clignotement(); test_setup();
  test_deroulementNormal(); test_fauxDepart(); test_rebondAuLancementIgnore(); test_pasDeReaction();
  test_boutonMaintenuNeCompteQuUneFois(); test_clignotementsDuGagnant();
  test_retourAuDebutEtPlusieursManches(); test_dernierLedEteintes();
  printf("TP06 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
