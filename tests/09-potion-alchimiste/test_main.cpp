// Tests unitaires du TP 09 - Potion de l'alchimiste (capteur TCS3200 simulé).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../09-potion-alchimiste/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

// ---- Faux capteur : renvoie une durée à l'état bas selon le filtre choisi (S2, S3) ----
static int couleurSimulee[3] = {0, 0, 0};   // la couleur que le capteur "voit"
static long blancSimule[3] = {100, 120, 140};
static unsigned long capteurSimule(int, int) {
  int s2 = mockEtatBroche[PIN_S2], s3 = mockEtatBroche[PIN_S3];
  int c = (s2 == LOW && s3 == LOW) ? ROUGE : (s2 == HIGH && s3 == HIGH) ? VERT : BLEU;
  // inverse du produit en croix : période = noir - valeur x (noir - blanc) / 255
  double periode = PERIODE_NOIR_US - couleurSimulee[c] * (double)(PERIODE_NOIR_US - blancSimule[c]) / 255.0;
  return (unsigned long)(periode / 2.0);    // le code multiplie par 2
}
static void voir(int r, int g, int b) { couleurSimulee[0] = r; couleurSimulee[1] = g; couleurSimulee[2] = b; }
static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockAnalogWrite[i] = 0; }
  mockEtatBroche[PIN_BOUTON_BLANC] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear();
  for (int c = 0; c < 3; c++) periodeBlancUs[c] = blancSimule[c];
  boutonPrecedent = HIGH; dernierAppuiMs = 0; calibrationDemandee = false; derniereMesureMs = 0;
  rvb[0] = rvb[1] = rvb[2] = 0; teinte = phEstime = -1;
  voir(0, 0, 0);
  mockPulseHook = capteurSimule;
  ecran.clear();
  setup();
}
// Couleurs de référence du jus de chou rouge
static void mesurerEtLire(int r, int g, int b) { voir(r, g, b); avancer(700); }

static void test_periodeVersCouleur() {
  VERIFIER(periodeVersCouleur(PERIODE_NOIR_US, 100) == 0, "noir = 0");
  VERIFIER(periodeVersCouleur(100, 100) == 255, "blanc = 255");
  VERIFIER(periodeVersCouleur(550, 100) == 127, "milieu ~ 127");
  VERIFIER(periodeVersCouleur(2000, 100) == 0, "plus noir que noir = 0");
  VERIFIER(periodeVersCouleur(50, 100) == 255, "plus blanc que blanc = 255");
  VERIFIER(periodeVersCouleur(0, 100) == 0, "pas de signal = 0");
}
static void test_teinte() {
  VERIFIER(PROCHE(calculerTeinte(255, 0, 0), 0, 0.01), "rouge = 0");
  VERIFIER(PROCHE(calculerTeinte(0, 255, 0), 120, 0.01), "vert = 120");
  VERIFIER(PROCHE(calculerTeinte(0, 0, 255), 240, 0.01), "bleu = 240");
  VERIFIER(PROCHE(calculerTeinte(255, 255, 0), 60, 0.01), "jaune = 60");
  VERIFIER(PROCHE(calculerTeinte(255, 0, 255), 300, 0.01), "magenta = 300");
  VERIFIER(PROCHE(calculerTeinte(0, 255, 255), 180, 0.01), "cyan = 180");
  VERIFIER(PROCHE(calculerTeinte(255, 0, 50), 348.2, 0.2), "rose-rouge ~ 348 (teinte negative corrigee)");
  VERIFIER(calculerTeinte(200, 200, 200) == -1.0, "gris : pas de teinte");
  VERIFIER(calculerTeinte(30, 5, 5) == -1.0, "trop sombre");
  VERIFIER(calculerTeinte(250, 230, 235) == -1.0, "presque blanc");
}
static void test_estimerPh() {
  VERIFIER(estimerPh(-1) == -1.0, "pas de teinte");
  VERIFIER(PROCHE(estimerPh(275), 7.0, 0.01), "violet = 7");
  VERIFIER(PROCHE(estimerPh(230), 9.0, 0.01), "bleu = 9");
  VERIFIER(PROCHE(estimerPh(345), 2.0, 0.01), "rose = 2");
  VERIFIER(PROCHE(estimerPh(120), 11.5, 0.01), "vert = 11,5");
  VERIFIER(PROCHE(estimerPh(30), 13, 0.01), "tres jaune plafonne a 13");
  VERIFIER(PROCHE(estimerPh(40), 13, 0.01), "avant le 1er point : 13");
  VERIFIER(PROCHE(estimerPh(0), 1.5, 0.01), "rouge pur (0 -> 360) = 1,5");
  VERIFIER(PROCHE(estimerPh(252.5), 8.0, 0.01), "interpolation : milieu de 230 et 275");
  VERIFIER(PROCHE(estimerPh(10), estimerPh(370), 0.01), "rouge au-dela de 360 reboucle");
  for (float t = 60; t < 345; t += 5)
    VERIFIER(estimerPh(t) >= estimerPh(t + 5), "le pH decroit quand la teinte augmente");
}
static void test_categories() {
  VERIFIER(strcmp(categoriePh(2.0), "Tr.acide") == 0, "tres acide");
  VERIFIER(strcmp(categoriePh(4.5), "Acide") == 0, "acide");
  VERIFIER(strcmp(categoriePh(7.0), "Neutre") == 0, "neutre");
  VERIFIER(strcmp(categoriePh(9.0), "Basique") == 0, "basique");
  VERIFIER(strcmp(categoriePh(12.5), "Tr.basiq") == 0, "tres basique");
  VERIFIER(strcmp(categoriePh(-1), "?") == 0, "inconnu");
  VERIFIER(strlen(categoriePh(2.0)) <= 8 && strlen(categoriePh(12.5)) <= 8, "8 caracteres max");
}
static void test_setup() {
  reinit();
  VERIFIER(mockEtatBroche[PIN_S0] == HIGH && mockEtatBroche[PIN_S1] == LOW, "echelle 20 %");
  VERIFIER(mockModeBroche[PIN_BOUTON_BLANC] == INPUT_PULLUP, "bouton en pull-up");
  VERIFIER(mockModeBroche[PIN_LED_ROUGE] == OUTPUT && mockModeBroche[PIN_SORTIE] == INPUT, "modes");
}
static void test_mesureCouleur() {
  reinit(); mesurerEtLire(180, 90, 30);
  VERIFIER(PROCHE(rvb[ROUGE], 180, 2) && PROCHE(rvb[VERT], 90, 2) && PROCHE(rvb[BLEU], 30, 2), "RVB retrouve");
  VERIFIER(PROCHE(mockAnalogWrite[PIN_LED_ROUGE], rvb[ROUGE], 0) && PROCHE(mockAnalogWrite[PIN_LED_VERTE], rvb[VERT], 0) && PROCHE(mockAnalogWrite[PIN_LED_BLEUE], rvb[BLEU], 0), "LED RVB reproduit la couleur");
}
static void test_potions() {
  struct Cas { const char* nom; int r, g, b; float phMin, phMax; const char* cat; };
  Cas cas[] = {
    {"jus de citron (rose)",   230, 60, 110, 1.0, 3.5, "Tr.acide"},
    {"vinaigre (rose-violet)", 200, 80, 190, 3.5, 6.5, "Acide"},
    {"eau (violet)",           140, 80, 200, 6.5, 7.6, "Neutre"},
    {"bicarbonate (bleu)",      60, 110, 230, 8.0, 10.0, "Basique"},
    {"lessive diluee (vert)",   70, 200, 80, 10.5, 12.5, "Tr.basiq"},
  };
  for (auto& c : cas) {
    reinit(); mesurerEtLire(c.r, c.g, c.b);
    VERIFIER(phEstime >= c.phMin && phEstime <= c.phMax, c.nom);
    VERIFIER(ecran.lignes[1].find(c.cat) != std::string::npos, "categorie affichee");
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement d'ecran");
  }
}
static void test_ecran() {
  reinit(); mesurerEtLire(140, 80, 200);
  VERIFIER(ecran.lignes[0].find("R140 V80 B200") == 0 || ecran.lignes[0].find("R139 V80 B200") == 0 || ecran.lignes[0].find("R14") == 0, "ligne 1 : RVB");
  VERIFIER(ecran.lignes[1].find("pH~7.") == 0 || ecran.lignes[1].find("pH~6.") == 0, "ligne 2 : pH");
  VERIFIER(ecran.lignes[0].size() == 16 && ecran.lignes[1].size() == 16, "lignes de 16 caracteres (anciens caracteres effaces)");
}
static void test_pasDeLiquide() {
  reinit(); mesurerEtLire(5, 5, 5);
  VERIFIER(phEstime == -1.0, "pas de pH");
  VERIFIER(ecran.lignes[1].find("Mets un liquide") == 0, "message");
}
static void test_pasDeTeinte() {
  reinit(); mesurerEtLire(200, 200, 200);
  VERIFIER(phEstime == -1.0, "gris : pas de pH");
  VERIFIER(ecran.lignes[1].find("Pas de teinte") == 0, "message");
}
static void test_calibrationBlanc() {
  reinit();
  for (int c = 0; c < 3; c++) periodeBlancUs[c] = 500;              // mauvais réglage
  voir(255, 255, 255);                                              // feuille blanche
  mockEtatBroche[PIN_BOUTON_BLANC] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON_BLANC] = HIGH; avancer(100);
  VERIFIER(periodeBlancUs[ROUGE] >= 99 && periodeBlancUs[ROUGE] <= 101, "blanc rouge calibre");
  VERIFIER(periodeBlancUs[VERT] >= 119 && periodeBlancUs[VERT] <= 121, "blanc vert calibre");
  VERIFIER(periodeBlancUs[BLEU] >= 139 && periodeBlancUs[BLEU] <= 141, "blanc bleu calibre");
  VERIFIER(mockSerialSortie.find("Blanc calibre") != std::string::npos, "message");
  avancer(700);
  VERIFIER(rvb[ROUGE] >= 253 && rvb[VERT] >= 253 && rvb[BLEU] >= 253, "blanc = 255,255,255 apres calibration");
}
static void test_calibrationIgnoreMesureAbsurde() {
  reinit(); voir(0, 0, 0);      // noir : période = PERIODE_NOIR -> refusée comme "blanc"
  mockEtatBroche[PIN_BOUTON_BLANC] = LOW; avancer(50); mockEtatBroche[PIN_BOUTON_BLANC] = HIGH; avancer(100);
  VERIFIER(periodeBlancUs[ROUGE] == blancSimule[ROUGE], "calibration sur du noir refusee");
}
static void test_ledQuandPasDeSignal() {
  reinit();
  mockPulseHook = nullptr; mockPulseDuree = 0; avancer(700);    // capteur débranché
  VERIFIER(rvb[0] == 0 && rvb[1] == 0 && rvb[2] == 0, "pas de signal = noir");
  VERIFIER(phEstime == -1.0, "pas de pH");
  mockPulseHook = capteurSimule;
}

int main() {
  test_periodeVersCouleur(); test_teinte(); test_estimerPh(); test_categories(); test_setup();
  test_mesureCouleur(); test_potions(); test_ecran(); test_pasDeLiquide(); test_pasDeTeinte();
  test_calibrationBlanc(); test_calibrationIgnoreMesureAbsurde(); test_ledQuandPasDeSignal();
  printf("TP09 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
