// Tests unitaires du TP 38 - Baromètre prévisionniste (BMP280 simulé).
#include "Arduino.h"
#include "Adafruit_BMP280.h"
#include "LiquidCrystal_I2C.h"
#include "../../38-barometre-prevision/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 1000) { mockMillis += 1000; loop(); } }
static void avancerMin(double m) { avancer((unsigned long)(m * 60000)); }
static void pression(double hpa) { mockBmpPressionPa = hpa * 100.0; }
static int brutPourAltitude(double m) { return (int)(((long)(m / 10) * 1024 + 512) / 201); }
static void appuyer() { mockEtatBroche[PIN_BOUTON] = LOW; avancer(1000); mockEtatBroche[PIN_BOUTON] = HIGH; avancer(1000); }
// La pression varie lineairement de "debut" a "fin" en "minutes" minutes.
static void evolution(double debut, double fin, double minutes) {
  for (int m = 0; m < (int)minutes; m++) { pression(debut + (fin - debut) * (m + 1) / minutes); avancerMin(1); }
}

static void reinit(double hpa = 1013.25) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockEtatBroche[PIN_BOUTON] = HIGH; mockEtatBroche[PIN_POTENTIOMETRE] = 0;
  mockMillis = 1000; mockSerialSortie.clear(); mockBmpPresent = true; mockBmpTemperature = 18.0; pression(hpa);
  pressionNiveauMerHpa = PRESSION_NIVEAU_MER_STANDARD_HPA; nbPoints = 0; indexHistorique = 0; sommePression = 0; nbEchantillons = 0;
  tendance = TENDANCE_INCONNUE; tendanceHpa3h = 0; derniereMesureMs = 0; dernierPointMs = 0; dernierChangementMs = 0; pageAffichee = 0;
  boutonPrecedent = HIGH; dernierAppuiMs = 0; altitudeM = 0; pressionHpa = 0;
  ecran.clear(); setup(); avancer(11000);
}

static void test_physique() {
  VERIFIER(PROCHE(pascalsVersHpa(101325), 1013.25, 1e-3), "1 atm = 1013,25 hPa");
  VERIFIER(PROCHE(altitudeMetres(1013.25, 1013.25), 0.0, 0.01), "niveau de la mer : 0 m");
  VERIFIER(PROCHE(altitudeMetres(899.0, 1013.25), 1000.0, 15), "899 hPa ~ 1000 m");
  VERIFIER(PROCHE(altitudeMetres(795.0, 1013.25), 2000.0, 20), "795 hPa ~ 2000 m");
  VERIFIER(PROCHE(altitudeMetres(1005.0, 1013.25), 68.6, 1.0), "1 hPa de moins ~ +8 m");
  VERIFIER(altitudeMetres(850, 1013) > altitudeMetres(900, 1013), "plus on monte, moins il y a de pression");
  VERIFIER(altitudeMetres(0, 1013) == 0.0 && altitudeMetres(900, 0) == 0.0, "cas limites");
  VERIFIER(PROCHE(altitudeMetres(pressionRamenee(950, 500), pressionRamenee(950, 500)), 0.0, 0.01), "coherence");
  VERIFIER(PROCHE(altitudeMetres(950, pressionRamenee(950, 500)), 500.0, 0.5), "calibration : on retrouve l'altitude connue");
  VERIFIER(PROCHE(pressionRamenee(1013.25, 0), 1013.25, 1e-3), "altitude nulle : rien a ramener");
}
static void test_tendance() {
  VERIFIER(PROCHE(tendanceSur3Heures(1010, 1013, 180), -3.0, 1e-4), "-3 hPa en 3 h");
  VERIFIER(PROCHE(tendanceSur3Heures(1011, 1012, 60), -3.0, 1e-4), "-1 hPa en 1 h = -3 hPa / 3 h");
  VERIFIER(tendanceSur3Heures(1010, 1013, 0) == 0.0, "duree nulle");
  VERIFIER(classerTendance(-7) == TENDANCE_CHUTE_RAPIDE && classerTendance(-6) == TENDANCE_CHUTE_RAPIDE, "chute rapide");
  VERIFIER(classerTendance(-1.6) == TENDANCE_BAISSE && classerTendance(-5.9) == TENDANCE_BAISSE, "baisse");
  VERIFIER(classerTendance(-1.5) == TENDANCE_STABLE && classerTendance(0) == TENDANCE_STABLE && classerTendance(1.5) == TENDANCE_STABLE, "stable");
  VERIFIER(classerTendance(1.6) == TENDANCE_HAUSSE && classerTendance(8) == TENDANCE_HAUSSE, "hausse");
}
static void test_prevision() {
  VERIFIER(strcmp(prevision(1015, TENDANCE_INCONNUE), "Patiente 30 min") == 0, "inconnue");
  VERIFIER(strcmp(prevision(1000, TENDANCE_BAISSE), "Pluie probable") == 0 && strcmp(prevision(1018, TENDANCE_BAISSE), "Temps qui change") == 0, "baisse");
  VERIFIER(strcmp(prevision(1000, TENDANCE_HAUSSE), "Embellie") == 0 && strcmp(prevision(1018, TENDANCE_HAUSSE), "Beau temps") == 0, "hausse");
  VERIFIER(strcmp(prevision(1025, TENDANCE_STABLE), "Beau temps") == 0 && strcmp(prevision(1000, TENDANCE_STABLE), "Temps instable") == 0 && strcmp(prevision(1013, TENDANCE_STABLE), "Temps stable") == 0, "stable");
  VERIFIER(strcmp(prevision(1000, TENDANCE_CHUTE_RAPIDE), "Coup de vent?") == 0, "chute rapide");
  for (int t = 0; t <= 4; t++) for (int p = 960; p <= 1040; p += 10) VERIFIER(strlen(prevision(p, t)) <= 16 && strlen(nomTendance(t)) <= 16, "textes <= 16");
}
static void test_potentiometre() {
  VERIFIER(potentiometreVersAltitude(0) == 0.0 && potentiometreVersAltitude(1023) == 2000.0, "0 a 2000 m");
  for (int m = 0; m <= 2000; m += 10) VERIFIER(potentiometreVersAltitude(brutPourAltitude(m)) == (float)m, "chaque dizaine de metres");
  VERIFIER(pressionPlausible(1013) && !pressionPlausible(0) && !pressionPlausible(1500), "plausibilite");
}
static void test_setup() {
  reinit();
  VERIFIER(mockModeBroche[PIN_BOUTON] == INPUT_PULLUP && capteurPresent, "capteur present");
  VERIFIER(PROCHE(pressionHpa, 1013.25, 0.01) && PROCHE(altitudeM, 0.0, 0.1), "pression et altitude");
  bool vu = false; for (int i = 0; i < 12; i++) { avancer(1000); if (ecran.lignes[0].find("1013 hPa 18C") == 0 && ecran.lignes[1].find("Altitude 0m") == 0) vu = true; }
  VERIFIER(vu, "ecran page 1 : pression, temperature, altitude");
  VERIFIER(mockSerialSortie.find("P = 1013.2 hPa") != std::string::npos || mockSerialSortie.find("P = 1013.3 hPa") != std::string::npos, "serie");
}
static void test_capteurAbsent() {
  mockBmpPresent = false; for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0; mockEtatBroche[PIN_BOUTON] = HIGH;
  mockMillis = 1000; mockSerialSortie.clear(); ecran.clear(); setup(); avancer(5000);
  VERIFIER(!capteurPresent && ecran.lignes[0].find("BMP280 absent") == 0 && mockSerialSortie.find("BMP280 introuvable") != std::string::npos, "capteur absent signale");
}
static void test_tendanceInconnueAuDebut() {
  reinit(); avancerMin(20);
  bool vu = false;
  for (int i = 0; i < 20; i++) { avancer(1000); if (ecran.lignes[0].find("Tendance 3h") == 0 && ecran.lignes[1].find("Mesure...") == 0) vu = true; }
  VERIFIER(tendance == TENDANCE_INCONNUE && vu, "moins de 30 min : tendance inconnue");
}
static void test_baissePluie() {
  reinit(1008.0);
  evolution(1008, 1005, 180);                                // -3 hPa en 3 h, pression basse
  VERIFIER(tendance == TENDANCE_BAISSE, "tendance en baisse");
  VERIFIER(PROCHE(tendanceHpa3h, -3.0, 0.5), "~ -3 hPa / 3 h");
  VERIFIER(strcmp(prevision(pressionHpa, tendance), "Pluie probable") == 0, "pluie probable");
  VERIFIER(mockSerialSortie.find("En baisse : Pluie probable") != std::string::npos, "serie");
  bool vuTendance = false, vuPrevision = false;
  for (int i = 0; i < 40; i++) { avancer(1000);
    if (ecran.lignes[0].find("-3.0 hPa/3h") == 0 && ecran.lignes[1].find("En baisse") == 0) vuTendance = true;
    if (ecran.lignes[0].find("Prevision") == 0 && ecran.lignes[1].find("Pluie probable") == 0) vuPrevision = true;
    VERIFIER(ecran.nbDebordements == 0, "pas de debordement"); }
  VERIFIER(vuTendance && vuPrevision, "pages tendance et prevision");
}
static void test_hausseBeauTemps() {
  reinit(1018.0); evolution(1018, 1022, 180);
  VERIFIER(tendance == TENDANCE_HAUSSE && strcmp(prevision(pressionHpa, tendance), "Beau temps") == 0, "hausse : beau temps");
}
static void test_chuteRapide() {
  reinit(1010.0); evolution(1010, 1000, 120);                 // -10 hPa en 2 h = -15 hPa / 3 h
  VERIFIER(tendance == TENDANCE_CHUTE_RAPIDE && strcmp(prevision(pressionHpa, tendance), "Coup de vent?") == 0, "chute rapide");
}
static void test_stable() {
  reinit(1013.0); evolution(1013, 1013.4, 180);
  VERIFIER(tendance == TENDANCE_STABLE, "stable");
}
static void test_fenetreGlissanteDe3h() {
  reinit(1000.0); evolution(1000, 1000, 120);
  evolution(1000, 1020, 60);                                  // forte hausse recente
  evolution(1020, 1020, 240);                                 // puis plateau pendant 4 h : l'historique de 3 h ne voit plus la hausse
  VERIFIER(tendance == TENDANCE_STABLE, "apres 4 h de plateau : stable (l'ancienne hausse est sortie de la fenetre)");
  VERIFIER(nbPoints == NB_POINTS_HISTORIQUE, "historique plein (19 points)");
}
static void test_calibrationAltitude() {
  reinit(950.0);                                              // on est en altitude
  VERIFIER(altitudeM > 400, "sans calibration : altitude ~ 540 m");
  mockEtatBroche[PIN_POTENTIOMETRE] = brutPourAltitude(500); avancer(2000);
  appuyer();
  VERIFIER(PROCHE(altitudeM, 500.0, 2.0), "apres calibration : 500 m");
  VERIFIER(PROCHE(pressionNiveauMerHpa, pressionRamenee(950, 500), 0.2) && pressionNiveauMerHpa > 1000, "P0 recalculee");
  VERIFIER(mockSerialSortie.find("Calibration : altitude connue 500 m") != std::string::npos, "serie");
  pression(940); avancer(11000);
  VERIFIER(altitudeM > 500 + 70 && altitudeM < 500 + 100, "10 hPa de moins : ~ +85 m");
}
static void test_escalier() {
  reinit(1013.25);
  pression(1012.55); avancer(11000);                            // ~ 6 m plus haut
  VERIFIER(altitudeM > 4 && altitudeM < 8, "monter 6 m fait baisser la pression de 0,7 hPa");
}

int main() {
  test_physique(); test_tendance(); test_prevision(); test_potentiometre(); test_setup(); test_capteurAbsent();
  test_tendanceInconnueAuDebut(); test_baissePluie(); test_hausseBeauTemps(); test_chuteRapide(); test_stable();
  test_fenetreGlissanteDe3h(); test_calibrationAltitude(); test_escalier();
  printf("TP38 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
