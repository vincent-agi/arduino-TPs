// ============================================================
//  TP 04 - Le Gardien de Plante Intelligent
//  Carte : Arduino MKR WiFi 1010 (fonctionne aussi sur Uno,
//          en changeant la tension d'alimentation : voir README)
//  Matériel : capteur d'humidité du sol (capacitif ou résistif),
//             3 LED (bleue, verte, rouge) + 3 résistances 220 ohms
//
//  Principe : le capteur mesure combien d'eau contient la terre.
//  L'eau conduit l'électricité : plus la terre est humide, plus
//  le signal change. L'Arduino transforme cette mesure en
//  pourcentage et allume :
//     ROUGE = "J'ai soif !"   VERTE = "Tout va bien"   BLEUE = "Trop d'eau !"
//
//  Aucune bibliothèque nécessaire.
// ============================================================

// ---------- 1. Les broches ----------
const int PIN_CAPTEUR = A0;            // sortie analogique du capteur
const int PIN_ALIM_CAPTEUR = 2;        // on alimente le capteur seulement pendant la mesure
const int PIN_LED_ROUGE = 4;
const int PIN_LED_VERTE = 5;
const int PIN_LED_BLEUE = 6;

// ---------- 2. Calibration (À ADAPTER à TON capteur !) ----------
// analogRead() renvoie un nombre entre 0 (0 V) et 1023 (3,3 V).
// Capteur dans l'AIR (terre très sèche)  -> VALEUR_SEC
// Capteur dans un verre d'EAU            -> VALEUR_EAU
// Avec un capteur capacitif, plus c'est humide, plus la valeur est BASSE.
// Mesure ces deux valeurs avec le Moniteur Série et recopie-les ici.
const int VALEUR_SEC = 800;
const int VALEUR_EAU = 400;

// ---------- 3. Seuils d'humidité (en %) ----------
const float SEUIL_SOIF = 30.0;         // en dessous : la plante a soif
const float SEUIL_TROP_ARROSE = 70.0;  // au-dessus : trop d'eau
const float MARGE_HYSTERESIS = 3.0;    // marge anti-clignotement (voir plus bas)

// ---------- 4. Réglages de temps ----------
const unsigned long PERIODE_MESURE_MS = 1000;   // une mesure par seconde
const unsigned long TEMPS_MISE_EN_ROUTE_MS = 20; // le capteur a besoin de 20 ms pour se stabiliser
const int NB_ECHANTILLONS = 10;                  // on lit 10 fois et on fait la moyenne

// Les 3 états possibles de la plante
const int ETAT_SOIF = 0;
const int ETAT_OK = 1;
const int ETAT_TROP_ARROSE = 2;

// ---------- 5. Variables ----------
int etatPlante = ETAT_OK;
float humiditePourcent = 0.0;
int valeurBrute = 0;

// La mesure se fait en 2 temps pour ne jamais bloquer le programme :
bool capteurAlimente = false;
unsigned long debutAlimentationMs = 0;
unsigned long derniereMesureMs = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Transforme la valeur brute (0 à 1023) en pourcentage d'humidité (0 à 100).
// C'est un PRODUIT EN CROIX (proportionnalité) :
//    sec = 0 %, eau = 100 %
//    pourcentage = (VALEUR_SEC - valeur) x 100 / (VALEUR_SEC - VALEUR_EAU)
// Puis on "coince" le résultat entre 0 et 100 (au cas où la mesure sorte des limites).
float brutVersPourcent(int valeur) {
  float pourcentage = (float)(VALEUR_SEC - valeur) * 100.0 / (float)(VALEUR_SEC - VALEUR_EAU);
  if (pourcentage < 0.0) pourcentage = 0.0;
  if (pourcentage > 100.0) pourcentage = 100.0;
  return pourcentage;
}

// Choisit l'état de la plante selon l'humidité.
// HYSTÉRÉSIS : si on est à 29,9 % puis 30,1 % puis 29,9 %... sans précaution, la LED
// clignoterait sans arrêt ! Donc pour QUITTER un état, il faut dépasser le seuil
// de 3 % de plus. C'est comme un thermostat.
int calculerEtat(float pourcentage, int etatPrecedent) {
  float seuilSoif = SEUIL_SOIF;
  float seuilTrop = SEUIL_TROP_ARROSE;

  if (etatPrecedent == ETAT_SOIF) seuilSoif = SEUIL_SOIF + MARGE_HYSTERESIS;
  if (etatPrecedent == ETAT_TROP_ARROSE) seuilTrop = SEUIL_TROP_ARROSE - MARGE_HYSTERESIS;

  if (pourcentage < seuilSoif) return ETAT_SOIF;
  if (pourcentage > seuilTrop) return ETAT_TROP_ARROSE;
  return ETAT_OK;
}

// Un message pour le Moniteur Série.
const char* messageEtat(int etat) {
  if (etat == ETAT_SOIF) return "J'ai soif ! Arrose-moi";
  if (etat == ETAT_TROP_ARROSE) return "Stop, trop d'eau !";
  return "Tout va bien";
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

// Lit le capteur 10 fois et fait la moyenne : cela lisse les petites variations.
int lireCapteurMoyenne() {
  long somme = 0;                       // "long" car 10 x 1023 dépasse parfois la taille d'un int sur Uno
  for (int i = 0; i < NB_ECHANTILLONS; i++) {
    somme = somme + analogRead(PIN_CAPTEUR);
  }
  return somme / NB_ECHANTILLONS;
}

// Allume la LED qui correspond à l'état (une seule à la fois).
void afficherEtat(int etat) {
  digitalWrite(PIN_LED_ROUGE, etat == ETAT_SOIF ? HIGH : LOW);
  digitalWrite(PIN_LED_VERTE, etat == ETAT_OK ? HIGH : LOW);
  digitalWrite(PIN_LED_BLEUE, etat == ETAT_TROP_ARROSE ? HIGH : LOW);
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_ALIM_CAPTEUR, OUTPUT);
  digitalWrite(PIN_ALIM_CAPTEUR, LOW);   // capteur éteint au repos
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_LED_VERTE, OUTPUT);
  pinMode(PIN_LED_BLEUE, OUTPUT);
  Serial.println("Gardien de plante pret !");
}

void loop() {
  unsigned long maintenantMs = millis();

  if (!capteurAlimente) {
    // 1. ATTENTE : on attend la prochaine seconde.
    if (maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
      // 2. ACTION : on allume le capteur.
      // Pourquoi ne pas le laisser branché en permanence ? Un courant continu dans la
      // terre humide provoque de l'ÉLECTROLYSE : les pistes du capteur rouillent vite !
      digitalWrite(PIN_ALIM_CAPTEUR, HIGH);
      capteurAlimente = true;
      debutAlimentationMs = maintenantMs;
    }
  } else if (maintenantMs - debutAlimentationMs >= TEMPS_MISE_EN_ROUTE_MS) {
    // 3. TRAITEMENT : le capteur est stable, on mesure puis on l'éteint.
    valeurBrute = lireCapteurMoyenne();
    digitalWrite(PIN_ALIM_CAPTEUR, LOW);
    capteurAlimente = false;
    derniereMesureMs = maintenantMs;

    humiditePourcent = brutVersPourcent(valeurBrute);
    etatPlante = calculerEtat(humiditePourcent, etatPlante);

    // 4. RÉSULTAT : LED + Moniteur Série.
    afficherEtat(etatPlante);
    Serial.print("Valeur brute : ");
    Serial.print(valeurBrute);
    Serial.print(" | Humidite : ");
    Serial.print(humiditePourcent, 0);
    Serial.print(" % | ");
    Serial.println(messageEtat(etatPlante));
  }
}
