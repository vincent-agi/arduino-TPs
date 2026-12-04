// Tests unitaires du TP 19 - Tournesol robotique (2 LDR et servomoteur simulés).
#include "Arduino.h"
#include "Servo.h"
#include "../../19-tournesol-robotique/src/main.ino"
#include <cstdio>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
static void lumiere(int gauche, int droite) { mockEtatBroche[PIN_LDR_GAUCHE] = gauche; mockEtatBroche[PIN_LDR_DROITE] = droite; }

static void reinit() {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockMillis = 1000; mockSerialSortie.clear();
  nuit = false; dernierMouvementMs = 0; debutNuitMs = 0; angleActuel = ANGLE_CENTRE;
  servoFleur.angle = -1;
  lumiere(500, 500);
  setup();
}

static void test_ecart() {
  VERIFIER(ecartLumiere(300, 500) == 200, "droite plus lumineuse : positif");
  VERIFIER(ecartLumiere(500, 300) == -200, "gauche plus lumineuse : negatif");
  VERIFIER(ecartLumiere(400, 400) == 0, "egal");
}
static void test_pas() {
  VERIFIER(calculerPas(0) == 0 && calculerPas(29) == 0 && calculerPas(-29) == 0, "zone morte");
  VERIFIER(calculerPas(30) == 1 && calculerPas(-30) == -1, "au moins 1 degre hors zone morte");
  VERIFIER(calculerPas(60) == 2 && calculerPas(-60) == -2, "proportionnel");
  VERIFIER(calculerPas(75) == 3 && calculerPas(1000) == 3 && calculerPas(-1000) == -3, "plafonne a 3 degres");
  for (int e = 30; e < 400; e += 10) VERIFIER(calculerPas(e) >= calculerPas(e - 10), "croissant");
}
static void test_nouvelAngle() {
  VERIFIER(nouvelAngle(90, 3) == 93 && nouvelAngle(90, -3) == 87, "deplacement");
  VERIFIER(nouvelAngle(ANGLE_MAX, 3) == ANGLE_MAX, "butee haute");
  VERIFIER(nouvelAngle(ANGLE_MIN, -3) == ANGLE_MIN, "butee basse");
  VERIFIER(nouvelAngle(169, 3) == ANGLE_MAX, "ne depasse pas 170");
}
static void test_nuit() {
  VERIFIER(faitNuit(50, 80) && !faitNuit(50, 300) && !faitNuit(300, 50) && !faitNuit(500, 500), "nuit");
}
static void test_setup() {
  reinit();
  VERIFIER(servoFleur.attache && servoFleur.broche == PIN_SERVO, "servo attache");
  VERIFIER(servoFleur.angle == ANGLE_CENTRE, "fleur au centre");
}
static void test_immobileSiEclairageEgal() {
  reinit(); lumiere(500, 520); avancer(3000);
  VERIFIER(servoFleur.angle == ANGLE_CENTRE, "reste immobile (zone morte)");
}
static void test_suitLaLumiereADroite() {
  reinit(); lumiere(300, 600); avancer(500);
  VERIFIER(servoFleur.angle > ANGLE_CENTRE, "tourne vers la droite");
  avancer(5000);
  VERIFIER(servoFleur.angle == ANGLE_MAX, "va jusqu'a la butee si la lumiere reste a droite");
}
static void test_suitLaLumiereAGauche() {
  reinit(); lumiere(600, 300); avancer(5000);
  VERIFIER(servoFleur.angle == ANGLE_MIN, "va jusqu'a la butee gauche");
}
static void test_sArreteQuandEquilibre() {
  reinit(); lumiere(300, 600); avancer(1000);
  int angle = servoFleur.angle;
  lumiere(500, 500); avancer(2000);
  VERIFIER(servoFleur.angle == angle, "s'arrete quand l'eclairage est egal");
}
static void test_mouvementDoux() {
  reinit(); lumiere(100, 900);
  int precedent = servoFleur.angle, maxPas = 0;
  for (int i = 0; i < 100; i++) { avancer(40); int pas = servoFleur.angle - precedent; if (pas > maxPas) maxPas = pas; precedent = servoFleur.angle; }
  VERIFIER(maxPas <= PAS_MAX_DEGRES, "jamais plus de 3 degres par mouvement");
}
static void test_boucleFermee() {
  // Simulation : la lumiere vient d'une lampe a l'angle 150 ; plus la fleur est tournee vers elle, plus l'ecart diminue.
  reinit();
  int cible = 150;
  for (int i = 0; i < 400; i++) {
    int ecartAngle = cible - servoFleur.angle;            // > 0 : la lampe est a droite de la fleur
    int g = 500 - ecartAngle * 4, d = 500 + ecartAngle * 4;
    lumiere(g < 0 ? 0 : g, d > 1023 ? 1023 : d);
    avancer(40);
  }
  VERIFIER(servoFleur.angle >= cible - 8 && servoFleur.angle <= cible + 8, "la fleur converge vers la lampe (±8 degres)");
}
static void test_nuitRetourEst() {
  reinit(); lumiere(500, 700); avancer(3000);
  int apresSoleil = servoFleur.angle;
  VERIFIER(apresSoleil > ANGLE_CENTRE, "avait tourne vers la droite");
  lumiere(40, 40); avancer(4000);
  VERIFIER(nuit && servoFleur.angle == apresSoleil, "nuit : il attend d'abord");
  VERIFIER(mockSerialSortie.find("Il fait nuit") != std::string::npos, "message nuit");
  avancer(15000);
  VERIFIER(servoFleur.angle == ANGLE_EST, "retourne vers l'est pendant la nuit");
  lumiere(500, 500); avancer(200);
  VERIFIER(!nuit && mockSerialSortie.find("jour se leve") != std::string::npos, "le jour se leve");
}
static void test_nuitDepuisLeCote_Gauche() {
  reinit(); lumiere(700, 500); avancer(1000);   // la gauche est plus lumineuse : angle < 90 mais >= ANGLE_EST ?
  lumiere(40, 40); avancer(30000);
  VERIFIER(servoFleur.angle == ANGLE_EST, "vers l'est aussi depuis l'autre cote");
}

int main() {
  test_ecart(); test_pas(); test_nouvelAngle(); test_nuit(); test_setup(); test_immobileSiEclairageEgal();
  test_suitLaLumiereADroite(); test_suitLaLumiereAGauche(); test_sArreteQuandEquilibre(); test_mouvementDoux();
  test_boucleFermee(); test_nuitRetourEst(); test_nuitDepuisLeCote_Gauche();
  printf("TP19 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
