// Tests unitaires du TP 42 - Pendule de Galilée (barrière infrarouge simulée).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../42-pendule-galilee-g/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t++) { mockMillis += 1; loop(); } }
static int brutPourLongueur(double m) { int cm = (int)lround(m * 100) - 20; return (int)(((long)cm * 1024 + 512) / 181); }
// Le pendule oscille avec la période "periodeMs" : la boule traverse la barrière toutes les demi-périodes.
static void pendule(double periodeMs, int nbPassagesVoulus) {
  double demi = periodeMs / 2;
  for (int i = 0; i < nbPassagesVoulus; i++) {
    mockEtatBroche[PIN_BARRIERE] = LOW; avancer(15); mockEtatBroche[PIN_BARRIERE] = HIGH;      // la boule coupe le faisceau 15 ms
    avancer((unsigned long)(demi - 15));
  }
}
static void regler(double longueurMetres) { mockEtatBroche[PIN_POTENTIOMETRE] = brutPourLongueur(longueurMetres); avancer(50); }

static void reinit(double longueur = 1.0) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BARRIERE] = HIGH; mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; mockEtatBroche[PIN_POTENTIOMETRE] = brutPourLongueur(longueur);
  mockMillis = 100000; mockMicrosExtra = 0; mockSerialSortie.clear();
  precedent = HIGH; nbPassages = 0; nbPeriodes = 0; indexPeriode = 0; dernierPassageUs = 0; boutonPrecedent = HIGH; dernierAppuiMs = 0; dernierAffichageMs = 0; redessiner = true;
  ecran.clear(); setup(); avancer(200);
}

static void test_calculs() {
  VERIFIER(PROCHE(periodeTheorique(1.0, 9.81), 2.006, 0.001), "L = 1 m : T = 2,006 s");
  VERIFIER(PROCHE(periodeTheorique(0.25, 9.81), 1.003, 0.001), "L = 25 cm : T = 1,003 s");
  VERIFIER(PROCHE(periodeTheorique(4.0, 9.81), 2 * periodeTheorique(1.0, 9.81), 1e-4), "L x4 : T x2");
  VERIFIER(PROCHE(calculerG(1.0, 2.006), 9.81, 0.02), "g = 9,81");
  VERIFIER(PROCHE(calculerG(1.0, periodeTheorique(1.0, 9.81)), 9.81, 1e-3) && PROCHE(calculerG(0.5, periodeTheorique(0.5, 1.62)), 1.62, 1e-3), "aller-retour (et sur la Lune !)");
  VERIFIER(calculerG(1.0, 0) == 0.0, "pas de division par zero");
  VERIFIER(periodeEntrePassages(2500000UL, 500000UL) == 2000000UL, "periode = passage n - passage n-2");
  VERIFIER(periodePlausible(2000000UL) && !periodePlausible(100000UL) && !periodePlausible(7000000UL), "plausibilite");
  unsigned long v[3] = {2000000UL, 2010000UL, 1990000UL};
  VERIFIER(PROCHE(moyennePeriodesSecondes(v, 3), 2.0, 1e-4) && moyennePeriodesSecondes(v, 0) == 0.0, "moyenne");
}
static void test_longueur() {
  VERIFIER(PROCHE(potentiometreVersLongueur(0), 0.20, 1e-4) && PROCHE(potentiometreVersLongueur(1023), 2.00, 1e-4), "20 cm a 2 m");
  for (int cm = 20; cm <= 200; cm++) VERIFIER(PROCHE(potentiometreVersLongueur(brutPourLongueur(cm / 100.0)), cm / 100.0, 1e-4), "chaque centimetre est reglable");
  for (int b = 1; b <= 1023; b++) VERIFIER(potentiometreVersLongueur(b) >= potentiometreVersLongueur(b - 1), "croissant");
}
static void test_setup() {
  reinit(1.25);
  VERIFIER(mockModeBroche[PIN_BARRIERE] == INPUT_PULLUP && PROCHE(longueurM, 1.25, 1e-3), "setup");
  VERIFIER(ecran.lignes[0].find("L=1.25 m") == 0 && ecran.lignes[1].find("Lache le pendule") == 0, "ecran initial");
}
static void test_mesureDeG() {
  double longueurs[] = {0.25, 0.50, 1.00, 1.50};
  for (double L : longueurs) {
    reinit(L);
    double T = periodeTheorique(L, 9.81) * 1000.0;
    pendule(T, 14);
    float Tmesuree = moyennePeriodesSecondes(periodesUs, nbPeriodes);
    VERIFIER(nbPeriodes == 5, "5 periodes");
    VERIFIER(PROCHE(Tmesuree * 1000.0, T, 3.0), "periode mesuree a 3 ms pres");
    VERIFIER(PROCHE(calculerG(longueurM, Tmesuree), 9.81, 0.25), "g mesure ~ 9,81");
  }
}
static void test_ecran() {
  reinit(1.0); pendule(periodeTheorique(1.0, 9.81) * 1000.0, 12); avancer(300);
  VERIFIER(ecran.lignes[0].find("L=1.00m T=2.006s") == 0 || ecran.lignes[0].find("L=1.00m T=2.007s") == 0 || ecran.lignes[0].find("L=1.00m T=2.005s") == 0, "ligne 1 : L et T");
  VERIFIER(ecran.lignes[1].find("g=9.") == 0 && ecran.lignes[1].find("m/s2 n=5") != std::string::npos, "ligne 2 : g et nombre de periodes");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  VERIFIER(mockSerialSortie.find("m/s2 (theorie : T = 2.006 s)") != std::string::npos, "serie : theorie");
}
static void test_unPassageIsole() {
  reinit(); pendule(2006, 2); avancer(300);
  VERIFIER(nbPeriodes == 0 && ecran.lignes[1].find("Lache le pendule") == 0, "il faut 3 passages pour une periode");
}
static void test_rebondsDuFaisceau() {
  reinit(1.0);
  double demi = periodeTheorique(1.0, 9.81) * 500.0;
  for (int i = 0; i < 12; i++) {
    mockEtatBroche[PIN_BARRIERE] = LOW; avancer(5); mockEtatBroche[PIN_BARRIERE] = HIGH; avancer(5);
    mockEtatBroche[PIN_BARRIERE] = LOW; avancer(5); mockEtatBroche[PIN_BARRIERE] = HIGH;       // double declenchement en 15 ms
    avancer((unsigned long)(demi - 15));
  }
  VERIFIER(nbPeriodes == 5 && PROCHE(moyennePeriodesSecondes(periodesUs, nbPeriodes), periodeTheorique(1.0, 9.81), 0.01), "les doubles declenchements ne faussent pas la periode");
}
static void test_changerLaLongueur() {
  reinit(1.0); pendule(periodeTheorique(1.0, 9.81) * 1000.0, 10);
  VERIFIER(nbPeriodes > 0, "mesures");
  regler(0.5);
  VERIFIER(PROCHE(longueurM, 0.5, 0.011) && nbPeriodes == 0, "changer la longueur efface les anciennes mesures");
  pendule(periodeTheorique(0.5, 9.81) * 1000.0, 10);
  VERIFIER(PROCHE(calculerG(longueurM, moyennePeriodesSecondes(periodesUs, nbPeriodes)), 9.81, 0.3), "g ~ 9,81 avec la nouvelle longueur");
}
static void test_penduleArrete() {
  reinit(1.0); pendule(periodeTheorique(1.0, 9.81) * 1000.0, 8);
  avancer(9000);
  VERIFIER(nbPassages == 0, "pendule arrete : les passages sont oublies");
  pendule(periodeTheorique(1.0, 9.81) * 1000.0, 3);
  VERIFIER(nbPassages == 3, "nouveau lancer pris en compte");
}
static void test_raz() {
  reinit(1.0); pendule(periodeTheorique(1.0, 9.81) * 1000.0, 8);
  mockEtatBroche[PIN_BOUTON_RAZ] = LOW; avancer(100); mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; avancer(500);
  VERIFIER(nbPeriodes == 0 && ecran.lignes[1].find("Lache le pendule") == 0, "RAZ");
}
static void test_lune() {
  reinit(1.0);
  double T = 2 * M_PI * sqrt(1.0 / 1.62) * 1000.0;                // le meme pendule sur la Lune : g = 1,62 m/s2
  pendule(T, 10);
  float g = calculerG(longueurM, moyennePeriodesSecondes(periodesUs, nbPeriodes));
  VERIFIER(PROCHE(g, 1.62, 0.1), "sur la Lune : g = 1,62");
}

int main() {
  test_calculs(); test_longueur(); test_setup(); test_mesureDeG(); test_ecran(); test_unPassageIsole(); test_rebondsDuFaisceau();
  test_changerLaLongueur(); test_penduleArrete(); test_raz(); test_lune();
  printf("TP42 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
