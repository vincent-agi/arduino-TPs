// Tests unitaires du TP 36 - Sel de déneigement (2 sondes simulées, refroidissement en direct).
#include "Arduino.h"
#include "OneWire.h"
#include "DallasTemperature.h"
#include "LiquidCrystal_I2C.h"
#include "../../36-sel-deneigement-cryoscopie/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 100) { mockMillis += 100; loop(); } }
static int brutPourSel(double g) { return (int)(((long)g * 1024 + 512) / 31); }

static void reinit(double selGrammes = 10) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH; mockEtatBroche[PIN_POTENTIOMETRE] = brutPourSel(selGrammes);
  mockMillis = 1000; mockSerialSortie.clear(); mockDsNbSondes = 2; mockDsTemperature = 8.0; mockDsTemperature2 = 8.0;
  conversionEnCours = false; derniereMesureMs = 0; dernierChangementMs = 0; ecranAffiche = 0; boutonPrecedent = HIGH; dernierAppuiMs = 0;
  ecran.clear(); setup(); avancer(6000);
}
// Congélateur : les deux gobelets refroidissent (de 8 °C), restent sur un palier pendant la congélation, puis continuent de descendre.
// L'eau douce gèle à 0 °C, l'eau salée au point théorique.
static void congelateur(double palierDouce, double palierSalee, double dureeRefroidissementMin, double dureePalierMin, double dureeApresMin) {
  for (double minute = 0; minute < dureeRefroidissementMin + dureePalierMin + dureeApresMin; minute += 1.0 / 12) {   // un pas = 5 s
    double d, s;
    if (minute < dureeRefroidissementMin) {
      double f = minute / dureeRefroidissementMin;
      d = 8.0 + (palierDouce - 8.0) * f; s = 8.0 + (palierSalee - 8.0) * f;
    } else if (minute < dureeRefroidissementMin + dureePalierMin) {
      d = palierDouce; s = palierSalee;
    } else {
      double m = minute - dureeRefroidissementMin - dureePalierMin;
      d = palierDouce - 0.3 * m; s = palierSalee - 0.3 * m;
    }
    mockDsTemperature = d; mockDsTemperature2 = s;
    avancer(5000);
  }
}

static void test_cryoscopie() {
  VERIFIER(PROCHE(molalite(10, 100), 1.711, 0.001), "10 g de sel dans 100 g d'eau = 1,71 mol/kg");
  VERIFIER(molalite(0, 100) == 0.0 && molalite(5, 0) == 0.0, "cas limites");
  VERIFIER(PROCHE(abaissementCongelation(10), 6.366, 0.01), "10 g / 100 mL : -6,4 C");
  VERIFIER(PROCHE(abaissementCongelation(20), 12.73, 0.02), "20 g : -12,7 C");
  VERIFIER(PROCHE(abaissementCongelation(20), 2 * abaissementCongelation(10), 1e-3), "proportionnel a la masse de sel");
  VERIFIER(PROCHE(pointCongelationTheorique(10), -6.37, 0.02) && pointCongelationTheorique(0) == 0.0, "points theoriques");
  VERIFIER(pointCongelationTheorique(40) == TEMPERATURE_EUTECTIQUE_C && PROCHE(pointCongelationTheorique(30), -19.1, 0.05), "plafonne a -21,1 C (eutectique) au-dela de 33 g");
  VERIFIER(PROCHE(abaissementCongelation(3.5), 2.23, 0.02), "35 g/L (eau de mer) : ~ -2,2 C");
}
static void test_potentiometre() {
  VERIFIER(potentiometreVersSelG(0) == 0.0 && potentiometreVersSelG(1023) == 30.0, "0 a 30 g");
  for (int g = 0; g <= 30; g++) VERIFIER(potentiometreVersSelG(brutPourSel(g)) == g, "chaque gramme est reglable");
}
static void test_palier() {
  float stable[24], descend[24], chute[24];
  for (int i = 0; i < 24; i++) { stable[i] = -6.4 + (i % 2 ? 0.05 : -0.05); descend[i] = 5.0 - 0.3 * i; chute[i] = -6.0 - 0.1 * i; }
  VERIFIER(PROCHE(amplitude(stable, 24), 0.1, 1e-4) && PROCHE(moyenne(stable, 24), -6.4, 0.01), "amplitude et moyenne");
  VERIFIER(palierDetecte(stable, 24), "palier a -6,4 C detecte");
  VERIFIER(!palierDetecte(descend, 24), "refroidissement rapide : pas de palier");
  VERIFIER(!palierDetecte(chute, 24), "descente lente de 2,3 C en 2 min : pas de palier");
  VERIFIER(!palierDetecte(stable, 12), "pas assez de mesures");
  float tiede[24]; for (int i = 0; i < 24; i++) tiede[i] = 20.0;
  VERIFIER(!palierDetecte(tiede, 24), "temperature stable a 20 C : ce n'est pas la congelation");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP && sondesPresentes, "setup");
  VERIFIER(PROCHE(selG, 10, 0.01), "10 g de sel lus sur le potentiometre");
  bool vu = false; for (int i = 0; i < 100; i++) { avancer(100); if (ecran.lignes[0].find("D:8.0  S:8.0") == 0) vu = true; }
  VERIFIER(vu, "ecran : temperatures");
}
static void test_experienceComplete() {
  reinit(10);
  congelateur(0.0, pointCongelationTheorique(10), 30, 20, 5);
  VERIFIER(gelee[DOUCE] && gelee[SALEE], "les 2 gobelets ont gele");
  VERIFIER(PROCHE(pointCongelation[DOUCE], 0.0, 0.3), "eau douce : palier a 0 C");
  VERIFIER(PROCHE(pointCongelation[SALEE], -6.37, 0.3), "eau salee : palier a -6,4 C");
  VERIFIER(mockSerialSortie.find("L'eau DOUCE gele a") != std::string::npos && mockSerialSortie.find("L'eau SALEE gele a -6") != std::string::npos, "serie : paliers");
  VERIFIER(mockSerialSortie.find("abaisse le point de congelation de 6.") != std::string::npos && mockSerialSortie.find("theorie : 6.4") != std::string::npos, "serie : comparaison avec la theorie");
}
static void test_pasDeFauxPalier() {
  reinit(10);
  // refroidissement regulier sans palier : ne doit rien detecter
  for (int i = 0; i < 300; i++) { mockDsTemperature = 8.0 - i * 0.06; mockDsTemperature2 = 8.0 - i * 0.12; avancer(5000); }
  VERIFIER(!gelee[DOUCE] && !gelee[SALEE], "pas de palier : pas de congelation annoncee");
}
static void test_ecrans() {
  reinit(15); mockDsTemperature = -2.5; mockDsTemperature2 = -9.0;
  bool vuTemp = false, vuTheorie = false, vuMesure = false;
  for (int i = 0; i < 300; i++) {
    avancer(100);
    if (ecran.lignes[0].find("D:-2.5  S:-9.0") == 0) vuTemp = true;
    if (ecran.lignes[0].find("Sel: 15g/100mL") == 0 && ecran.lignes[1].find("Theorie -9.5C") == 0) vuTheorie = true;
    if (ecran.lignes[0].find("Mesure D: ...") == 0 && ecran.lignes[1].find("Mesure S: ...") == 0) vuMesure = true;
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  }
  VERIFIER(vuTemp && vuTheorie && vuMesure, "les 3 pages defilent");
}
static void test_recommencer() {
  reinit(10); congelateur(0.0, -6.4, 20, 15, 1);
  VERIFIER(gelee[DOUCE], "gele");
  mockEtatBroche[PIN_BOUTON] = LOW; avancer(300); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(500);
  VERIFIER(!gelee[DOUCE] && !gelee[SALEE] && nbMesures[DOUCE] == 0, "bouton : tout recommence");
}
static void test_sondeAbsente() {
  reinit(); mockDsNbSondes = 1; mockDsTemperature2 = DEVICE_DISCONNECTED_C; avancer(8000);
  VERIFIER(!sondesPresentes && ecran.lignes[0].find("2 sondes requis") == 0, "sonde absente");
}

int main() {
  test_cryoscopie(); test_potentiometre(); test_palier(); test_setup(); test_experienceComplete();
  test_pasDeFauxPalier(); test_ecrans(); test_recommencer(); test_sondeAbsente();
  printf("TP36 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
