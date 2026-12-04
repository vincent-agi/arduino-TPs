// Tests unitaires du TP 39 - Podomètre (MPU-6050 simulé : marche, course, arrêt).
#include "Arduino.h"
#include "Wire.h"
#include "LiquidCrystal_I2C.h"
#include "../../39-podometre-sortie/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void reg(int index, double g) { int16_t v = (int16_t)lround(g * UNITES_PAR_G); mockWireRegistres[index] = (v >> 8) & 0xFF; mockWireRegistres[index + 1] = v & 0xFF; }
static void accel(double x, double y, double z) { reg(0, x); reg(2, y); reg(4, z); }
// Marche : un pic d'accélération (demi-sinusoïde de 120 ms, amplitude "amp" g) toutes les "periodeMs" millisecondes.
static unsigned long tMarche = 0;
static void marche(unsigned long dureeMs, unsigned long periodeMs, double amp = 0.45, double orientationX = 0, double orientationZ = 1) {
  for (unsigned long t = 0; t < dureeMs; t++) {
    unsigned long dansLePas = tMarche % periodeMs;
    double pic = (dansLePas < 120) ? amp * sin(M_PI * dansLePas / 120.0) : 0.0;
    accel(orientationX * (1.0 + pic), 0, orientationZ * (1.0 + pic));      // le pic s'ajoute dans la direction de la pesanteur
    mockMillis += 1; tMarche += 1; loop();
  }
}
static void immobile(unsigned long ms) { accel(0, 0, 1); for (unsigned long t = 0; t < ms; t++) { mockMillis += 1; loop(); } }
static void presser() { mockEtatBroche[PIN_BOUTON_RAZ] = LOW; immobile(100); mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; immobile(500); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; mockEtatBroche[PIN_POTENTIOMETRE] = 0;
  mockMillis = 1000; mockSerialSortie.clear(); mockWireCapteurAbsent = false; mockWireNbEcritures = 0; tMarche = 0;
  referenceG = 1.0; derniereMesureMs = 0; dernierChangementMs = 0; page = 0; boutonPrecedent = HIGH; dernierAppuiMs = 0; mpuOk = true;
  for (int i = 0; i < 14; i++) mockWireRegistres[i] = 0;
  accel(0, 0, 1);
  ecran.clear(); setup(); immobile(500);
}

static void test_calculs() {
  VERIFIER(PROCHE(calculerNormeG(0, 0, 1), 1.0, 1e-6) && PROCHE(calculerNormeG(1, 0, 0), 1.0, 1e-6) && PROCHE(calculerNormeG(3, 4, 12), 13, 1e-4), "norme 3D");
  VERIFIER(potentiometreVersFoulee(0) == 40.0 && potentiometreVersFoulee(1023) == 100.0, "foulee de 40 a 100 cm");
  for (int b = 1; b <= 1023; b++) VERIFIER(potentiometreVersFoulee(b) >= potentiometreVersFoulee(b - 1), "foulee croissante");
  VERIFIER(PROCHE(distanceMetres(1000, 65), 650.0, 1e-3) && distanceMetres(0, 65) == 0.0, "1000 pas de 65 cm = 650 m");
  VERIFIER(PROCHE(cadencePasParMinute(600), 100.0, 1e-4) && PROCHE(cadencePasParMinute(500), 120.0, 1e-4) && cadencePasParMinute(0) == 0.0, "cadence");
  VERIFIER(PROCHE(vitesseKmh(100, 65), 3.9, 0.01) && PROCHE(vitesseKmh(120, 75), 5.4, 0.01), "vitesse : 100 pas/min de 65 cm = 3,9 km/h");
  VERIFIER(PROCHE(calories(1.0, 45), 40.5, 1e-3) && calories(0, 45) == 0.0, "calories");
  int v[5] = {600, 620, 580, 600, 600};
  VERIFIER(PROCHE(moyenneIntervalles(v, 5), 600, 1e-3) && moyenneIntervalles(v, 0) == 0.0, "moyenne des intervalles");
}
static void test_setup() {
  reinit();
  VERIFIER(mockWireNbEcritures >= 2 && mockWireEcritures[0] == REGISTRE_ALIMENTATION, "MPU reveille");
  VERIFIER(mockModeBroche[PIN_BOUTON_RAZ] == INPUT_PULLUP && nbPas == 0, "bouton, zero pas");
  VERIFIER(ecran.lignes[0].find("Pas: 0") == 0 && ecran.lignes[1].find("Dist: 0.00 km") == 0, "ecran initial");
}
static void test_immobileNeCompteRien() {
  reinit(); immobile(10000);
  VERIFIER(nbPas == 0, "boitier immobile : 0 pas");
}
static void test_marche() {
  reinit(); marche(30000, 550);                           // 30 s a 109 pas/min
  VERIFIER(nbPas >= 53 && nbPas <= 56, "~ 54 pas en 30 s");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_distanceEtVitesse() {
  reinit();
  mockEtatBroche[PIN_POTENTIOMETRE] = 512;                 // foulee ~ 70 cm
  marche(60000, 550);
  float foulee = potentiometreVersFoulee(512);
  VERIFIER(PROCHE(fouleeCm, foulee, 0.01), "foulee lue sur le potentiometre");
  VERIFIER(PROCHE(distanceMetres(nbPas, fouleeCm), nbPas * foulee / 100, 0.01), "distance = pas x foulee");
  float cadence = cadencePasParMinute(moyenneIntervalles(intervalles, nbIntervalles));
  VERIFIER(PROCHE(cadence, 109, 4), "cadence ~ 109 pas/min");
  bool vuPage1 = false;
  for (int i = 0; i < 200; i++) { marche(50, 550); if (ecran.lignes[1].find("km/h") != std::string::npos && ecran.lignes[0].find("Temps 1 min") == 0) vuPage1 = true; }
  VERIFIER(vuPage1, "page 2 : temps, vitesse et calories");
}
static void test_course() {
  reinit(); marche(20000, 380, 0.9);                       // course : 158 pas/min, plus fort
  VERIFIER(nbPas >= 50 && nbPas <= 54, "course : ~ 52 pas en 20 s");
}
static void test_orientationDuBoitier() {
  reinit(); marche(20000, 550, 0.45, 1.0, 0.0);            // boitier pose sur la tranche (x = 1 g)
  VERIFIER(nbPas >= 34 && nbPas <= 38, "orientation differente : meme nombre de pas");
}
static void test_petitesSecousses() {
  reinit(); marche(20000, 550, 0.08);                      // petites vibrations (0,08 g) : pas des pas
  VERIFIER(nbPas == 0, "vibrations trop faibles : pas de pas");
}
static void test_arretEtReprise() {
  reinit(); marche(10000, 550);
  long avant = nbPas;
  immobile(8000);
  VERIFIER(nbPas == avant, "arret : le compteur ne bouge plus");
  VERIFIER(PROCHE(vitesseKmh(0, fouleeCm), 0.0, 1e-6), "vitesse nulle a l'arret");
  marche(10000, 550);
  VERIFIER(nbPas >= avant + 16, "reprise de la marche");
}
static void test_doubleComptage() {
  reinit(); marche(10000, 550);
  VERIFIER(nbPas >= 17 && nbPas <= 19, "un seul comptage par pas (pas de double comptage)");
}
static void test_raz() {
  reinit(); marche(10000, 550);
  VERIFIER(nbPas > 10, "des pas");
  presser();
  VERIFIER(nbPas == 0 && ecran.lignes[0].find("Pas: 0") == 0, "remise a zero");
  VERIFIER(mockSerialSortie.find("remis a zero") != std::string::npos, "serie");
}
static void test_mpuAbsent() {
  reinit(); mockWireCapteurAbsent = true; immobile(1000);
  VERIFIER(!mpuOk && ecran.lignes[0].find("MPU-6050 absent") == 0, "MPU absent signale");
  mockWireCapteurAbsent = false; immobile(500);
  VERIFIER(mpuOk, "reprise");
}

int main() {
  test_calculs(); test_setup(); test_immobileNeCompteRien(); test_marche(); test_distanceEtVitesse(); test_course();
  test_orientationDuBoitier(); test_petitesSecousses(); test_arretEtReprise(); test_doubleComptage(); test_raz(); test_mpuAbsent();
  printf("TP39 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
