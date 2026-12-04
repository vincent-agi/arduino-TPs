// Tests unitaires du TP 32 - Albédo (2 sondes DS18B20 simulées).
#include "Arduino.h"
#include "OneWire.h"
#include "DallasTemperature.h"
#include "LiquidCrystal_I2C.h"
#include "../../32-albedo-noir-blanc/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 50) { mockMillis += 50; loop(); } }
static void avancerMin(double m) { avancer((unsigned long)(m * 60000)); }
static void appuyer(int pin) { mockEtatBroche[pin] = LOW; avancer(100); mockEtatBroche[pin] = HIGH; avancer(400); }

static void reinit(float tNoir = 20.0, float tBlanc = 20.0) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear();
  mockDsTemperature = tNoir; mockDsTemperature2 = tBlanc; mockDsNbSondes = 2; mockDsNbRequetes = 0;
  indexNoir = 0; indexBlanc = 1; conversionEnCours = false; derniereMesureMs = 0; dernierChangementMs = 0; ecranAffiche = 0;
  boutonRecPrecedent = HIGH; boutonInvPrecedent = HIGH; dernierAppuiMs = 0;
  ecran.clear(); setup(); avancer(6500);
}

static void test_calculs() {
  VERIFIER(PROCHE(monteeDeTemperature(31.5, 22.0), 9.5, 1e-4), "montee");
  VERIFIER(PROCHE(albedoEstimePourcent(10.0, 3.0), 70.0, 1e-4), "noir +10, blanc +3 : albedo 70 %");
  VERIFIER(PROCHE(albedoEstimePourcent(10.0, 10.0), 0.0, 1e-4), "meme montee : albedo 0 %");
  VERIFIER(PROCHE(albedoEstimePourcent(10.0, 0.0), 100.0, 1e-4), "blanc ne chauffe pas : 100 %");
  VERIFIER(albedoEstimePourcent(10.0, 12.0) == 0.0, "blanc plus chaud : plafonne a 0 %");
  VERIFIER(albedoEstimePourcent(10.0, -2.0) == 100.0, "plafonne a 100 %");
  VERIFIER(albedoEstimePourcent(1.5, 0.5) == -1.0, "noir pas assez chaud : -1");
  VERIFIER(strcmp(surfaceSimilaire(85), "Neige fraiche") == 0 && strcmp(surfaceSimilaire(60), "Nuage, papier") == 0, "surfaces 1");
  VERIFIER(strcmp(surfaceSimilaire(35), "Sable, beton") == 0 && strcmp(surfaceSimilaire(20), "Herbe, foret") == 0 && strcmp(surfaceSimilaire(5), "Asphalte, ocean") == 0 && strcmp(surfaceSimilaire(-1), "?") == 0, "surfaces 2");
  VERIFIER(temperatureValable(25) && !temperatureValable(-127) && !temperatureValable(130), "temperature valable");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON_RECOMMENCER] == INPUT_PULLUP && mockModeBroche[PIN_BOUTON_INTERVERTIR] == INPUT_PULLUP, "boutons");
  VERIFIER(sondesPresentes && mesureDisponible, "2 sondes trouvees, mesure disponible");
  VERIFIER(PROCHE(departNoir, 20.0, 1e-4) && PROCHE(departBlanc, 20.0, 1e-4), "temperatures de depart notees");
  VERIFIER(ecran.lignes[0].find("N:20.0  B:20.0") == 0, "ecran : temperatures");
  VERIFIER(ecran.lignes[1].find("Albedo ? attends") == 0, "ecran : pas encore d'albedo");
}
static void test_experienceAuSoleil() {
  reinit();
  // Une heure au soleil : le noir monte de 12 C, le blanc de 3,6 C -> albedo du blanc : 70 %
  for (int i = 0; i < 12; i++) { mockDsTemperature = 20.0 + (i + 1) * 1.0; mockDsTemperature2 = 20.0 + (i + 1) * 0.3; avancerMin(5); }
  VERIFIER(PROCHE(temperatureNoir, 32.0, 0.01) && PROCHE(temperatureBlanc, 23.6, 0.01), "temperatures finales");
  float albedo = albedoEstimePourcent(monteeDeTemperature(temperatureNoir, departNoir), monteeDeTemperature(temperatureBlanc, departBlanc));
  VERIFIER(PROCHE(albedo, 70.0, 1.0), "albedo ~ 70 %");
  avancer(2000);
  bool vuAlbedo = false, vuMontee = false;
  for (int i = 0; i < 160; i++) {
    avancer(50);
    if (ecran.lignes[1].find("Albedo ~70 %") == 0) vuAlbedo = true;
    if (ecran.lignes[0].find("Noir  +12.0 C") == 0 && ecran.lignes[1].find("Blanc +3.6 C") == 0) vuMontee = true;
  }
  VERIFIER(vuAlbedo, "ecran : Albedo ~70 %");
  VERIFIER(vuMontee, "ecran alterne : Noir +12.0 C / Blanc +3.6 C");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
  VERIFIER(mockSerialSortie.find("albedo ~ 70 % (ressemble a : Nuage, papier)") != std::string::npos, "serie : surface similaire");
}
static void test_cadence() {
  reinit(); mockDsNbRequetes = 0; avancer(60000);
  VERIFIER(mockDsNbRequetes >= 11 && mockDsNbRequetes <= 13, "une mesure toutes les 5 s");
}
static void test_intervertir() {
  reinit(); mockDsTemperature = 31.0; mockDsTemperature2 = 22.0; avancer(10000);
  VERIFIER(PROCHE(temperatureNoir, 31.0, 0.01), "la sonde 0 est le noir au depart");
  appuyer(PIN_BOUTON_INTERVERTIR);
  avancer(7000);
  VERIFIER(indexNoir == 1 && indexBlanc == 0, "sondes inversees");
  VERIFIER(PROCHE(temperatureNoir, 22.0, 0.01) && PROCHE(temperatureBlanc, 31.0, 0.01), "le noir lit maintenant la sonde 1");
  VERIFIER(mockSerialSortie.find("inversees") != std::string::npos, "message");
}
static void test_recommencer() {
  reinit(); mockDsTemperature = 28.0; mockDsTemperature2 = 24.0; avancer(10000);
  appuyer(PIN_BOUTON_RECOMMENCER);
  avancer(7000);
  VERIFIER(PROCHE(departNoir, 28.0, 0.01) && PROCHE(departBlanc, 24.0, 0.01), "nouveaux departs");
  VERIFIER(ecran.lignes[1].find("Albedo ? attends") == 0 || ecran.lignes[0].find("Noir  +0.0 C") == 0, "retour a zero");
}
static void test_sondeAbsente() {
  mockDsNbSondes = 1; mockDsTemperature = 20; mockDsTemperature2 = DEVICE_DISCONNECTED_C;
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear(); conversionEnCours = false; derniereMesureMs = 0; ecran.clear();
  setup(); avancer(7000);
  VERIFIER(!sondesPresentes && ecran.lignes[0].find("2 sondes requis") == 0, "une seule sonde : message");
  VERIFIER(mockSerialSortie.find("Il faut 2 sondes") != std::string::npos, "serie");
  mockDsNbSondes = 2; mockDsTemperature2 = 21.0; avancer(10000);
  VERIFIER(sondesPresentes && mesureDisponible, "la 2e sonde revient : on reprend");
}
static void test_negatifs() {
  reinit(-3.5, -4.2); avancer(5000);
  VERIFIER(ecran.lignes[0].find("N:-3.5  B:-4.2") == 0 || ecran.lignes[0].find("N:-3.5  B:-4.2") != std::string::npos, "temperatures negatives affichees");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}

int main() {
  test_calculs(); test_setup(); test_experienceAuSoleil(); test_cadence(); test_intervertir(); test_recommencer();
  test_sondeAbsente(); test_negatifs();
  printf("TP32 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
