// Tests unitaires du TP 24 - Simulateur de phases de la Lune.
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../24-simulateur-phases-lune/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
static void pot(int brut) { mockEtatBroche[PIN_POTENTIOMETRE] = brut; avancer(120); }

static void reinit(int brut = 0) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_POTENTIOMETRE] = brut;
  mockMillis = 1000; mockSerialSortie.clear();
  brutStable = 0; jourCycle = 0; angleDegres = 0; phaseActuelle = -1; phasePrecedenteSerie = -1;
  derniereLectureMs = 0; afficherMaree = false; dernierChangementLigneMs = mockMillis; redessiner = true;
  ecran.clear(); setup(); avancer(100);
}

static void test_conversions() {
  VERIFIER(potentiometreVersJour(0) == 0.0 && PROCHE(potentiometreVersJour(1023), 29.53, 1e-4), "0 a 29,53 jours");
  VERIFIER(PROCHE(potentiometreVersJour(512), 14.78, 0.02), "milieu : ~14,8 jours");
  VERIFIER(potentiometreVersJour(-5) == 0.0 && PROCHE(potentiometreVersJour(9999), 29.53, 1e-4), "bornes");
  VERIFIER(jourVersAngle(0) == 0.0 && PROCHE(jourVersAngle(29.53), 360.0, 1e-3), "0 a 360 degres");
  VERIFIER(PROCHE(jourVersAngle(14.765), 180.0, 0.01) && PROCHE(jourVersAngle(7.3825), 90.0, 0.01), "180 et 90 degres");
  VERIFIER(PROCHE(jourVersAngle(1.0), 12.19, 0.01), "~12,2 degres par jour");
}
static void test_illumination() {
  VERIFIER(PROCHE(illuminationPourcent(0), 0, 1e-3) && PROCHE(illuminationPourcent(360), 0, 1e-3), "nouvelle lune : 0 %");
  VERIFIER(PROCHE(illuminationPourcent(90), 50, 1e-3) && PROCHE(illuminationPourcent(270), 50, 1e-3), "quartiers : 50 %");
  VERIFIER(PROCHE(illuminationPourcent(180), 100, 1e-3), "pleine lune : 100 %");
  VERIFIER(PROCHE(illuminationPourcent(45), 14.6, 0.1) && PROCHE(illuminationPourcent(135), 85.4, 0.1), "croissant 15 %, gibbeuse 85 %");
  for (int a = 0; a < 180; a += 5) VERIFIER(illuminationPourcent(a) <= illuminationPourcent(a + 5), "croit jusqu'a la pleine lune");
  for (int a = 180; a < 360; a += 5) VERIFIER(illuminationPourcent(a) >= illuminationPourcent(a + 5), "decroit apres");
}
static void test_phases() {
  VERIFIER(numeroPhase(0) == 0 && numeroPhase(22.4) == 0 && numeroPhase(337.6) == 0 && numeroPhase(360) == 0, "nouvelle lune");
  VERIFIER(numeroPhase(22.5) == 1 && numeroPhase(45) == 1 && numeroPhase(67.4) == 1, "premier croissant");
  VERIFIER(numeroPhase(90) == 2 && numeroPhase(135) == 3 && numeroPhase(180) == 4, "quartier, gibbeuse, pleine");
  VERIFIER(numeroPhase(225) == 5 && numeroPhase(270) == 6 && numeroPhase(315) == 7, "decroissante");
  for (int a = 0; a <= 360; a++) VERIFIER(numeroPhase(a) >= 0 && numeroPhase(a) < NB_PHASES, "numero valide");
  for (int p = 0; p < NB_PHASES; p++) VERIFIER(strlen(nomPhase(p)) <= 16, "nom tient sur l'ecran");
  VERIFIER(strcmp(nomPhase(4), "Pleine lune") == 0 && strcmp(nomPhase(0), "Nouvelle lune") == 0, "noms");
}
static void test_marees() {
  VERIFIER(PROCHE(forceMaree(0), 1, 1e-4) && PROCHE(forceMaree(180), 1, 1e-4) && PROCHE(forceMaree(90), 0, 1e-4), "force de maree");
  VERIFIER(strcmp(typeMaree(0), "Vive-eau") == 0 && strcmp(typeMaree(180), "Vive-eau") == 0 && strcmp(typeMaree(350), "Vive-eau") == 0, "vive-eau");
  VERIFIER(strcmp(typeMaree(90), "Morte-eau") == 0 && strcmp(typeMaree(270), "Morte-eau") == 0, "morte-eau");
  VERIFIER(strcmp(typeMaree(45), "Vive-eau") == 0 && strcmp(typeMaree(60), "Moyenne") == 0, "maree moyenne ailleurs");
}
static void test_croissante() {
  VERIFIER(luneCroissante(10) && luneCroissante(179) && !luneCroissante(180) && !luneCroissante(300), "croissante / decroissante");
}
static void test_ecranNouvelleLune() {
  reinit(0);
  VERIFIER(ecran.lignes[0].find("J0.0   0d   0%") == 0, "ligne 1 nouvelle lune");
  VERIFIER(ecran.lignes[1].find("Nouvelle lune") == 0, "ligne 2");
}
static void test_ecranPleineLune() {
  reinit(512);
  VERIFIER(ecran.lignes[0].find("J14.8 180d 100%") == 0 || ecran.lignes[0].find("J14.8 179d  99%") == 0 || ecran.lignes[0].find("J14.8 180d  99%") == 0, "ligne 1 pleine lune");
  VERIFIER(ecran.lignes[1].find("Pleine lune") == 0, "ligne 2 : pleine lune");
}
static void test_ecranSansDebordement() {
  reinit(0);
  for (int b = 0; b <= 1023; b += 17) {
    pot(b);
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
    VERIFIER(ecran.lignes[0].size() == 16 && ecran.lignes[1].size() == 16, "lignes de 16 caracteres");
  }
}
static void test_parcoursDuCycle() {
  reinit(0);
  int attendu[] = {0, 1, 2, 3, 4, 5, 6, 7};
  int vus[8] = {0}; int dernier = 0, changements = 0;
  for (int b = 0; b <= 1023; b += 4) {
    pot(b);
    vus[phaseActuelle]++;
    if (phaseActuelle != dernier) { changements++; dernier = phaseActuelle; }
  }
  for (int p = 0; p < 8; p++) VERIFIER(vus[p] > 0 && attendu[p] == p, "chaque phase est atteinte");
  VERIFIER(changements >= 7 && changements <= 8, "7 changements de phase (8 si retour a la nouvelle lune)");
}
static void test_alternanceMaree() {
  reinit(256);                                           // ~jour 7,4 : premier quartier (90 deg)
  VERIFIER(ecran.lignes[1].find("Premier quartier") == 0, "phase affichee d'abord");
  avancer(3200);
  VERIFIER(ecran.lignes[1].find("Maree:Morte-eau") == 0, "puis la maree : morte-eau au quartier");
  avancer(3000);
  VERIFIER(ecran.lignes[1].find("Premier quartier") == 0, "puis de nouveau la phase");
  reinit(0); avancer(3200);
  VERIFIER(ecran.lignes[1].find("Maree:Vive-eau") == 0, "nouvelle lune : vive-eau");
}
static void test_messageSerie() {
  reinit(0); pot(512);
  VERIFIER(mockSerialSortie.find("Pleine lune - jour 14.8") != std::string::npos, "message serie a la pleine lune");
  VERIFIER(mockSerialSortie.find("% eclairee") != std::string::npos, "pourcentage dans le message");
  size_t n = 0, pos = 0; while ((pos = mockSerialSortie.find(" - jour ", pos)) != std::string::npos) { n++; pos++; }
  VERIFIER(n == 2, "un message par changement de phase (pas de repetition)");
}
static void test_zoneMorte() {
  reinit(300);
  float j = jourCycle;
  for (int i = 0; i < 100; i++) { mockEtatBroche[PIN_POTENTIOMETRE] = 300 + (i % 2 ? 2 : -2); avancer(60); }
  VERIFIER(jourCycle == j, "petit tremblement ignore");
}

int main() {
  test_conversions(); test_illumination(); test_phases(); test_marees(); test_croissante();
  test_ecranNouvelleLune(); test_ecranPleineLune(); test_ecranSansDebordement(); test_parcoursDuCycle();
  test_alternanceMaree(); test_messageSerie(); test_zoneMorte();
  printf("TP24 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
