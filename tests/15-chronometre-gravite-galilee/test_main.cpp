// Tests unitaires du TP 15 - Chronomètre de Galilée (bouton, piézo, temps et écran simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../15-chronometre-gravite-galilee/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancerMs(unsigned long ms) { for (unsigned long t = 0; t < ms; t++) { mockMillis += 1; loop(); } }
static void bille(bool posee) { mockEtatBroche[PIN_BOUTON_LACHER] = posee ? LOW : HIGH; }
static void choc(int v) { mockEtatBroche[PIN_PIEZO] = v; }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockMillis = 1000; mockMicrosExtra = 0; mockSerialSortie.clear();
  etat = ETAT_ATTENTE_BILLE; nbEssais = 0; sommeG = 0; gMesure = 0; tempsChuteUs = 0; chutePerdue = false;
  debutPoseUs = 0; debutChuteUs = 0;
  bille(false); choc(0);
  ecran.clear();
  setup();
  avancerMs(5);                      // loop() tourne déjà avant que quelqu'un touche à quoi que ce soit
}
// Pose la bille, la lâche, et fait tomber le choc après dureeMs.
static void essai(unsigned long dureeMs, int intensiteChoc = 400) {
  bille(true); avancerMs(100);
  bille(false);                      // lâcher : le chrono démarre
  avancerMs(dureeMs);
  choc(intensiteChoc); avancerMs(10); choc(0);
  avancerMs(50);
}

static void test_calculerG() {
  VERIFIER(PROCHE(calculerG(1.0, 451500), 9.81, 0.02), "1 m en 451,5 ms : g = 9,81");
  VERIFIER(PROCHE(calculerG(2.0, 638600), 9.81, 0.02), "2 m en 638,6 ms");
  VERIFIER(PROCHE(calculerG(1.0, 500000), 8.0, 1e-4), "1 m en 0,5 s : g = 8");
  VERIFIER(calculerG(1.0, 0) == 0.0, "pas de division par zero");
  VERIFIER(calculerG(1.0, 400000) > calculerG(1.0, 500000), "plus court = g plus grand");
}
static void test_theorie() {
  VERIFIER(PROCHE(tempsTheoriqueSecondes(1.0), 0.4515, 0.0005), "t theorique pour 1 m");
  VERIFIER(PROCHE(tempsTheoriqueSecondes(4.0), 2 * tempsTheoriqueSecondes(1.0), 1e-4), "4 fois la hauteur = 2 fois le temps");
  VERIFIER(PROCHE(calculerG(1.0, (unsigned long)(tempsTheoriqueSecondes(1.0) * 1e6)), 9.81, 0.001), "aller-retour formule");
}
static void test_outils() {
  VERIFIER(microsecondesVersSecondes(1500000) == 1.5, "conversion");
  VERIFIER(PROCHE(ecartPourcent(9.81, 9.81), 0, 1e-6), "ecart nul");
  VERIFIER(PROCHE(ecartPourcent(10.791, 9.81), 10, 1e-3), "+10 %");
  VERIFIER(PROCHE(vitesseAuSol(9.81, 0.4515), 4.43, 0.01), "vitesse au sol ~4,43 m/s (16 km/h)");
  VERIFIER(mesurePlausible(9.8) && !mesurePlausible(2) && !mesurePlausible(40), "plausibilite");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON_LACHER] == INPUT_PULLUP, "bouton en pull-up");
  VERIFIER(etat == ETAT_ATTENTE_BILLE && ecran.lignes[1].find("Pose la bille") == 0, "message initial");
}
static void test_armement() {
  reinit(); bille(true); avancerMs(5);
  VERIFIER(etat == ETAT_ATTENTE_BILLE, "pas arme avant 20 ms");
  avancerMs(30);
  VERIFIER(etat == ETAT_ARME && ecran.lignes[0].find("Pret") == 0, "arme");
}
static void test_rebondSurLaPose() {
  reinit();
  for (int i = 0; i < 6; i++) { bille(i % 2 == 0); avancerMs(4); }    // la bille rebondit sur le contact
  VERIFIER(etat != ETAT_CHUTE && etat != ETAT_ARME, "rebonds de la pose ignores");
}
static void test_mesureComplete() {
  reinit(); essai(451);
  VERIFIER(etat == ETAT_RESULTAT, "resultat");
  VERIFIER(PROCHE(tempsChuteUs, 451000, 3000), "temps ~451 ms");
  VERIFIER(PROCHE(gMesure, 9.81, 0.15), "g ~9,81");
  VERIFIER(nbEssais == 1, "essai compte");
  VERIFIER(ecran.lignes[0].find("t=45") == 0, "ecran : temps");
  VERIFIER(ecran.lignes[1].find("g=9.") == 0 || ecran.lignes[1].find("g=10.") == 0, "ecran : g");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  VERIFIER(mockSerialSortie.find("Essai 1") != std::string::npos && mockSerialSortie.find("temps theorique") != std::string::npos, "serie");
}
static void test_precisionMicroseconde() {
  reinit();
  bille(true); avancerMs(100); bille(false);
  mockMicrosExtra = 0;
  avancerMs(451); mockMicrosExtra = 500;          // 450,5 ms exactement (1er tour de loop = detection du lacher)
  choc(500); loop(); choc(0);
  VERIFIER(etat == ETAT_RESULTAT && PROCHE(tempsChuteUs, 450500, 100), "mesure a la centaine de microsecondes");
  VERIFIER(PROCHE(gMesure, 9.855, 0.02), "g a 450,5 ms");
}
static void test_vibrationDuLacherIgnoree() {
  reinit(); bille(true); avancerMs(100); bille(false);
  choc(600); avancerMs(10); choc(0);              // vibration à 10 ms : ignorée
  VERIFIER(etat == ETAT_CHUTE, "vibration precoce ignoree");
  avancerMs(440); choc(500); avancerMs(5); choc(0);
  VERIFIER(etat == ETAT_RESULTAT && PROCHE(gMesure, 9.81, 0.5), "vrai impact detecte ensuite");
}
static void test_petitBruitIgnore() {
  reinit(); bille(true); avancerMs(100); bille(false);
  for (int i = 0; i < 400; i++) { choc(20 + (i % 30)); avancerMs(1); }   // bruit < 80
  VERIFIER(etat == ETAT_CHUTE, "bruit faible ignore");
}
static void test_pasDImpact() {
  reinit(); bille(true); avancerMs(100); bille(false);
  avancerMs(2100);
  VERIFIER(etat == ETAT_RESULTAT && chutePerdue && nbEssais == 0, "pas d'impact");
  VERIFIER(ecran.lignes[0].find("Pas d'impact") == 0, "message");
}
static void test_plusieursEssaisEtMoyenne() {
  reinit();
  essai(451); essai(455); essai(447);
  VERIFIER(nbEssais == 3, "3 essais");
  VERIFIER(PROCHE(sommeG / nbEssais, 9.81, 0.2), "moyenne ~9,8");
  VERIFIER(etat == ETAT_RESULTAT || etat == ETAT_ARME, "pret pour la suite");
}
static void test_nouvelEssaiApresResultat() {
  reinit(); essai(451);
  bille(true); avancerMs(100);
  VERIFIER(etat == ETAT_ARME, "re-arme apres un resultat");
}
static void test_mesureAberrante() {
  reinit(); essai(150);                          // 150 ms pour 1 m : g = 89 : impossible
  VERIFIER(nbEssais == 0, "mesure non plausible non comptee");
  VERIFIER(mockSerialSortie.find("non plausible") != std::string::npos, "message");
}

int main() {
  test_calculerG(); test_theorie(); test_outils(); test_setup(); test_armement(); test_rebondSurLaPose();
  test_mesureComplete(); test_precisionMicroseconde(); test_vibrationDuLacherIgnoree(); test_petitBruitIgnore();
  test_pasDImpact(); test_plusieursEssaisEtMoyenne(); test_nouvelEssaiApresResultat(); test_mesureAberrante();
  printf("TP15 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
