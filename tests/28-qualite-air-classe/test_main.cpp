// Tests unitaires du TP 28 - Qualité de l'air de la classe (capteur MQ simulé).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../28-qualite-air-classe/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)
#define PROCHE(a, b, tol) (fabs((a) - (b)) <= (tol))

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 20) { mockMillis += 20; loop(); } }
static int brutPourRs(double rsKohms) { return (int)lround(1023.0 * RESISTANCE_CHARGE_KOHMS / (rsKohms + RESISTANCE_CHARGE_KOHMS)); }
static void air(double rsKohms) { mockEtatBroche[PIN_CAPTEUR_GAZ] = brutPourRs(rsKohms); }   // Rs de l'air propre : 24 kohms

static void reinit(int brut = 300) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) { mockEtatBroche[i] = 0; mockFrequenceTone[i] = 0; }
  mockEtatBroche[PIN_BOUTON_CALIBRATION] = HIGH; mockEtatBroche[PIN_CAPTEUR_GAZ] = brut;
  mockMillis = 1000; mockSerialSortie.clear(); mockNbTone = 0;
  boutonPrecedent = HIGH; dernierAppuiMs = 0; derniereMesureMs = 0; dernierAffichageMs = 0;
  indiceConfinement = 0; niveau = NIVEAU_VERT; bipsRestants = 0; bipActif = false;
  ecran.clear(); setup();
}
static void reinitPret() { reinit(300); avancer(21000); }

static void test_calculs() {
  VERIFIER(brutVersResistanceKohms(0) == -1.0 && brutVersResistanceKohms(1023) == 0.0, "bornes");
  VERIFIER(PROCHE(brutVersResistanceKohms(brutPourRs(24)), 24, 0.4), "24 kohms retrouves");
  VERIFIER(calculerRapport(10, 10) == 1.0 && calculerRapport(5, 10) == 0.5 && calculerRapport(5, 0) == 1.0, "rapport");
  VERIFIER(calculerIndice(1.0) == 0.0 && PROCHE(calculerIndice(0.5), 50, 1e-4) && calculerIndice(0.0) == 100.0 && calculerIndice(1.5) == 0.0, "indice");
}
static void test_niveauxEtHysteresis() {
  VERIFIER(calculerNiveau(10, NIVEAU_VERT) == NIVEAU_VERT && calculerNiveau(24.9, NIVEAU_VERT) == NIVEAU_VERT, "vert");
  VERIFIER(calculerNiveau(25, NIVEAU_VERT) == NIVEAU_ORANGE && calculerNiveau(49.9, NIVEAU_VERT) == NIVEAU_ORANGE, "orange");
  VERIFIER(calculerNiveau(50, NIVEAU_VERT) == NIVEAU_ROUGE && calculerNiveau(90, NIVEAU_ORANGE) == NIVEAU_ROUGE, "rouge");
  VERIFIER(calculerNiveau(48, NIVEAU_ROUGE) == NIVEAU_ROUGE && calculerNiveau(45.9, NIVEAU_ROUGE) == NIVEAU_ORANGE, "rouge -> orange avec marge");
  VERIFIER(calculerNiveau(23, NIVEAU_ORANGE) == NIVEAU_ORANGE && calculerNiveau(20.9, NIVEAU_ORANGE) == NIVEAU_VERT, "orange -> vert avec marge");
  VERIFIER(strcmp(nomNiveau(0), "OK") == 0 && strcmp(nomNiveau(2), "MAUVAIS") == 0, "noms");
  VERIFIER(minutesDepuis(0, 125000) == 2 && minutesDepuis(60000, 60000) == 0, "minutes");
}
static void test_chauffe() {
  reinit(); avancer(3000);
  VERIFIER(etat == ETAT_CHAUFFE && ecran.lignes[0].find("Chauffe capteur") == 0 && ecran.lignes[1].find("Patiente") == 0, "chauffe affichee");
  bool allumee = false, eteinte = false;
  for (int i = 0; i < 100; i++) { avancer(20); if (mockEtatBroche[PIN_LED_VERTE]) allumee = true; else eteinte = true; }
  VERIFIER(allumee && eteinte, "la LED verte clignote pendant la chauffe");
}
static void test_pret() {
  reinitPret();
  VERIFIER(etat == ETAT_MESURE && PROCHE(resistanceAirR0, brutVersResistanceKohms(300), 0.3), "R0 = air propre");
  avancer(1000);
  VERIFIER(niveau == NIVEAU_VERT && mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ORANGE] == LOW && mockEtatBroche[PIN_LED_ROUGE] == LOW, "feu vert");
  VERIFIER(ecran.lignes[0].find("Air   0% OK") == 0 && ecran.lignes[1].find("Aere il y a 0m") == 0, "ecran vert");
}
static void test_feuTricolore() {
  reinitPret();
  air(16); avancer(1500);                                      // rapport 0,67 : indice 33 %
  VERIFIER(niveau == NIVEAU_ORANGE && mockEtatBroche[PIN_LED_ORANGE] == HIGH && mockEtatBroche[PIN_LED_VERTE] == LOW, "feu orange");
  VERIFIER(ecran.lignes[0].find("MOYEN") != std::string::npos, "ecran orange");
  mockNbTone = 0; air(8); avancer(1500);                       // indice ~67 %
  VERIFIER(niveau == NIVEAU_ROUGE && mockEtatBroche[PIN_LED_ROUGE] == HIGH && mockEtatBroche[PIN_LED_ORANGE] == LOW, "feu rouge");
  VERIFIER(ecran.lignes[1].find("OUVRE LA FENETRE") == 0, "ecran : OUVRE LA FENETRE");
  VERIFIER(mockSerialSortie.find("AIR MAUVAIS") != std::string::npos, "message");
  VERIFIER(mockNbTone == 2, "2 bips exactement (pas de bip en boucle)");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_bipsUneSeuleFois() {
  reinitPret(); air(8); avancer(1500);
  int n = mockNbTone; avancer(30000);
  VERIFIER(mockNbTone == n, "pas de nouveaux bips tant que le feu reste rouge");
}
static void test_aerationEtRetourAuVert() {
  reinitPret(); air(8); avancer(2000);
  VERIFIER(niveau == NIVEAU_ROUGE, "rouge");
  air(24); avancer(2000);                                      // fenetre ouverte : air propre
  VERIFIER(niveau == NIVEAU_VERT && mockEtatBroche[PIN_LED_VERTE] == HIGH, "retour au vert");
  VERIFIER(mockSerialSortie.find("Merci d'avoir aere") != std::string::npos, "message de remerciement");
}
static void test_minutesDepuisLaDerniereAeration() {
  reinitPret(); air(14); avancer(10 * 60000UL + 30000UL);     // orange pendant 10 min 30 s
  VERIFIER(niveau == NIVEAU_ORANGE, "orange");
  VERIFIER(ecran.lignes[1].find("Aere il y a 10m") == 0, "10 minutes depuis la derniere aeration");
  avancer(55 * 60000UL);
  VERIFIER(ecran.lignes[1].find("Aere maintenant!") == 0, "apres 1 h sans aeration : aere maintenant");
}
static void test_aucunHystSurLeFeu() {
  reinitPret();
  int changements = 0, precedent = niveau;
  for (int i = 0; i < 100; i++) {
    air(i % 2 ? 17.4 : 17.8);                                  // indice qui oscille autour de 27 %
    avancer(400);
    if (niveau != precedent) { changements++; precedent = niveau; }
  }
  VERIFIER(changements <= 1, "le feu ne clignote pas quand l'indice hesite autour du seuil");
}
static void test_recalibrationParBouton() {
  reinitPret(); air(14); avancer(1500);
  mockEtatBroche[PIN_BOUTON_CALIBRATION] = LOW; avancer(60); mockEtatBroche[PIN_BOUTON_CALIBRATION] = HIGH; avancer(100);
  VERIFIER(etat == ETAT_CHAUFFE, "bouton : nouvelle chauffe");
  avancer(21000);
  VERIFIER(etat == ETAT_MESURE && PROCHE(resistanceAirR0, 14, 0.4), "nouveau zero");
}
static void test_capteurAbsent() {
  reinit(0); avancer(2000);
  VERIFIER(etat == ETAT_ERREUR && ecran.lignes[0].find("ERREUR") == 0 && mockSerialSortie.find("ERREUR") != std::string::npos, "erreur affichee");
  mockEtatBroche[PIN_CAPTEUR_GAZ] = 300; avancer(500);
  VERIFIER(etat == ETAT_CHAUFFE, "le capteur revient : on recommence");
}

int main() {
  test_calculs(); test_niveauxEtHysteresis(); test_chauffe(); test_pret(); test_feuTricolore(); test_bipsUneSeuleFois();
  test_aerationEtRetourAuVert(); test_minutesDepuisLaDerniereAeration(); test_aucunHystSurLeFeu();
  test_recalibrationParBouton(); test_capteurAbsent();
  printf("TP28 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
