// ============================================================
//  TP 01 - Le Dé Électronique
//  Carte : Arduino Uno
//  Matériel : 6 LED + 6 résistances 220 ohms + 1 bouton
//             + 1 résistance 10 kohms (pull-down)
//
//  Principe : on appuie sur le bouton, les LED "roulent"
//  pendant 1,5 seconde, puis s'arrêtent sur un nombre de 1 à 6.
//  Si le résultat est N, alors N LED sont allumées.
//  L'Arduino compte aussi les tirages pour vérifier les
//  probabilités (chaque face doit sortir environ 1 fois sur 6).
//
//  Aucune bibliothèque nécessaire.
// ============================================================

// ---------- 1. Les broches (où sont branchés les composants) ----------
const int PIN_LED_1 = 2;
const int PIN_LED_2 = 3;
const int PIN_LED_3 = 4;
const int PIN_LED_4 = 5;
const int PIN_LED_5 = 6;
const int PIN_LED_6 = 7;
const int PIN_BOUTON = 8;

// Un tableau = une liste de valeurs rangées dans l'ordre.
// Cela nous permet d'allumer "les N premières LED" avec une boucle.
const int NB_LEDS = 6;
const int PINS_LEDS[NB_LEDS] = {PIN_LED_1, PIN_LED_2, PIN_LED_3,
                                PIN_LED_4, PIN_LED_5, PIN_LED_6};

// ---------- 2. Les réglages de temps (en millisecondes) ----------
const unsigned long DUREE_ROULEMENT_MS = 1500;   // durée de l'animation
const unsigned long PAUSE_ANIMATION_MS = 100;    // temps entre 2 images
const unsigned long DELAI_ANTI_REBOND_MS = 30;   // voir explication plus bas

// ---------- 3. Les variables qui évoluent pendant le programme ----------
// Le dé a deux états : il ATTEND un appui, ou il ROULE.
const int ETAT_ATTENTE = 0;
const int ETAT_ROULEMENT = 1;
int etat = ETAT_ATTENTE;

unsigned long debutRoulementMs = 0;       // quand le roulement a commencé
unsigned long derniereImageMs = 0;        // quand on a changé l'affichage

// Pour l'anti-rebond du bouton
int lectureBrutePrecedente = LOW;         // dernière lecture du bouton
int etatBoutonStable = LOW;               // état du bouton une fois stabilisé
unsigned long dernierChangementMs = 0;    // dernière fois que la lecture a changé

// Statistiques : combien de fois chaque face est sortie ?
// On utilise les cases 1 à 6 (la case 0 ne sert pas), donc 7 cases.
int compteurs[7] = {0, 0, 0, 0, 0, 0, 0};
int totalTirages = 0;
int derniereFace = 0;                     // dernier résultat obtenu

// ============================================================
//  FONCTIONS "CALCUL" (pas de matériel ici, faciles à tester)
// ============================================================

// Combien de LED faut-il allumer pour afficher cette face ?
// Si la face est 4, on allume 4 LED. Si la valeur est absurde
// (par exemple 9), on la ramène entre 0 et 6 pour ne pas planter.
int nombreLedsAllumees(int face) {
  if (face < 0) return 0;
  if (face > NB_LEDS) return NB_LEDS;
  return face;
}

// Tire un nombre au hasard entre 1 et 6.
// random(1, 7) donne 1, 2, 3, 4, 5 ou 6 : le 7 est exclu !
// Chaque face a la même probabilité : 1 chance sur 6.
int tirerFace() {
  return random(1, 7);
}

// Enregistre un tirage dans les statistiques.
void enregistrerTirage(int face) {
  if (face < 1 || face > 6) return;  // on ignore une valeur impossible
  compteurs[face] = compteurs[face] + 1;
  totalTirages = totalTirages + 1;
}

// Fréquence d'une face en pourcentage.
// Formule : fréquence = (nombre de sorties de la face / nombre de tirages) x 100
// Plus on lance le dé, plus ce pourcentage se rapproche de 100/6 = 16,67 %
// (c'est la "loi des grands nombres").
float frequencePourcent(int face) {
  if (totalTirages == 0) return 0.0;  // évite de diviser par zéro !
  return 100.0 * compteurs[face] / totalTirages;
}

// ============================================================
//  FONCTIONS "MATÉRIEL" (elles touchent aux LED et au bouton)
// ============================================================

// Allume les N premières LED et éteint les autres.
void afficherFace(int face) {
  int nbAllumees = nombreLedsAllumees(face);
  for (int i = 0; i < NB_LEDS; i++) {
    if (i < nbAllumees) {
      digitalWrite(PINS_LEDS[i], HIGH);   // LED allumée
    } else {
      digitalWrite(PINS_LEDS[i], LOW);    // LED éteinte
    }
  }
}

// Affiche les statistiques dans le Moniteur Série (Ctrl+Maj+M).
void afficherStatistiques() {
  Serial.print("Tirage numero ");
  Serial.print(totalTirages);
  Serial.print(" : face ");
  Serial.println(derniereFace);
  for (int face = 1; face <= 6; face++) {
    Serial.print("  Face ");
    Serial.print(face);
    Serial.print(" : ");
    Serial.print(compteurs[face]);
    Serial.print(" fois (");
    Serial.print(frequencePourcent(face), 1);
    Serial.println(" %)");
  }
}

// Renvoie true UNE SEULE FOIS à chaque nouvel appui sur le bouton.
//
// Pourquoi un "anti-rebond" ? Quand on appuie, les lamelles métalliques
// du bouton vibrent et envoient plein de signaux parasites pendant
// quelques millisecondes. On attend donc que la lecture reste identique
// pendant 30 ms avant de croire que le bouton a vraiment changé.
bool boutonVientDetreAppuye(unsigned long maintenantMs) {
  int lectureBrute = digitalRead(PIN_BOUTON);

  // La lecture a bougé : on relance le chronomètre de stabilité.
  if (lectureBrute != lectureBrutePrecedente) {
    dernierChangementMs = maintenantMs;
    lectureBrutePrecedente = lectureBrute;
  }

  // La lecture est stable depuis assez longtemps ET différente de
  // l'état officiel : le bouton a vraiment changé d'état.
  bool lectureStable = (maintenantMs - dernierChangementMs) >= DELAI_ANTI_REBOND_MS;
  if (lectureStable && lectureBrute != etatBoutonStable) {
    etatBoutonStable = lectureBrute;
    if (etatBoutonStable == HIGH) {
      return true;   // c'est un appui (pas un relâchement)
    }
  }
  return false;
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);

  // Les LED sont des SORTIES : l'Arduino leur envoie du courant.
  for (int i = 0; i < NB_LEDS; i++) {
    pinMode(PINS_LEDS[i], OUTPUT);
    digitalWrite(PINS_LEDS[i], LOW);
  }

  // Le bouton est une ENTRÉE : l'Arduino regarde s'il y a 5 V ou 0 V.
  // La résistance pull-down de 10 kohms (sur la breadboard) garantit 0 V
  // quand on n'appuie pas.
  pinMode(PIN_BOUTON, INPUT);

  // La broche A0 n'est reliée à rien : elle capte des parasites au hasard.
  // On s'en sert pour que le dé ne donne pas toujours la même suite.
  randomSeed(analogRead(A0));

  // (pas d'accents dans le Moniteur Série : certains les affichent mal)
  Serial.println("De electronique pret ! Appuie sur le bouton.");
}

void loop() {
  // millis() = nombre de millisecondes depuis le démarrage de la carte.
  // On N'utilise PAS delay() : ainsi l'Arduino reste toujours attentif au bouton.
  unsigned long maintenantMs = millis();
  bool appui = boutonVientDetreAppuye(maintenantMs);

  if (etat == ETAT_ATTENTE) {
    // 1. ATTENTE : on regarde si quelqu'un lance le dé.
    if (appui) {
      etat = ETAT_ROULEMENT;
      debutRoulementMs = maintenantMs;
      derniereImageMs = maintenantMs;
    }
  } else {
    // 2. ACTION : le dé roule, on change l'affichage toutes les 100 ms.
    if (maintenantMs - derniereImageMs >= PAUSE_ANIMATION_MS) {
      afficherFace(tirerFace());
      derniereImageMs = maintenantMs;
    }

    // 3. TRAITEMENT puis 4. RÉSULTAT : fin du roulement.
    if (maintenantMs - debutRoulementMs >= DUREE_ROULEMENT_MS) {
      derniereFace = tirerFace();
      afficherFace(derniereFace);
      enregistrerTirage(derniereFace);
      afficherStatistiques();
      etat = ETAT_ATTENTE;
    }
  }
}
