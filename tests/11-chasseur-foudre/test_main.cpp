// Tests unitaires du TP 11 - Chasseur de foudre (lumière et son simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../11-chasseur-foudre/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t++) { mockMillis += 1; loop(); } }
static void lumiere(int v) { mockEtatBroche[PIN_LUMIERE] = v; }
static void son(int v) { mockEtatBroche[PIN_SON] = v; }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockMillis = 1000; mockSerialSortie.clear();
  etat = ETAT_ATTENTE; initialise = false; instantEclairMs = 0; retardMs = 0; nbOrages = 0;
  debutEtatMs = 0; dernierAffichageMs = 0;
  lumiere(300); son(512);
  ecran.clear();
  setup();
  avancer(300);
}
// Éclair (flash de 50 ms), puis tonnerre "delaiMs" après le DÉBUT de l'éclair.
static void orage(unsigned long delaiMs) {
  lumiere(750); avancer(50); lumiere(300);
  avancer(delaiMs - 50);
  son(900); avancer(20); son(512);
}

static void test_vitesseSon() {
  VERIFIER(PROCHE(vitesseSonMetresParSeconde(0), 331.3, 0.01), "0 C : 331,3 m/s");
  VERIFIER(PROCHE(vitesseSonMetresParSeconde(20), 343.4, 0.1), "20 C : 343,4 m/s");
  VERIFIER(vitesseSonMetresParSeconde(30) > vitesseSonMetresParSeconde(10), "plus chaud = plus rapide");
}
static void test_distance() {
  VERIFIER(PROCHE(distanceOrageMetres(1000, 20), 343.4, 0.1), "1 s = 343 m");
  VERIFIER(PROCHE(distanceOrageMetres(3000, 20), 1030.2, 0.2), "3 s ~ 1 km");
  VERIFIER(distanceOrageMetres(0, 20) == 0, "0 s = 0 m");
  VERIFIER(PROCHE(distanceRegle3SecondesMetres(3000), 1000, 1e-3), "regle des 3 s");
  float ecart = fabs(distanceOrageMetres(9000, 20) - distanceRegle3SecondesMetres(9000));
  VERIFIER(ecart < 0.05 * 3000, "la regle des 3 s est correcte a ~3 %");
}
static void test_detecteurs() {
  VERIFIER(eclairDetecte(450, 300) && !eclairDetecte(449, 300), "seuil eclair 150");
  VERIFIER(!eclairDetecte(100, 300), "baisse de lumiere : pas un eclair");
  VERIFIER(tonnerreDetecte(632, 512) && !tonnerreDetecte(631, 512), "seuil tonnerre 120");
  VERIFIER(tonnerreDetecte(392, 512), "bruit vers le bas aussi (valeur absolue)");
  VERIFIER(!tonnerreDetecte(520, 512), "petit bruit ignore");
  VERIFIER(PROCHE(suivreNiveau(100, 200), 101.0, 1e-4), "suivi lent");
}
static void test_setup() {
  reinit();
  VERIFIER(etat == ETAT_ATTENTE, "attente");
  VERIFIER(ecran.lignes[0].find("Chasseur foudre") == 0, "titre");
  VERIFIER(ecran.lignes[1].find("L:300 S:512") == 0, "niveaux affiches pour regler les seuils");
}
static void test_mesureComplete() {
  reinit(); orage(1000);
  VERIFIER(etat == ETAT_RESULTAT, "resultat");
  VERIFIER(retardMs >= 995 && retardMs <= 1010, "retard ~1000 ms");
  float m = distanceOrageMetres(retardMs, TEMPERATURE_AIR_C);
  VERIFIER(PROCHE(m, 343, 8), "~343 m");
  avancer(200);
  VERIFIER(ecran.lignes[0].find("Retard 1.0 s") == 0, "ecran : retard");
  VERIFIER(ecran.lignes[1].find("Orage: 34") == 0, "ecran : distance en m");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  VERIFIER(mockSerialSortie.find("TONNERRE") != std::string::npos, "message serie");
  VERIFIER(nbOrages == 1, "compte");
}
static void test_distanceEnKm() {
  reinit(); orage(5000);
  VERIFIER(etat == ETAT_RESULTAT, "resultat");
  avancer(200);
  VERIFIER(ecran.lignes[0].find("Retard 5.0 s") == 0, "retard 5 s");
  VERIFIER(ecran.lignes[1].find("Orage: 1.7 km") == 0, "1,7 km");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_ecranPendantLeCompte() {
  reinit(); lumiere(750); avancer(50); lumiere(300); avancer(1500);
  VERIFIER(etat == ETAT_COMPTE, "compte en cours");
  VERIFIER(ecran.lignes[0].find("ECLAIR") == 0, "ecran eclair");
  VERIFIER(ecran.lignes[1].find("Retard 1.5 s") == 0, "chrono en direct");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_tonnerreAvantEclairIgnore() {
  reinit(); son(950); avancer(30); son(512); avancer(500);
  VERIFIER(etat == ETAT_ATTENTE && nbOrages == 0, "un bruit sans eclair ne declenche rien");
}
static void test_changementDoucDeLumiere() {
  reinit();
  for (int v = 300; v <= 1000; v += 2) { lumiere(v); avancer(200); }   // le soleil se leve doucement
  VERIFIER(etat == ETAT_ATTENTE, "variation lente de lumiere ignoree");
}
static void test_bruitNormalIgnore() {
  reinit(); lumiere(750); avancer(50); lumiere(300);
  for (int i = 0; i < 2000; i++) { son(512 + (i % 40) - 20); avancer(1); }   // ±20 : bruit de fond
  VERIFIER(etat == ETAT_COMPTE, "bruit de fond ignore");
}
static void test_parasiteImmediat() {
  reinit(); lumiere(750); avancer(10); son(950); avancer(10); son(512);   // pic de son 10 ms apres le flash
  lumiere(300); avancer(100);
  VERIFIER(etat == ETAT_COMPTE, "parasite dans les 30 ms ignore");
}
static void test_tropLoin() {
  reinit(); lumiere(750); avancer(50); lumiere(300); avancer(30100);
  VERIFIER(etat == ETAT_PERDU, "orage trop loin");
  VERIFIER(ecran.lignes[0].find("Pas de tonnerre") == 0, "message");
  avancer(4100);
  VERIFIER(etat == ETAT_ATTENTE, "retour attente");
}
static void test_retourAttenteEtDeuxiemeOrage() {
  reinit(); orage(1000);
  avancer(10100);
  VERIFIER(etat == ETAT_ATTENTE, "retour a l'attente apres 10 s");
  orage(2000);
  VERIFIER(etat == ETAT_RESULTAT && nbOrages == 2, "deuxieme orage");
  VERIFIER(retardMs >= 1995 && retardMs <= 2010, "retard ~2 s");
}
static void test_precision() {
  reinit(); orage(300);       // 300 ms = 103 m
  VERIFIER(etat == ETAT_RESULTAT, "mesure courte");
  VERIFIER(PROCHE(distanceOrageMetres(retardMs, 20), 103, 5), "~103 m");
}

int main() {
  test_vitesseSon(); test_distance(); test_detecteurs(); test_setup(); test_mesureComplete(); test_distanceEnKm();
  test_ecranPendantLeCompte(); test_tonnerreAvantEclairIgnore(); test_changementDoucDeLumiere();
  test_bruitNormalIgnore(); test_parasiteImmediat(); test_tropLoin(); test_retourAttenteEtDeuxiemeOrage();
  test_precision();
  printf("TP11 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
