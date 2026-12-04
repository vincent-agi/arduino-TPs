// Tests unitaires du TP 26 - Pluviomètre à bascule (reed simulé).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../26-pluviometre-bascule/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 20) { mockMillis += 20; loop(); } }
static void bascule() { mockEtatBroche[PIN_REED] = LOW; avancer(60); mockEtatBroche[PIN_REED] = HIGH; avancer(240); }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_REED] = HIGH; mockEtatBroche[PIN_BOUTON_RAZ] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear();
  reedPrecedent = HIGH; boutonPrecedent = HIGH; derniereBasculeMs = 0; dernierAppuiMs = 0; dernierAffichageMs = 0;
  ecran.clear(); setup(); avancer(100);
}

static void test_surfaceEtMm() {
  VERIFIER(PROCHE(surfaceEntonnoirCm2(10), 78.54, 0.01), "disque de 10 cm : 78,54 cm2");
  VERIFIER(PROCHE(surfaceEntonnoirCm2(20), 4 * surfaceEntonnoirCm2(10), 0.01), "diametre x2 = surface x4");
  VERIFIER(PROCHE(mmParBascule(2.0, 10.0), 0.2546, 0.0005), "2 mL sur 78,5 cm2 = 0,2546 mm");
  VERIFIER(PROCHE(mmParBascule(1.0, 10.0), 0.1273, 0.0005), "1 mL");
  VERIFIER(PROCHE(mmParBascule(78.54, 10.0), 10.0, 0.01), "78,5 mL sur 78,5 cm2 = 10 mm");
  VERIFIER(PROCHE(pluieEnMm(100), 25.46, 0.05), "100 bascules ~ 25,5 mm");
  VERIFIER(pluieEnMm(0) == 0.0, "0 bascule");
}
static void test_intensite() {
  VERIFIER(intensiteMmParHeure(0) == 0.0, "pas de pluie");
  VERIFIER(PROCHE(intensiteMmParHeure(10), 0.2546 * 10 * 6, 0.01), "10 bascules en 10 min = x6 par heure");
  VERIFIER(niveauPluie(0) == PLUIE_AUCUNE && niveauPluie(0.5) == PLUIE_FAIBLE && niveauPluie(2.4) == PLUIE_FAIBLE, "faible");
  VERIFIER(niveauPluie(2.5) == PLUIE_MODEREE && niveauPluie(7.5) == PLUIE_MODEREE, "moderee");
  VERIFIER(niveauPluie(7.7) == PLUIE_FORTE && niveauPluie(49.9) == PLUIE_FORTE && niveauPluie(50) == PLUIE_VIOLENTE, "forte / violente");
  VERIFIER(strcmp(nomNiveauPluie(PLUIE_AUCUNE), "Sec") == 0 && strcmp(nomNiveauPluie(PLUIE_VIOLENTE), "Violente") == 0, "noms");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_REED] == INPUT_PULLUP && mockModeBroche[PIN_BOUTON_RAZ] == INPUT_PULLUP, "entrees en pull-up");
  VERIFIER(ecran.lignes[0].find("Total: 0.0 mm") == 0 && ecran.lignes[1].find("0.0mm/h Sec") == 0, "ecran au depart");
  VERIFIER(mockSerialSortie.find("1 bascule = 0.255 mm") != std::string::npos, "serie : valeur d'une bascule");
}
static void test_comptageDesBascules() {
  reinit();
  for (int i = 0; i < 10; i++) bascule();
  VERIFIER(nbBasculesTotal == 10, "10 bascules comptees");
  VERIFIER(ecran.lignes[0].find("Total: 2.5 mm") == 0, "10 x 0,2546 = 2,5 mm");
  VERIFIER(mockSerialSortie.find("Bascule ! Total : 2.55 mm") != std::string::npos, "serie");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_rebondsDuReed() {
  reinit();
  for (int i = 0; i < 4; i++) { mockEtatBroche[PIN_REED] = LOW; avancer(20); mockEtatBroche[PIN_REED] = HIGH; avancer(20); }   // rebonds rapides (moins de 150 ms)
  avancer(300);
  VERIFIER(nbBasculesTotal == 1, "les rebonds du reed comptent pour 1 seule bascule");
}
static void test_aimantImmobile() {
  reinit(); mockEtatBroche[PIN_REED] = LOW; avancer(5000);
  VERIFIER(nbBasculesTotal == 1, "aimant maintenu devant le reed : une seule bascule");
}
static void test_intensiteEnDirect() {
  reinit();
  for (int i = 0; i < 10; i++) { bascule(); avancer(5700); }            // 10 bascules en ~1 minute
  VERIFIER(nbBasculesTotal == 10, "10 bascules");
  float attendu = intensiteMmParHeure(10);
  char texte[32]; snprintf(texte, sizeof(texte), "%dmm/h Forte", (int)(attendu + 0.5));
  VERIFIER(ecran.lignes[1].find(texte) == 0, "intensite + niveau (forte) affiches");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_fenetreGlissante() {
  reinit();
  for (int i = 0; i < 5; i++) bascule();
  VERIFIER(basculesSurLesDernieresMinutes(10) == 5, "5 dans les 10 dernieres minutes");
  avancer(11 * 60000UL);
  VERIFIER(basculesSurLesDernieresMinutes(10) == 0, "plus rien apres 11 minutes");
  VERIFIER(basculesSurLesDernieresMinutes(60) == 5, "mais toujours dans l'heure");
  VERIFIER(ecran.lignes[1].find("0.0mm/h Sec") == 0, "la pluie a cesse : Sec");
  VERIFIER(nbBasculesTotal == 5 && ecran.lignes[0].find("Total: 1.3 mm") == 0, "le total ne diminue pas");
  avancer(50 * 60000UL);
  VERIFIER(basculesSurLesDernieresMinutes(60) == 0, "plus rien apres une heure");
}
static void test_historiqueSurPlusieursMinutes() {
  reinit();
  bascule(); avancer(60000UL);
  bascule(); bascule(); avancer(60000UL);
  bascule();
  VERIFIER(basculesSurLesDernieresMinutes(1) == 1 && basculesSurLesDernieresMinutes(2) == 3 && basculesSurLesDernieresMinutes(3) == 4, "somme par minute");
}
static void test_remiseAZero() {
  reinit(); for (int i = 0; i < 4; i++) bascule();
  mockEtatBroche[PIN_BOUTON_RAZ] = LOW; avancer(60); mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; avancer(600);
  VERIFIER(nbBasculesTotal == 0 && basculesSurLesDernieresMinutes(60) == 0, "RAZ");
  VERIFIER(ecran.lignes[0].find("Total: 0.0 mm") == 0, "ecran remis a zero");
  VERIFIER(mockSerialSortie.find("remis a zero") != std::string::npos, "serie");
}
static void test_longuePluie() {
  reinit();
  for (int i = 0; i < 400; i++) { bascule(); avancer(1700); }
  VERIFIER(nbBasculesTotal == 400 && PROCHE(pluieEnMm(nbBasculesTotal), 101.86, 0.05), "400 bascules = 101,9 mm");
  VERIFIER(ecran.lignes[0].find("Total: 101.9 mm") == 0 && ecran.nbDebordements == 0, "grand total affiche sans deborder");
}

int main() {
  test_surfaceEtMm(); test_intensite(); test_setup(); test_comptageDesBascules(); test_rebondsDuReed();
  test_aimantImmobile(); test_intensiteEnDirect(); test_fenetreGlissante(); test_historiqueSurPlusieursMinutes();
  test_remiseAZero(); test_longuePluie();
  printf("TP26 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
