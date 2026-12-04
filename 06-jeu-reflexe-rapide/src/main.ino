// ============================================================
//  TP 06 - Le Jeu de Réflexe Rapide
//  Carte : Arduino Uno
//  Matériel : 3 LED (rouge, jaune, verte) + 3 résistances 220 ohms,
//             2 boutons (un par joueur)
//
//  Règles : les deux joueurs ont le doigt sur leur bouton.
//    JAUNE  = prêt. Un joueur appuie pour lancer la manche.
//    ROUGE  = attendez... (durée MYSTÈRE de 2 à 5 secondes)
//    VERTE  = GO ! Le premier qui appuie gagne.
//  Appuyer pendant le rouge = faux départ, tu perds la manche !
//  L'Arduino mesure ton temps de réaction en millisecondes.
//
//  Aucune bibliothèque nécessaire.
// ============================================================

// ---------- 1. Les broches ----------
const int PIN_LED_ROUGE = 5;
const int PIN_LED_JAUNE = 6;
const int PIN_LED_VERTE = 7;
const int PIN_BOUTON_J1 = 2;     // joueur 1
const int PIN_BOUTON_J2 = 3;     // joueur 2

// ---------- 2. Les réglages (en millisecondes) ----------
const unsigned long ATTENTE_MIN_MS = 2000;       // le rouge dure au moins 2 s...
const unsigned long ATTENTE_MAX_MS = 5000;       // ...et au plus 5 s
const unsigned long TEMPS_LIMITE_MS = 3000;      // si personne n'appuie en 3 s après le vert : manche annulée
const unsigned long DUREE_RESULTAT_MS = 3000;    // durée de l'affichage du résultat
const unsigned long IGNORER_APRES_DEPART_MS = 200; // anti-rebond après l'appui de lancement
const unsigned long CYCLE_CLIGNOTEMENT_MS = 600; // un clignotement = 300 ms allumé + 300 ms éteint

// Les états du jeu (comme les étapes d'une recette)
const int ETAT_PRET = 0;          // LED jaune : on attend qu'un joueur lance la manche
const int ETAT_ATTENTE = 1;       // LED rouge : suspense...
const int ETAT_GO = 2;            // LED verte : appuyez !
const int ETAT_RESULTAT = 3;      // on affiche qui a gagné

// ---------- 3. Variables ----------
int etat = ETAT_PRET;
unsigned long debutEtatMs = 0;           // quand l'état actuel a commencé
unsigned long delaiAleatoireMs = 0;      // durée mystère du rouge
int boutonPrecedent[2] = {HIGH, HIGH};   // dernière lecture de chaque bouton (HIGH = relâché)

int gagnant = 0;                         // 0 = personne, 1 = joueur 1, 2 = joueur 2
int ledResultat = PIN_LED_VERTE;         // LED qui clignote pour annoncer le résultat
int nbClignotementsResultat = 0;         // combien de fois elle clignote

// Statistiques
int victoires[3] = {0, 0, 0};            // cases 1 et 2 utilisées (la case 0 ne sert pas)
unsigned long meilleurTempsMs = 0;       // 0 = pas encore de record
unsigned long dernierTempsMs = 0;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// Un délai au hasard entre 2000 et 5000 ms (le maximum est exclu, donc +1).
unsigned long tirerDelaiMs() {
  return random(ATTENTE_MIN_MS, ATTENTE_MAX_MS + 1);
}

// Une appréciation selon le temps de réaction.
// Pour info : un humain en bonne forme réagit en 200 à 250 ms environ.
const char* evaluerReaction(unsigned long tempsMs) {
  if (tempsMs < 150) return "Eclair ! (trop beau, serais-tu un robot ?)";
  if (tempsMs < 250) return "Excellent reflexe";
  if (tempsMs < 400) return "Bon reflexe";
  if (tempsMs < 700) return "Moyen, reveille-toi !";
  return "Zzz... tu dormais ?";
}

// Le joueur adverse : 1 -> 2 et 2 -> 1.
int autreJoueur(int joueur) {
  return 3 - joueur;
}

// Pendant un clignotement, la LED est-elle allumée à cet instant ?
// nbClignotements = combien de fois elle doit clignoter,
// tempsMs = temps écoulé depuis le début du résultat.
// Exemple avec 2 clignotements : allumée 300 ms, éteinte 300 ms, allumée 300 ms, puis éteinte.
bool ledAllumeePendantClignotement(int nbClignotements, unsigned long tempsMs) {
  unsigned long numeroCycle = tempsMs / CYCLE_CLIGNOTEMENT_MS;
  if (numeroCycle >= (unsigned long)nbClignotements) return false;   // terminé
  return (tempsMs % CYCLE_CLIGNOTEMENT_MS) < (CYCLE_CLIGNOTEMENT_MS / 2);
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

void eteindreToutesLesLed() {
  digitalWrite(PIN_LED_ROUGE, LOW);
  digitalWrite(PIN_LED_JAUNE, LOW);
  digitalWrite(PIN_LED_VERTE, LOW);
}

// Passe à un nouvel état et retient l'heure du changement.
void changerEtat(int nouvelEtat, unsigned long maintenantMs) {
  etat = nouvelEtat;
  debutEtatMs = maintenantMs;
  eteindreToutesLesLed();
  if (etat == ETAT_PRET) digitalWrite(PIN_LED_JAUNE, HIGH);
  if (etat == ETAT_ATTENTE) digitalWrite(PIN_LED_ROUGE, HIGH);
  if (etat == ETAT_GO) digitalWrite(PIN_LED_VERTE, HIGH);
}

// Termine la manche : on prépare l'annonce du résultat.
void annoncerResultat(int joueurGagnant, int led, int nbClignotements, unsigned long maintenantMs) {
  gagnant = joueurGagnant;
  ledResultat = led;
  nbClignotementsResultat = nbClignotements;
  if (gagnant != 0) victoires[gagnant] = victoires[gagnant] + 1;
  changerEtat(ETAT_RESULTAT, maintenantMs);
}

// Lit les 2 boutons. appuis[0] et appuis[1] valent true UNIQUEMENT à l'instant de l'appui.
// Les boutons sont branchés avec INPUT_PULLUP : appuyé = LOW, relâché = HIGH.
void lireAppuis(bool appuis[2]) {
  int broches[2] = {PIN_BOUTON_J1, PIN_BOUTON_J2};
  for (int i = 0; i < 2; i++) {
    int lecture = digitalRead(broches[i]);
    appuis[i] = (lecture == LOW && boutonPrecedent[i] == HIGH);   // front descendant
    boutonPrecedent[i] = lecture;
  }
}

void afficherScores() {
  Serial.print("Score - Joueur 1 : ");
  Serial.print(victoires[1]);
  Serial.print(" | Joueur 2 : ");
  Serial.print(victoires[2]);
  if (meilleurTempsMs > 0) {
    Serial.print(" | Record : ");
    Serial.print(meilleurTempsMs);
    Serial.print(" ms");
  }
  Serial.println();
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LED_ROUGE, OUTPUT);
  pinMode(PIN_LED_JAUNE, OUTPUT);
  pinMode(PIN_LED_VERTE, OUTPUT);
  // INPUT_PULLUP : l'Arduino a une résistance intégrée qui "tire" la broche vers 5 V.
  // Pas besoin de résistance externe : le bouton relie simplement la broche au GND.
  pinMode(PIN_BOUTON_J1, INPUT_PULLUP);
  pinMode(PIN_BOUTON_J2, INPUT_PULLUP);

  // On fixe le "hasard" avec une broche analogique flottante.
  randomSeed(analogRead(A0));

  changerEtat(ETAT_PRET, millis());
  Serial.println("Jeu de reflexe ! Appuyez sur un bouton pour lancer une manche.");
}

void loop() {
  unsigned long maintenantMs = millis();
  unsigned long ecouleMs = maintenantMs - debutEtatMs;   // durée passée dans l'état actuel

  bool appuis[2];
  lireAppuis(appuis);

  if (etat == ETAT_PRET) {
    // 1. ATTENTE : un des deux joueurs lance la manche.
    if (appuis[0] || appuis[1]) {
      delaiAleatoireMs = tirerDelaiMs();
      changerEtat(ETAT_ATTENTE, maintenantMs);
      Serial.println("Attention... attendez le VERT !");
    }

  } else if (etat == ETAT_ATTENTE) {
    // 2. ACTION : suspense. On ignore les rebonds juste après le lancement.
    if (ecouleMs >= IGNORER_APRES_DEPART_MS) {
      for (int joueur = 1; joueur <= 2; joueur++) {
        if (appuis[joueur - 1]) {
          // FAUX DÉPART : celui qui a appuyé trop tôt perd, l'autre gagne.
          Serial.print("Faux depart du joueur ");
          Serial.println(joueur);
          annoncerResultat(autreJoueur(joueur), PIN_LED_ROUGE, 3, maintenantMs);
          Serial.print("Le joueur ");
          Serial.print(gagnant);
          Serial.println(" gagne la manche.");
          afficherScores();
          return;
        }
      }
    }
    if (ecouleMs >= delaiAleatoireMs) {
      changerEtat(ETAT_GO, maintenantMs);    // LE VERT ! Le chrono démarre ici.
    }

  } else if (etat == ETAT_GO) {
    // 3. TRAITEMENT : qui appuie le premier ? Temps de réaction = maintenant - début du vert.
    for (int joueur = 1; joueur <= 2; joueur++) {
      if (appuis[joueur - 1]) {
        dernierTempsMs = ecouleMs;
        if (meilleurTempsMs == 0 || dernierTempsMs < meilleurTempsMs) meilleurTempsMs = dernierTempsMs;
        // 1 clignotement vert = joueur 1 gagne, 2 clignotements = joueur 2.
        annoncerResultat(joueur, PIN_LED_VERTE, joueur, maintenantMs);
        Serial.print("Le joueur ");
        Serial.print(joueur);
        Serial.print(" gagne en ");
        Serial.print(dernierTempsMs);
        Serial.print(" ms : ");
        Serial.println(evaluerReaction(dernierTempsMs));
        afficherScores();
        return;
      }
    }
    if (ecouleMs >= TEMPS_LIMITE_MS) {
      Serial.println("Personne n'a appuye : manche annulee.");
      annoncerResultat(0, PIN_LED_ROUGE, 2, maintenantMs);
    }

  } else if (etat == ETAT_RESULTAT) {
    // 4. RÉSULTAT : la LED clignote pour annoncer le gagnant, puis retour au début.
    bool allumee = ledAllumeePendantClignotement(nbClignotementsResultat, ecouleMs);
    digitalWrite(ledResultat, allumee ? HIGH : LOW);
    if (ecouleMs >= DUREE_RESULTAT_MS) {
      changerEtat(ETAT_PRET, maintenantMs);
    }
  }
}
