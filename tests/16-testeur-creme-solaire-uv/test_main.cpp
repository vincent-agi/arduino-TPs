// Tests unitaires du TP 16 - Testeur de crème solaire UV (capteur GUVA simulé).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../16-testeur-creme-solaire-uv/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
// Fait lire au capteur un indice UV donné : tension = indice x 0,1 V.
static void soleil(double indice) { mockEtatBroche[PIN_CAPTEUR_UV] = (int)lround(indice * 0.1 / TENSION_REFERENCE_V * 1023.0); }
static void appuyer() { mockEtatBroche[PIN_BOUTON] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(400); }

static void reinit(double indice = 5.0) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH; soleil(indice);
  mockMillis = 1000; mockSerialSortie.clear();
  etat = ETAT_INDICE; indiceUv = indiceReference = 0; boutonPrecedent = HIGH; dernierAppuiMs = 0; derniereMesureMs = 0;
  ecran.clear(); setup();
}

static void test_conversions() {
  VERIFIER(PROCHE(brutVersTension(1023), 5.0, 1e-4), "1023 = 5 V");
  VERIFIER(PROCHE(brutVersTension(512), 2.5, 0.01), "512 = 2,5 V");
  VERIFIER(PROCHE(tensionVersIndiceUv(0.8), 8.0, 1e-4), "0,8 V = indice 8");
  VERIFIER(PROCHE(tensionVersIndiceUv(0.05), 0.5, 1e-4), "0,05 V = indice 0,5");
  VERIFIER(tensionVersIndiceUv(-0.1) == 0.0, "pas de valeur negative");
}
static void test_risque() {
  VERIFIER(niveauRisque(0) == 0 && niveauRisque(2.9) == 0, "faible");
  VERIFIER(niveauRisque(3) == 1 && niveauRisque(5.9) == 1, "modere");
  VERIFIER(niveauRisque(6) == 2 && niveauRisque(7.9) == 2, "eleve");
  VERIFIER(niveauRisque(8) == 3 && niveauRisque(10.9) == 3, "tres eleve");
  VERIFIER(niveauRisque(11) == 4 && niveauRisque(14) == 4, "extreme");
  VERIFIER(strcmp(nomRisque(3), "T.eleve") == 0 && strcmp(nomRisque(0), "Faible") == 0, "noms");
}
static void test_tempsCoupDeSoleil() {
  VERIFIER(minutesAvantCoupDeSoleil(8) == 20, "indice 8 : 20 min (167/8 = 20,9)");
  VERIFIER(minutesAvantCoupDeSoleil(3) == 55, "indice 3 : 55 min");
  VERIFIER(minutesAvantCoupDeSoleil(0.2) == 999, "pas d'UV");
  VERIFIER(minutesAvantCoupDeSoleil(1) == 167, "indice 1");
  VERIFIER(minutesAvantCoupDeSoleil(11) < minutesAvantCoupDeSoleil(4), "plus d'UV = moins de temps");
}
static void test_spf() {
  VERIFIER(PROCHE(calculerSpf(8, 0.4), 20, 1e-3), "SPF 20");
  VERIFIER(PROCHE(calculerSpf(8, 8), 1, 1e-6), "sans creme : SPF 1");
  VERIFIER(calculerSpf(8, 20) == 1.0, "ne descend pas sous 1");
  VERIFIER(calculerSpf(8, 0.0) == SPF_MAX && calculerSpf(8, 0.01) == SPF_MAX, "plafonne a 99");
  VERIFIER(calculerSpf(0, 5) == 1.0, "pas de reference");
  VERIFIER(PROCHE(pourcentageBloque(30), 96.67, 0.01), "SPF 30 = 96,7 %");
  VERIFIER(PROCHE(pourcentageBloque(2), 50.0, 1e-4), "SPF 2 = 50 %");
  VERIFIER(pourcentageBloque(1) == 0.0, "SPF 1 = 0 %");
}
static void test_setup() {
  reinit(); avancer(300);
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP, "bouton pull-up");
  VERIFIER(mockModeBroche[PIN_LED_VERTE] == OUTPUT && mockModeBroche[PIN_LED_ROUGE] == OUTPUT, "LED sorties");
}
static void test_ledsEtEcran() {
  reinit(1.5); avancer(400);
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "faible : verte");
  VERIFIER(ecran.lignes[0].find("Indice UV: 1.5") == 0, "ecran : indice");
  VERIFIER(ecran.lignes[1].find("Faible ~") == 0, "ecran : risque");
  soleil(8.0); avancer(400);
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == LOW && mockEtatBroche[PIN_LED_ROUGE] == HIGH, "fort : rouge");
  VERIFIER(ecran.lignes[0].find("Indice UV: 8.0") == 0, "ecran : 8.0");
  VERIFIER(ecran.lignes[1].find("T.eleve ~2") == 0, "ecran : temps");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_nuit() {
  reinit(0.0); avancer(400);
  VERIFIER(ecran.lignes[1].find("Faible") == 0 && ecran.lignes[1].find("min") == std::string::npos, "nuit : pas de minutes");
}
static void test_testCreme() {
  reinit(8.0); avancer(400);
  appuyer();
  VERIFIER(etat == ETAT_CREME && PROCHE(indiceReference, 8.0, 0.1), "reference memorisee");
  VERIFIER(mockSerialSortie.find("Reference sans creme") != std::string::npos, "message");
  soleil(0.4); avancer(400);                 // film avec creme devant le capteur
  VERIFIER(ecran.lignes[0].find("Creme: SPF 2") == 0, "SPF ~20 affiche");
  VERIFIER(ecran.lignes[1].find("UV bloques 9") == 0, "95 % bloques");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "protege : verte");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  appuyer();
  VERIFIER(etat == ETAT_INDICE, "retour a la mesure directe");
}
static void test_bonneCremeVsMauvaise() {
  reinit(8.0); avancer(400); appuyer();
  soleil(4.0); avancer(400); float spfFaible = calculerSpf(indiceReference, indiceUv);
  soleil(0.3); avancer(400); float spfFort = calculerSpf(indiceReference, indiceUv);
  VERIFIER(spfFort > 5 * spfFaible, "meilleure creme : SPF plus eleve");
}
static void test_pasAssezDUV() {
  reinit(0.4); avancer(400); appuyer();
  VERIFIER(etat == ETAT_PAS_ASSEZ_UV && indiceReference == 0.0, "pas de reference sans UV");
  VERIFIER(ecran.lignes[0].find("Pas assez d'UV") == 0, "message");
  avancer(2200);
  VERIFIER(etat == ETAT_INDICE, "retour apres le message");
}
static void test_boutonMaintenu() {
  reinit(8.0); avancer(400);
  mockEtatBroche[PIN_BOUTON] = LOW; avancer(3000);
  VERIFIER(etat == ETAT_CREME, "un appui maintenu = une seule action");
}

int main() {
  test_conversions(); test_risque(); test_tempsCoupDeSoleil(); test_spf(); test_setup(); test_ledsEtEcran();
  test_nuit(); test_testCreme(); test_bonneCremeVsMauvaise(); test_pasAssezDUV(); test_boutonMaintenu();
  printf("TP16 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
