// Tests unitaires du TP 31 - Ératosthène (potentiomètre, bouton et écran simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../31-eratosthene-circonference-terre/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
static void valider() { mockEtatBroche[PIN_BOUTON] = LOW; avancer(60); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(400); }
// Positions du potentiomètre qui donnent un nombre (milieu de la "tranche").
static int brutPourOmbre(double cm) { int pas = (int)lround(cm * 2); return (int)(((long)pas * 1024 + 512) / 401); }
static int brutPourDistance(double km) { int pas = (int)lround(km / 10); return (int)(((long)pas * 1024 + 512) / 151); }
static void regler(int brut) { mockEtatBroche[PIN_POTENTIOMETRE] = brut; avancer(200); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH; mockEtatBroche[PIN_POTENTIOMETRE] = 0;
  mockMillis = 1000; mockSerialSortie.clear();
  etape = ETAPE_OMBRE_A; brutStable = 0; ombreACm = ombreBCm = distanceKm = 0; valeurEnCours = 0; circonferenceKm = 0; deltaAngle = 0;
  resultatValide = false; afficherEcart = false; boutonPrecedent = HIGH; dernierAppuiMs = 0; derniereLectureMs = 0; redessiner = true;
  ecran.clear(); setup(); avancer(100);
}
static void experience(double ombreA, double ombreB, double distance) {
  reinit();
  regler(brutPourOmbre(ombreA)); valider();
  regler(brutPourOmbre(ombreB)); valider();
  regler(brutPourDistance(distance)); valider();
}

static void test_potentiometre() {
  VERIFIER(potentiometreVersOmbreCm(0) == 0.0 && potentiometreVersOmbreCm(1023) == 200.0, "ombre de 0 a 200 cm");
  VERIFIER(potentiometreVersDistanceKm(0) == 0.0 && potentiometreVersDistanceKm(1023) == 1500.0, "distance de 0 a 1500 km");
  for (int b = 1; b <= 1023; b++) { VERIFIER(potentiometreVersOmbreCm(b) >= potentiometreVersOmbreCm(b - 1), "ombre croissante"); VERIFIER(potentiometreVersDistanceKm(b) >= potentiometreVersDistanceKm(b - 1), "distance croissante"); }
  for (double c = 0; c <= 200; c += 0.5) VERIFIER(potentiometreVersOmbreCm(brutPourOmbre(c)) == (float)c, "on peut regler chaque valeur au demi-cm");
  for (double d = 0; d <= 1500; d += 10) VERIFIER(potentiometreVersDistanceKm(brutPourDistance(d)) == (float)d, "on peut regler chaque dizaine de km");
}
static void test_trigonometrie() {
  VERIFIER(PROCHE(angleSoleilDegres(0, 100), 0.0, 1e-6), "ombre nulle : soleil a la verticale (puits de Syene)");
  VERIFIER(PROCHE(angleSoleilDegres(100, 100), 45.0, 1e-4), "ombre = hauteur : 45 degres");
  VERIFIER(PROCHE(angleSoleilDegres(12.6, 100), 7.18, 0.01), "12,6 cm pour 1 m : 7,2 degres (Alexandrie)");
  VERIFIER(PROCHE(angleSoleilDegres(173.2, 100), 60.0, 0.02), "ombre 1,73 m : 60 degres");
  VERIFIER(angleSoleilDegres(10, 100) < angleSoleilDegres(20, 100), "plus l'ombre est longue, plus le soleil est bas");
  VERIFIER(PROCHE(differenceAngles(7.2, 0), 7.2, 1e-6) && PROCHE(differenceAngles(0, 7.2), 7.2, 1e-6), "difference toujours positive");
}
static void test_circonference() {
  VERIFIER(PROCHE(circonferenceTerreKm(7.2, 800), 40000, 1), "Eratosthene : 360 x 800 / 7,2 = 40 000 km");
  VERIFIER(PROCHE(circonferenceTerreKm(360, 40075), 40075, 0.01), "un tour complet");
  VERIFIER(PROCHE(circonferenceTerreKm(1, 111.2), 40032, 1), "1 degre = 111 km");
  VERIFIER(circonferenceTerreKm(0.2, 800) == 0.0 && circonferenceTerreKm(0, 800) == 0.0, "angles trop proches : impossible");
  VERIFIER(PROCHE(ecartPourcent(40000, 40075), -0.187, 0.001) && PROCHE(ecartPourcent(44082, 40075), 10.0, 0.01), "ecart en %");
  VERIFIER(PROCHE(rayonDepuisCirconference(40075), 6378, 1), "rayon 6 378 km");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP, "pull-up");
  VERIFIER(etape == ETAPE_OMBRE_A && ecran.lignes[0].find("Ombre ville A :") == 0 && ecran.lignes[1].find("0.0 cm  [OK]") == 0, "ecran initial");
}
static void test_saisieEtEtapes() {
  reinit();
  regler(brutPourOmbre(12.5));
  VERIFIER(ecran.lignes[1].find("12.5 cm  [OK]") == 0, "ombre A en direct");
  valider();
  VERIFIER(etape == ETAPE_OMBRE_B && ecran.lignes[0].find("Ombre ville B :") == 0, "etape B");
  regler(brutPourOmbre(0)); valider();
  VERIFIER(etape == ETAPE_DISTANCE && ecran.lignes[0].find("Distance A-B :") == 0, "etape distance");
  regler(brutPourDistance(800));
  VERIFIER(ecran.lignes[1].find("800 km  [OK]") == 0, "distance en direct");
  valider();
  VERIFIER(etape == ETAPE_RESULTAT, "resultat");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_experienceHistorique() {
  experience(12.5, 0.0, 800);          // le potentiometre regle l'ombre au demi-cm : 12,5 cm (au lieu de 12,6)
  VERIFIER(resultatValide, "resultat valide");
  VERIFIER(PROCHE(deltaAngle, 7.125, 0.02), "angle 7,13 degres (arctan 0,125)");
  VERIFIER(PROCHE(circonferenceKm, 40420, 80), "~ 40 400 km");
  VERIFIER(ecran.lignes[0].find("Terre:40") == 0 && ecran.lignes[0].find("km") != std::string::npos, "ecran : Terre: ~40 000 km");
  VERIFIER(ecran.lignes[1].find("Angle: 7.1 deg") == 0, "ecran : angle");
  VERIFIER(mockSerialSortie.find("Circonference = 360 x 800 / 7.1") != std::string::npos, "serie : calcul");
  VERIFIER(mockSerialSortie.find("Rayon de la Terre : 6") != std::string::npos && mockSerialSortie.find("ecart avec la valeur reelle") != std::string::npos, "serie : rayon et ecart");
  avancer(3200);
  VERIFIER(ecran.lignes[1].find("Ecart: +0.") == 0, "ecran alterne : ecart de +0,x %");
  avancer(3000);
  VERIFIER(ecran.lignes[1].find("Angle:") == 0, "puis de nouveau l'angle");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_deuxVillesAuHasard() {
  // Paris (48,85 N) et Marseille (43,3 N) : environ 660 km. Le jour de l'equinoxe a midi, angle = latitude.
  double hauteur = HAUTEUR_GNOMON_CM;
  double ombreParis = hauteur * tan(48.85 * M_PI / 180.0), ombreMarseille = hauteur * tan(43.3 * M_PI / 180.0);
  experience(floor(ombreParis * 2) / 2, floor(ombreMarseille * 2) / 2, 620);
  VERIFIER(resultatValide && circonferenceKm > 36000 && circonferenceKm < 46000, "Paris-Marseille donne ~ 40 000 km a +-15 %");
}
static void test_ombresEgales() {
  experience(40.0, 40.0, 800);
  VERIFIER(!resultatValide && ecran.lignes[0].find("Impossible !") == 0, "ombres egales : impossible");
  VERIFIER(mockSerialSortie.find("impossible de calculer") != std::string::npos, "message");
}
static void test_recommencer() {
  experience(12.5, 0, 800);
  valider();
  VERIFIER(etape == ETAPE_OMBRE_A, "un appui dans le resultat recommence");
  VERIFIER(ecran.lignes[0].find("Ombre ville A :") == 0, "ecran de depart");
}
static void test_zoneMorte() {
  reinit(); regler(brutPourOmbre(50));
  float v = valeurEnCours;
  int b = mockEtatBroche[PIN_POTENTIOMETRE];
  for (int i = 0; i < 100; i++) { mockEtatBroche[PIN_POTENTIOMETRE] = b + (i % 2 ? 2 : -2); avancer(60); }
  VERIFIER(valeurEnCours == v, "petit tremblement ignore");
}

int main() {
  test_potentiometre(); test_trigonometrie(); test_circonference(); test_setup(); test_saisieEtEtapes();
  test_experienceHistorique(); test_deuxVillesAuHasard(); test_ombresEgales(); test_recommencer(); test_zoneMorte();
  printf("TP31 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
