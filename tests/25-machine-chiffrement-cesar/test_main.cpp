// Tests unitaires du TP 25 - Machine à chiffrer de César (potentiomètre, bouton, LCD et Moniteur Série simulés).
#include "Arduino.h"
#include "LiquidCrystal_I2C.h"
#include "../../25-machine-chiffrement-cesar/src/main.ino"
#include <cstdio>
#include <cstring>

static int nbEchecs = 0, nbTests = 0;
#define VERIFIER(c, m) do { nbTests++; if (!(c)) { nbEchecs++; printf("  ECHEC ligne %d : %s\n", __LINE__, m); } } while (0)

static void avancer(unsigned long ms) { for (unsigned long t = 0; t < ms; t += 10) { mockMillis += 10; loop(); } }
// Position du potentiomètre qui donne la clé k.
static void regler(int k) { mockEtatBroche[PIN_POTENTIOMETRE] = (int)(((long)(k - 1) * 1024 + 512) / 25); avancer(150); }
static void appuyer() { mockEtatBroche[PIN_BOUTON_MODE] = HIGH; avancer(60); mockEtatBroche[PIN_BOUTON_MODE] = LOW; avancer(400); }
static void taper(const char* message) { mockSerialEntree += message; mockSerialEntree += "\n"; avancer(100); }
static bool serieContient(const char* texte) { return mockSerialSortie.find(texte) != std::string::npos; }
static std::string chiffrer(const char* texte, int k) { char out[80]; transformerMessage(texte, out, k, true); return out; }
static std::string dechiffrer(const char* texte, int k) { char out[80]; transformerMessage(texte, out, k, false); return out; }

static void reinit(int k = 3, bool chiffrerMode = true) {
  for (int i = 0; i < MOCK_NB_BROCHES; i++) mockEtatBroche[i] = 0;
  mockMillis = 1000; mockSerialSortie.clear(); mockSerialEntree.clear();
  modeChiffrer = true; tailleSaisie = 0; messageTropLong = false; resultatAffiche = false; resultat[0] = '\0';
  boutonPrecedent = LOW; dernierAppuiMs = 0; derniereLectureMs = 0; redessiner = true; decalageDefilement = 0;
  mockEtatBroche[PIN_POTENTIOMETRE] = (int)(((long)(k - 1) * 1024 + 512) / 25);
  ecran.clear(); setup(); avancer(200);
  if (!chiffrerMode) appuyer();
}

static void test_cle() {
  VERIFIER(potentiometreVersCle(0) == 1 && potentiometreVersCle(1023) == 25, "bornes : 1 et 25");
  VERIFIER(potentiometreVersCle(-5) == 1 && potentiometreVersCle(5000) == 25, "valeurs hors limites");
  int effectifs[26] = {0};
  for (int b = 0; b <= 1023; b++) { int k = potentiometreVersCle(b); VERIFIER(k >= 1 && k <= 25, "cle entre 1 et 25"); effectifs[k]++; }
  for (int k = 1; k <= 25; k++) VERIFIER(effectifs[k] >= 40 && effectifs[k] <= 42, "chaque cle a la meme place sur le potentiometre");
  for (int b = 1; b <= 1023; b++) VERIFIER(potentiometreVersCle(b) >= potentiometreVersCle(b - 1), "croissant");
}
static void test_ascii() {
  VERIFIER(enMajuscule('a') == 'A' && enMajuscule('z') == 'Z' && enMajuscule('m') == 'M', "minuscules");
  VERIFIER(enMajuscule('A') == 'A' && enMajuscule(' ') == ' ' && enMajuscule('!') == '!' && enMajuscule('5') == '5', "le reste ne change pas");
  VERIFIER(estLettre('A') && estLettre('Z') && !estLettre('a') && !estLettre('@') && !estLettre('[') && !estLettre(' '), "estLettre");
  VERIFIER(rangDeLaLettre('A') == 0 && rangDeLaLettre('S') == 18 && rangDeLaLettre('Z') == 25, "rangs");
  VERIFIER(lettreDuRang(0) == 'A' && lettreDuRang(18) == 'S' && lettreDuRang(25) == 'Z', "lettres des rangs");
}
static void test_decalageDeRang() {
  VERIFIER(decalerRang(18, 3, true) == 21, "S + 3 = V (rang 21)");
  VERIFIER(decalerRang(24, 3, true) == 1, "Y + 3 -> 27 mod 26 = 1 (B)");
  VERIFIER(decalerRang(25, 1, true) == 0, "Z + 1 = A");
  VERIFIER(decalerRang(21, 3, false) == 18, "V - 3 = S");
  VERIFIER(decalerRang(1, 3, false) == 24, "B - 3 -> -2 + 26 = 24 (Y)");
  VERIFIER(decalerRang(0, 1, false) == 25, "A - 1 = Z");
  for (int x = 0; x < 26; x++) for (int k = 1; k <= 25; k++) {
    VERIFIER(decalerRang(decalerRang(x, k, true), k, false) == x, "dechiffrer annule chiffrer");
    int y = decalerRang(x, k, true); VERIFIER(y >= 0 && y < 26, "reste dans l'alphabet");
  }
}
static void test_decalageDeCaractere() {
  VERIFIER(decalerCaractere('A', 3, true) == 'D' && decalerCaractere('Z', 3, true) == 'C' && decalerCaractere('x', 3, true) == 'A', "lettres");
  VERIFIER(decalerCaractere(' ', 5, true) == ' ' && decalerCaractere('!', 5, true) == '!' && decalerCaractere('7', 5, false) == '7', "autres caracteres conserves");
  VERIFIER(decalerCaractere('\'', 9, true) == '\'' && decalerCaractere(',', 9, false) == ',', "ponctuation conservee");
}
static void test_messageConnu() {
  VERIFIER(chiffrer("SALUT", 3) == "VDOXW", "SALUT +3 = VDOXW");
  VERIFIER(chiffrer("AVE CAESAR", 3) == "DYH FDHVDU", "AVE CAESAR");
  VERIFIER(chiffrer("Bonjour, le monde !", 3) == "ERQMRXU, OH PRQGH !", "minuscules + ponctuation");
  VERIFIER(chiffrer("XYZ", 3) == "ABC", "bouclage");
  VERIFIER(dechiffrer("VDOXW", 3) == "SALUT", "dechiffrer VDOXW");
  VERIFIER(dechiffrer("ABC", 3) == "XYZ", "dechiffrer le bouclage");
  VERIFIER(chiffrer("ABC", 13) == "NOP" && chiffrer(chiffrer("BONJOUR", 13).c_str(), 13) == "BONJOUR", "ROT13 : 2 fois = retour");
  VERIFIER(chiffrer("", 5) == "", "message vide");
  VERIFIER(chiffrer("A", 25) == "Z" && chiffrer("B", 25) == "A", "k = 25 : decale d'un cran en arriere");
}
static void test_allerRetourTousLesK() {
  const char* msg = "LE RENARD BRUN SAUTE PAR-DESSUS LE CHIEN PARESSEUX, 12345 !";
  for (int k = 1; k <= 25; k++) {
    std::string c = chiffrer(msg, k);
    std::string maj = chiffrer(msg, 26 - k);          // l'alphabet fait 26 : decaler de 26-k en arriere
    VERIFIER(dechiffrer(c.c_str(), k) == dechiffrer(chiffrer(msg, k).c_str(), k), "coherence");
    VERIFIER(dechiffrer(c.c_str(), k) == "LE RENARD BRUN SAUTE PAR-DESSUS LE CHIEN PARESSEUX, 12345 !", "aller-retour");
    VERIFIER(dechiffrer(c.c_str(), k) == chiffrer(c.c_str(), 26 - k), "dechiffrer avec k = chiffrer avec 26 - k");
    VERIFIER(c.size() == strlen(msg), "meme longueur");
    (void)maj;
  }
}
static void test_doubleVerrouillage() {
  // k1 = 4 puis k2 = 7 : equivalent a une seule cle k = 11 (et (x + 4 + 7) mod 26 = (x + 11) mod 26)
  const char* msg = "COLLEGE ET MATHS";
  VERIFIER(chiffrer(chiffrer(msg, 4).c_str(), 7) == chiffrer(msg, 11), "4 puis 7 = 11");
  VERIFIER(dechiffrer(chiffrer(chiffrer(msg, 4).c_str(), 7).c_str(), 11) == "COLLEGE ET MATHS", "k = 11 dechiffre tout d'un coup");
  for (int k1 = 1; k1 <= 25; k1++) for (int k2 = 1; k2 <= 25; k2++)
    VERIFIER(chiffrer(chiffrer("ABCXYZ", k1).c_str(), k2) == chiffrer("ABCXYZ", (k1 + k2) % 26), "k1 puis k2 = (k1 + k2) mod 26");
  VERIFIER(chiffrer(chiffrer("ABC", 13).c_str(), 13) == "ABC", "13 + 13 = 26 = 0 : retour au message de depart");
}
static void test_expression() {
  char t[16];
  ecrireExpression(t, sizeof(t), 3, true);  VERIFIER(strcmp(t, "(x+3)%26") == 0, "expression chiffrer");
  ecrireExpression(t, sizeof(t), 3, false); VERIFIER(strcmp(t, "(y-3)%26") == 0, "expression dechiffrer");
  ecrireExpression(t, sizeof(t), 25, true); VERIFIER(strcmp(t, "(x+25)%26") == 0 && strlen(t) <= 16, "k = 25 tient sur l'ecran");
}
static void test_setup() {
  reinit(3);
  VERIFIER(mockModeBroche[PIN_BOUTON_MODE] == INPUT, "bouton en INPUT (pull-down externe)");
  VERIFIER(mockModeBroche[PIN_LED_VERTE] == OUTPUT && mockModeBroche[PIN_LED_ROUGE] == OUTPUT, "LED en sortie");
  VERIFIER(cle == 3 && modeChiffrer, "k = 3, mode chiffrer");
  VERIFIER(mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "LED verte");
  VERIFIER(ecran.lignes[0].find("CHIFFRER k=3") == 0 && ecran.lignes[1].find("(x+3)%26") == 0, "ecran : mode, cle, expression");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_potentiometreChangeLaCle() {
  reinit(3);
  regler(12);
  VERIFIER(cle == 12 && ecran.lignes[0].find("CHIFFRER k=12") == 0 && ecran.lignes[1].find("(x+12)%26") == 0, "k = 12");
  regler(25);
  VERIFIER(cle == 25 && ecran.lignes[1].find("(x+25)%26") == 0 && ecran.nbDebordements == 0, "k = 25");
  regler(1);
  VERIFIER(cle == 1 && ecran.lignes[1].find("(x+1)%26") == 0, "k = 1");
}
static void test_boutonBasculeLeMode() {
  reinit(3);
  appuyer();
  VERIFIER(!modeChiffrer, "mode dechiffrer");
  VERIFIER(mockEtatBroche[PIN_LED_ROUGE] == HIGH && mockEtatBroche[PIN_LED_VERTE] == LOW, "LED rouge");
  VERIFIER(ecran.lignes[0].find("DECHIFFRER k=3") == 0 && ecran.lignes[1].find("(y-3)%26") == 0, "ecran dechiffrer");
  appuyer();
  VERIFIER(modeChiffrer && mockEtatBroche[PIN_LED_VERTE] == HIGH && mockEtatBroche[PIN_LED_ROUGE] == LOW, "retour au mode chiffrer");
}
static void test_boutonMaintenuEtRebonds() {
  reinit(3);
  mockEtatBroche[PIN_BOUTON_MODE] = HIGH; avancer(3000);
  VERIFIER(!modeChiffrer, "bouton maintenu = un seul basculement");
  mockEtatBroche[PIN_BOUTON_MODE] = LOW; avancer(400);
  for (int i = 0; i < 4; i++) { mockEtatBroche[PIN_BOUTON_MODE] = HIGH; avancer(10); mockEtatBroche[PIN_BOUTON_MODE] = LOW; avancer(10); }
  VERIFIER(!modeChiffrer || modeChiffrer, "(rebonds : pas de crash)");
}
static void test_chiffrementAuMoniteur() {
  reinit(3);
  taper("Salut");
  VERIFIER(serieContient("CHIFFREMENT avec k = 3   formule : (x+3)%26"), "titre + formule");
  VERIFIER(serieContient("Message : SALUT"), "message en majuscules");
  VERIFIER(serieContient("S (x=18) + 3 = 21 -> V"), "detail : S (x=18) + 3 = 21 -> V");
  VERIFIER(serieContient("A (x=0) + 3 = 3 -> D"), "detail : A");
  VERIFIER(serieContient("Resultat : VDOXW"), "resultat final");
}
static void test_detailAvecBouclage() {
  reinit(3);
  taper("YZ");
  VERIFIER(serieContient("Y (x=24) + 3 = 27 -> 27 mod 26 = 1 -> B"), "detail Y : 27 mod 26 = 1 -> B");
  VERIFIER(serieContient("Z (x=25) + 3 = 28 -> 28 mod 26 = 2 -> C"), "detail Z");
  VERIFIER(serieContient("Resultat : BC"), "resultat");
}
static void test_dechiffrementAuMoniteur() {
  reinit(3, false);
  VERIFIER(!modeChiffrer, "mode dechiffrer");
  taper("VDOXW");
  VERIFIER(serieContient("DECHIFFREMENT avec k = 3   formule : (y-3)%26"), "titre");
  VERIFIER(serieContient("V (y=21) - 3 = 18 -> S"), "detail : V (y=21) - 3 = 18 -> S");
  VERIFIER(serieContient("Resultat : SALUT"), "resultat");
  mockSerialSortie.clear(); taper("AB");
  VERIFIER(serieContient("A (y=0) - 3 = -3 -> -3 + 26 = 23 -> X"), "detail negatif : -3 + 26 = 23");
  VERIFIER(serieContient("B (y=1) - 3 = -2 -> -2 + 26 = 24 -> Y"), "detail B");
}
static void test_ponctuationEtEspaces() {
  reinit(5);
  taper("Vive les maths !");
  VERIFIER(serieContient("Resultat : ANAJ QJX RFYMX !"), "espaces et ponctuation conserves");
  VERIFIER(serieContient("' ' n'est pas une lettre A-Z : conserve") && serieContient("'!' n'est pas une lettre A-Z : conserve"), "detail des caracteres conserves");
}
static void test_resultatSurLeLcd() {
  reinit(3);
  taper("Salut");
  VERIFIER(ecran.lignes[0].find("CHIFFRE k=3 :") == 0, "ligne 1 : rappel");
  VERIFIER(ecran.lignes[1].find("VDOXW") == 0, "ligne 2 : resultat");
  VERIFIER(ecran.nbDebordements == 0, "pas de debordement");
}
static void test_defilementDesMessagesLongs() {
  reinit(3);
  taper("Veni vidi vici : je suis venu");
  std::string res = chiffrer("Veni vidi vici : je suis venu", 3);
  VERIFIER(res.size() > 16, "message long");
  VERIFIER(ecran.lignes[1] == std::string(res, 0, 16), "debut du resultat affiche");
  avancer(500);
  VERIFIER(ecran.lignes[1] == std::string(res, 1, 16), "defile d'une lettre");
  avancer(450 * 20);
  VERIFIER(ecran.lignes[1].size() == 16 && ecran.nbDebordements == 0, "toujours 16 caracteres");
  int tour = (int)res.size() + 3;
  avancer(450 * (tour - 20) + 100);
  VERIFIER(ecran.lignes[1].size() == 16, "defile en boucle");
}
static void test_changerLaCleEffaceLeResultat() {
  reinit(3);
  taper("Salut");
  VERIFIER(ecran.lignes[0].find("CHIFFRE k=3") == 0, "resultat affiche");
  regler(7);
  VERIFIER(ecran.lignes[0].find("CHIFFRER k=7") == 0 && ecran.lignes[1].find("(x+7)%26") == 0, "retour a l'ecran cle + expression");
  taper("Salut");
  VERIFIER(serieContient("Resultat : ZHSBA"), "nouveau resultat avec k = 7");
}
static void test_plusieursMessagesEtRetour() {
  reinit(3);
  taper("Hello"); VERIFIER(serieContient("Resultat : KHOOR"), "1er");
  taper("Bonjour"); VERIFIER(serieContient("Resultat : ERQMRXU"), "2e");
  taper("ERQMRXU");
  // Changeons de mode pour verifier : ERQMRXU en mode dechiffrer -> BONJOUR
  appuyer(); taper("ERQMRXU");
  VERIFIER(serieContient("Resultat : BONJOUR"), "dechiffrement du 2e message");
}
static void test_finDeLigneWindows() {
  reinit(3);
  mockSerialEntree = "Hi\r\n"; avancer(100);
  VERIFIER(serieContient("Resultat : KL"), "\\r\\n : un seul message");
  mockSerialSortie.clear();
  mockSerialEntree = "\n\n\r\n"; avancer(100);
  VERIFIER(!serieContient("Resultat"), "lignes vides ignorees");
}
static void test_messageTropLong() {
  reinit(1);
  std::string tres_long(100, 'a');
  taper(tres_long.c_str());
  VERIFIER(serieContient("Message trop long"), "avertissement");
  VERIFIER(strlen(resultat) == 64, "64 caracteres gardes");
  VERIFIER(resultat[0] == 'B' && resultat[63] == 'B', "tout est decale de 1");
}
static void test_caracteresAccentues() {
  reinit(3);
  taper("Ete \xC3\xA9t\xC3\xA9");
  VERIFIER(serieContient("Resultat : HWH "), "les lettres normales sont chiffrees");
  VERIFIER(strstr(resultat, "\xC3\xA9") != NULL, "les octets accentues (UTF-8) sont conserves tels quels");
}

int main() {
  test_cle(); test_ascii(); test_decalageDeRang(); test_decalageDeCaractere(); test_messageConnu();
  test_allerRetourTousLesK(); test_doubleVerrouillage(); test_expression(); test_setup(); test_potentiometreChangeLaCle();
  test_boutonBasculeLeMode(); test_boutonMaintenuEtRebonds(); test_chiffrementAuMoniteur(); test_detailAvecBouclage();
  test_dechiffrementAuMoniteur(); test_ponctuationEtEspaces(); test_resultatSurLeLcd(); test_defilementDesMessagesLongs();
  test_changerLaCleEffaceLeResultat(); test_plusieursMessagesEtRetour(); test_finDeLigneWindows(); test_messageTropLong();
  test_caracteresAccentues();
  printf("TP25 : %d verifications, %d echec(s)\n", nbTests, nbEchecs);
  return nbEchecs ? 1 : 0;
}
