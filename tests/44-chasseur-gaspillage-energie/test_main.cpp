// Tests unitaires du TP 44 - Chasseur de gaspillage d'énergie (PIR et LDR simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../44-chasseur-gaspillage-energie/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 100) { mockMillis += 100; loop(); } }
static void avancerMin(double m) { avancer((unsigned long)(m * 60000)); }
static void lumiere(bool allumee) { mockEtatBroche[PIN_LUMIERE] = allumee ? 800 : 150; }
static void mouvement() { mockEtatBroche[PIN_PIR] = HIGH; avancer(300); mockEtatBroche[PIN_PIR] = LOW; }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; lumiere(false);
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0;
  lumiereAllumee = false; classeVide = false; gaspillageMinutes = 0; derniereMesureMs = 0; dernierChangementMs = 0; page = 0;
  boutonPrecedent = HIGH; dernierAppuiMs = 0; bipsRestants = 0; bipActif = false; redessiner = true;
  ecran.clear(); setup();
}
static void reinitApresChauffe() { reinit(); avancer(31000); }

static void test_energie() {
  VERIFIER(PROCHE(energieKwh(144, 60), 0.144, 1e-4) && PROCHE(energieKwh(1000, 60), 1.0, 1e-4) && energieKwh(144, 0) == 0.0, "E = P x t");
  VERIFIER(PROCHE(energieKwh(144, 30), 0.072, 1e-4), "30 min a 144 W = 0,072 kWh");
  VERIFIER(PROCHE(coutEuros(1.0, 0.20), 0.20, 1e-5) && PROCHE(coutEuros(0.144, 0.20), 0.0288, 1e-5), "cout");
  VERIFIER(PROCHE(co2Grammes(1.0, 60.0), 60.0, 1e-4) && PROCHE(co2Grammes(0.144, 60.0), 8.64, 1e-3), "CO2");
  VERIFIER(PROCHE(minutesVirtuelles(60000), 1.0, 1e-9) && PROCHE(minutesVirtuelles(150000), 2.5, 1e-9), "minutes (facteur 1)");
  // Une salle laissee allumee toute la nuit (12 h) : 1,7 kWh, 35 centimes, 104 g de CO2
  VERIFIER(PROCHE(energieKwh(144, 720), 1.728, 1e-3) && PROCHE(coutEuros(energieKwh(144, 720), 0.20), 0.3456, 1e-3), "une nuit entiere");
}
static void test_detecteurs() {
  VERIFIER(!lumiereEstAllumee(500, false) && lumiereEstAllumee(560, false), "seuil lumiere");
  VERIFIER(lumiereEstAllumee(500, true) && !lumiereEstAllumee(480, true), "hysteresis : reste allumee jusqu'a 490");
  VERIFIER(!classeEstVide(100000, 0) && classeEstVide(300000, 0) && classeEstVide(400000, 100000), "classe vide apres 5 min sans mouvement");
}
static void test_chauffe() {
  reinit(); avancer(5000);
  VERIFIER(ecran.lignes[0].find("Chauffe du PIR") == 0 && ecran.lignes[1].find("Patiente") == 0, "chauffe du PIR affichee");
  mockEtatBroche[PIN_PIR] = HIGH; avancer(1000); mockEtatBroche[PIN_PIR] = LOW;
  VERIFIER(mockMillis - derniereDetectionMs > 1000 || derniereDetectionMs == 1000, "les detections pendant la chauffe sont ignorees");
  VERIFIER(mockModeBroche[PIN_BOUTON_RAZ] == INPUT_PULLUP && mockModeBroche[PIN_PIR] == INPUT, "modes");
}
static void test_classeOccupee() {
  reinitApresChauffe(); lumiere(true);
  for (int i = 0; i < 10; i++) { mouvement(); avancerMin(2); }        // du mouvement toutes les 2 minutes pendant 20 minutes
  VERIFIER(!classeVide && gaspillageMinutes == 0.0, "classe occupee : aucun gaspillage");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "LED verte");
  VERIFIER(mockNbTone == 0, "pas de bip");
}
static void test_classeVideLumiereEteinte() {
  reinitApresChauffe(); lumiere(false); avancerMin(30);
  VERIFIER(classeVide && !lumiereAllumee && gaspillageMinutes == 0.0, "vide et eteinte : pas de gaspillage");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == HIGH, "LED verte");
}
static void test_gaspillage() {
  reinitApresChauffe(); lumiere(true); mouvement();
  avancerMin(4);
  VERIFIER(!classeVide && gaspillageMinutes == 0.0, "moins de 5 min sans mouvement : la classe n'est pas vide");
  avancerMin(2);
  VERIFIER(classeVide && lumiereAllumee, "classe vide, lumiere allumee");
  VERIFIER(mockSerialSortie.find("Classe vide") != std::string::npos, "message");
  avancerMin(30);
  VERIFIER(PROCHE(gaspillageMinutes, 31, 1.5), "~ 31 minutes de gaspillage");
  VERIFIER(PROCHE(energieKwh(PUISSANCE_LUMIERES_W, gaspillageMinutes), 0.074, 0.005), "~ 0,07 kWh");
}
static void test_ledsEtRappels() {
  reinitApresChauffe(); lumiere(true); mouvement(); avancerMin(5.5);
  int fronts = 0, avant = 0;
  for (int i = 0; i < 100; i++) { avancer(100); int r = mockEtatBroche[PIN_LED_ROUGE]; if (r && !avant) fronts++; avant = r; }
  VERIFIER(fronts >= 8 && mockEtatBroche[PIN_LED_VERTE] == LOW, "LED rouge clignote, verte eteinte");
  mockNbTone = 0; mockSerialSortie.clear();
  avancerMin(10);
  VERIFIER(mockNbTone >= 18 && mockNbTone <= 22, "un rappel de 2 bips par minute : ~ 20 bips en 10 min");
  VERIFIER(mockSerialSortie.find("eteins la lumiere !") != std::string::npos, "message de rappel");
}
static void test_quelquunRevient() {
  reinitApresChauffe(); lumiere(true); mouvement(); avancerMin(10);
  double avant = gaspillageMinutes;
  VERIFIER(avant > 3 && classeVide, "gaspillage en cours");
  mouvement(); avancerMin(1);
  VERIFIER(!classeVide && mockEtatBroche[PIN_LED_ROUGE] == LOW && mockEtatBroche[PIN_LED_VERTE] == HIGH, "quelqu'un revient : plus de gaspillage");
  VERIFIER(gaspillageMinutes >= avant && gaspillageMinutes < avant + 0.5, "le compteur ne diminue pas");
  VERIFIER(mockSerialSortie.find("Quelqu'un est revenu") != std::string::npos, "message");
}
static void test_extinction() {
  reinitApresChauffe(); lumiere(true); mouvement(); avancerMin(10);
  lumiere(false); avancerMin(1);
  double figee = gaspillageMinutes;
  avancerMin(20);
  VERIFIER(PROCHE(gaspillageMinutes, figee, 0.1) && !lumiereAllumee, "lumiere eteinte : le compteur s'arrete");
}
static void test_pages() {
  reinitApresChauffe(); lumiere(true); mouvement(); avancerMin(35);
  bool p0 = false, p1 = false, p2 = false;
  for (int i = 0; i < 100; i++) {
    avancer(100);
    if (ecran.lignes[0].find("Lumiere: allumee") == 0 && ecran.lignes[1].find("Classe: vide") == 0) p0 = true;
    if (ecran.lignes[0].find("Gaspi: ") == 0 && ecran.lignes[1].find("kWh") != std::string::npos) p1 = true;
    if (ecran.lignes[0].find("Cout: 0.0") == 0 && ecran.lignes[1].find("CO2: ") == 0) p2 = true;
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  }
  VERIFIER(p0 && p1 && p2, "les 3 pages defilent");
}
static void test_raz() {
  reinitApresChauffe(); lumiere(true); mouvement(); avancerMin(20);
  VERIFIER(gaspillageMinutes > 10, "des minutes gaspillees");
  mockEtatBroche[PIN_BOUTON_RAZ] = LOW; avancer(300); mockEtatBroche[PIN_BOUTON_RAZ] = HIGH; avancer(300);
  VERIFIER(gaspillageMinutes < 0.5 && mockSerialSortie.find("remis a zero") != std::string::npos, "RAZ");
}

int main() {
  test_energie(); test_detecteurs(); test_chauffe(); test_classeOccupee(); test_classeVideLumiereEteinte(); test_gaspillage();
  test_ledsEtRappels(); test_quelquunRevient(); test_extinction(); test_pages(); test_raz();
  printf("TP44 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
