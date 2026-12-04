// Tests unitaires du TP 35 - Calorimètre (sonde DS18B20 simulée).
#include "Arduino.h"
#include "OneWire.h"
#include "DallasTemperature.h"
#include "LiquidCrystal_I2C.h"
#include "../../35-calorimetre-chaleur-massique/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 50) { mockMillis += 50; loop(); } }
static void temp(float t) { mockDsTemperature = t; avancer(2500); }
static void valider() { mockEtatBroche[PIN_BOUTON] = LOW; avancer(100); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(400); }
// Température d'équilibre théorique d'un mélange eau + métal.
static double equilibre(double tEau, double tMetal, double cMetalJkgC) {
  double cEau = 4180.0, mEau = MASSE_EAU_G / 1000.0, mMetal = MASSE_METAL_G / 1000.0;
  return (mEau * cEau * tEau + mMetal * cMetalJkgC * tMetal) / (mEau * cEau + mMetal * cMetalJkgC);
}

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH; mockMillis = 1000; mockSerialSortie.clear();
  mockDsTemperature = 20.0; mockDsNbSondes = 1;
  etape = ETAPE_EAU_FROIDE; temperatureConnue = false; conversionEnCours = false; derniereMesureMs = 0; resultatValide = false;
  tempMax = -100; chaleurMassique = 0; boutonPrecedent = HIGH; dernierAppuiMs = 0; sondePresente = true; redessiner = true;
  ecran.clear(); setup(); avancer(2000);
}
// Déroule toute l'expérience avec un métal de chaleur massique donnée.
static void experience(double tEau, double tMetal, double cMetal) {
  reinit();
  temp(tEau); valider();                                // étape 1
  temp(tMetal); valider();                              // étape 2
  double teq = equilibre(tEau, tMetal, cMetal);
  temp(tEau + 1.0); temp((tEau + teq) / 2); temp(teq);  // l'eau chauffe
  temp(teq - 0.1); temp(teq - 0.2);                     // puis refroidit très légèrement (pertes)
  valider();                                            // étape 3
}

static void test_calculs() {
  VERIFIER(PROCHE(energieJoules(200, 4.18, 10), 8360, 0.1), "200 g d'eau + 10 C = 8 360 J");
  VERIFIER(energieJoules(100, 4.18, 0) == 0.0, "pas de variation, pas d'energie");
  VERIFIER(PROCHE(chaleurMassiqueMetal(20, 90, equilibre(20, 90, 897), 200, 50), 897, 5), "aluminium retrouve");
  VERIFIER(PROCHE(chaleurMassiqueMetal(20, 90, equilibre(20, 90, 385), 200, 50), 385, 5), "cuivre retrouve");
  VERIFIER(PROCHE(chaleurMassiqueMetal(20, 90, equilibre(20, 90, 129), 200, 50), 129, 5), "plomb retrouve");
  VERIFIER(chaleurMassiqueMetal(20, 90, 20.1, 200, 50) == -1.0, "l'eau n'a pas chauffe : -1");
  VERIFIER(chaleurMassiqueMetal(20, 24, 22, 200, 50) == -1.0, "metal pas assez chaud : -1");
  VERIFIER(metalLePlusProche(900) == 0 && metalLePlusProche(430) == 1 && metalLePlusProche(380) == 2 && metalLePlusProche(240) == 3 && metalLePlusProche(100) == 4, "metal le plus proche");
  VERIFIER(temperatureValable(20) && !temperatureValable(-127) && !temperatureValable(130), "temperature valable");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP, "bouton");
  VERIFIER(ecran.lignes[0].find("1)Eau froide [OK]") == 0 || ecran.lignes[0].find("1)Eau froide [OK") == 0, "etape 1");
  VERIFIER(ecran.lignes[1].find("T=20.0 C") == 0, "temperature en direct");
}
static void test_etapesEnDirect() {
  reinit(); temp(19.4); valider();
  VERIFIER(etape == ETAPE_METAL_CHAUD && PROCHE(tempEauFroide, 19.4, 0.01), "etape 2 : eau froide notee");
  VERIFIER(ecran.lignes[0].find("2)Metal chaud") == 0, "ecran etape 2");
  temp(88.5); valider();
  VERIFIER(etape == ETAPE_EQUILIBRE && PROCHE(tempMetalChaud, 88.5, 0.01), "etape 3 : metal chaud note");
  temp(22.0); temp(23.4); temp(23.1);
  VERIFIER(PROCHE(tempMax, 23.4, 0.01), "le maximum est suivi");
  VERIFIER(ecran.lignes[1].find("23.1  max 23.4") == 0 && ecran.nbDebordements == 0, "ecran equilibre : T et max");
}
static void test_aluminium() {
  experience(20.0, 90.0, 897);
  VERIFIER(etape == ETAPE_RESULTAT && resultatValide, "resultat");
  VERIFIER(PROCHE(chaleurMassique, 897, 60), "c ~ 897 J/kg/C (a quelques % pres malgre les pertes)");
  VERIFIER(ecran.lignes[0].find("c=") == 0 && ecran.lignes[1].find("~ Aluminium") == 0, "ecran : Aluminium");
  VERIFIER(mockSerialSortie.find("ressemble a : Aluminium") != std::string::npos && mockSerialSortie.find("Q = m x c x dT") != std::string::npos, "serie");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_autresMetaux() {
  struct Cas { double c; int attendu; };
  Cas cas[] = {{450, 1}, {385, 2}, {228, 3}, {129, 4}};
  for (auto& k : cas) {
    experience(21.0, 95.0, k.c);
    printf("[dbg] c attendu %.0f -> %.1f valide=%d\n", k.c, chaleurMassique, resultatValide);
    VERIFIER(resultatValide && metalLePlusProche(chaleurMassique) == k.attendu, "bon metal identifie");
  }
}
static void test_mesureInvalide() {
  reinit(); temp(20); valider(); temp(80); valider();
  temp(20.1); valider();                                 // l'eau n'a quasiment pas chauffe
  VERIFIER(etape == ETAPE_RESULTAT && !resultatValide && ecran.lignes[0].find("Mesure invalide") == 0, "mesure invalide");
  VERIFIER(mockSerialSortie.find("Mesures insuffisantes") != std::string::npos, "message");
  valider();
  VERIFIER(etape == ETAPE_EAU_FROIDE, "un appui recommence");
}
static void test_sondeAbsente() {
  reinit(); mockDsTemperature = DEVICE_DISCONNECTED_C; avancer(3000);
  VERIFIER(!sondePresente && ecran.lignes[0].find("Sonde absente") == 0, "sonde absente");
  valider();
  VERIFIER(etape == ETAPE_EAU_FROIDE, "le bouton ne valide rien sans sonde");
  mockDsTemperature = 20; avancer(3000);
  VERIFIER(sondePresente, "la sonde revient");
}
static void test_boutonMaintenu() {
  reinit(); temp(20);
  mockEtatBroche[PIN_BOUTON] = LOW; avancer(5000);
  VERIFIER(etape == ETAPE_METAL_CHAUD, "bouton maintenu : une seule etape");
}

int main() {
  test_calculs(); test_setup(); test_etapesEnDirect(); test_aluminium(); test_autresMetaux();
  test_mesureInvalide(); test_sondeAbsente(); test_boutonMaintenu();
  printf("TP35 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
