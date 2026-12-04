// ============================================================
//  TP 32 - Noir contre Blanc : l'Albédo
//  Carte : Arduino Uno
//  Matériel : 2 sondes de température DS18B20 (étanches), 1 résistance de 4,7 kohms,
//             2 boutons, écran LCD I2C, une feuille NOIRE et une feuille BLANCHE (carton)
//
//  Principe : au soleil, un T-shirt noir chauffe beaucoup plus qu'un blanc ! La surface
//  noire ABSORBE presque toute la lumière, la blanche en RÉFLÉCHIT une grande partie.
//  La part de lumière réfléchie s'appelle l'ALBÉDO (0 % = tout absorbé, 100 % = tout
//  réfléchi). On colle une sonde sous chaque feuille, on regarde de combien chacune
//  se réchauffe, et on en déduit l'albédo de la feuille blanche.
//
//  Bibliothèques à installer : "OneWire" et "DallasTemperature"
//  Bibliothèque : "LiquidCrystal I2C" (Frank de Brabander)
// ============================================================

#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

// ---------- 1. Les broches ----------
const int PIN_SONDES = 2;               // les DEUX sondes partagent le même fil de données (+ résistance 4,7 kohms vers 5 V)
const int PIN_BOUTON_RECOMMENCER = 3;   // note les températures de départ et recommence
const int PIN_BOUTON_INTERVERTIR = 4;   // inverse les deux sondes (si le noir et le blanc sont échangés)

OneWire busOneWire(PIN_SONDES);
DallasTemperature sondes(&busOneWire);

const int ADRESSE_LCD = 0x27;
LiquidCrystal_I2C ecran(ADRESSE_LCD, 16, 2);

// ---------- 2. Les réglages ----------
const unsigned long PERIODE_MESURE_MS = 5000;       // une mesure toutes les 5 secondes
const unsigned long TEMPS_CONVERSION_MS = 800;
const unsigned long ALTERNANCE_MS = 3000;
const unsigned long ANTI_REBOND_MS = 300;
const float MONTEE_MIN_NOIR = 2.0;                  // il faut que la feuille noire ait chauffé d'au moins 2 °C pour conclure
const int NB_SONDES_ATTENDUES = 2;

// ---------- 3. Variables ----------
int indexNoir = 0;                    // la sonde n° 0 est sous la feuille noire (sauf si on intervertit)
int indexBlanc = 1;
float temperatureNoir = 0.0, temperatureBlanc = 0.0;
float departNoir = 0.0, departBlanc = 0.0;      // températures de départ
bool departConnu = false;
bool conversionEnCours = false;
bool sondesPresentes = true;
bool mesureDisponible = false;
unsigned long derniereMesureMs = 0, debutConversionMs = 0, debutExperienceMs = 0, dernierChangementMs = 0;
int ecranAffiche = 0;                 // 0 = températures + albédo, 1 = montées de température
int boutonRecPrecedent = HIGH, boutonInvPrecedent = HIGH;
unsigned long dernierAppuiMs = 0;
bool redessiner = true;

// ============================================================
//  FONCTIONS "CALCUL" (faciles à tester)
// ============================================================

// De combien la feuille s'est-elle RÉCHAUFFÉE depuis le départ ?
float monteeDeTemperature(float temperatureActuelle, float temperatureDepart) {
  return temperatureActuelle - temperatureDepart;
}

// ALBÉDO de la feuille blanche, estimé par comparaison avec la feuille noire.
// Hypothèse : la feuille noire absorbe presque tout (albédo ≈ 0 %). La chaleur reçue est
// proportionnelle à la part de lumière ABSORBÉE : (1 - albédo). Donc, pour la même lumière :
//        montée du blanc / montée du noir  =  1 - albédo du blanc
//        albédo du blanc = (1 - montée du blanc / montée du noir) x 100
// Renvoie -1 si le noir n'a pas assez chauffé pour que le calcul soit fiable.
float albedoEstimePourcent(float monteeNoir, float monteeBlanc) {
  if (monteeNoir < MONTEE_MIN_NOIR) return -1.0;
  float albedo = (1.0 - monteeBlanc / monteeNoir) * 100.0;
  if (albedo < 0.0) albedo = 0.0;
  if (albedo > 100.0) albedo = 100.0;
  return albedo;
}

// À quelle surface de la nature ressemble cet albédo ? (valeurs moyennes)
const char* surfaceSimilaire(float albedo) {
  if (albedo < 0) return "?";
  if (albedo >= 75) return "Neige fraiche";
  if (albedo >= 50) return "Nuage, papier";
  if (albedo >= 30) return "Sable, beton";
  if (albedo >= 15) return "Herbe, foret";
  return "Asphalte, ocean";
}

// Une température DS18B20 est valable entre -55 et +125 °C (-127 = erreur de lecture).
bool temperatureValable(float t) {
  return t > -55.0 && t <= 125.0;
}

// ============================================================
//  FONCTIONS "MATÉRIEL"
// ============================================================

void ecrireLigne(int ligne, const char* texte) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", texte);
  ecran.setCursor(0, ligne);
  ecran.print(tampon);
}

void afficherEcran() {
  char texte[24];
  if (!sondesPresentes) {
    ecrireLigne(0, "2 sondes requis");
    ecrireLigne(1, "Verifie le bus");
    return;
  }
  if (!mesureDisponible) {
    ecrireLigne(0, "Mesure en cours");
    ecrireLigne(1, "Patiente...");
    return;
  }
  float monteeN = monteeDeTemperature(temperatureNoir, departNoir);
  float monteeB = monteeDeTemperature(temperatureBlanc, departBlanc);
  int nDix = (int)(temperatureNoir * 10 + (temperatureNoir >= 0 ? 0.5 : -0.5)), bDix = (int)(temperatureBlanc * 10 + (temperatureBlanc >= 0 ? 0.5 : -0.5));
  if (ecranAffiche == 0) {
    snprintf(texte, sizeof(texte), "N:%d.%d  B:%d.%d", nDix / 10, abs(nDix % 10), bDix / 10, abs(bDix % 10));
    ecrireLigne(0, texte);
    float albedo = albedoEstimePourcent(monteeN, monteeB);
    if (albedo < 0) snprintf(texte, sizeof(texte), "Albedo ? attends");
    else snprintf(texte, sizeof(texte), "Albedo ~%d %%", (int)(albedo + 0.5));
    ecrireLigne(1, texte);
  } else {
    int mnDix = (int)(monteeN * 10 + (monteeN >= 0 ? 0.5 : -0.5)), mbDix = (int)(monteeB * 10 + (monteeB >= 0 ? 0.5 : -0.5));
    snprintf(texte, sizeof(texte), "Noir  %+d.%d C", mnDix / 10, abs(mnDix % 10));
    ecrireLigne(0, texte);
    snprintf(texte, sizeof(texte), "Blanc %+d.%d C", mbDix / 10, abs(mbDix % 10));
    ecrireLigne(1, texte);
  }
}

void recommencer(unsigned long maintenantMs) {
  departConnu = false;
  mesureDisponible = false;
  debutExperienceMs = maintenantMs;
  derniereMesureMs = 0;
  redessiner = true;
  Serial.println("Experience (re)lancee : les temperatures actuelles servent de depart.");
}

// ============================================================
//  PROGRAMME PRINCIPAL
// ============================================================

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BOUTON_RECOMMENCER, INPUT_PULLUP);
  pinMode(PIN_BOUTON_INTERVERTIR, INPUT_PULLUP);
  sondes.begin();
  sondes.setWaitForConversion(false);          // on ne bloque pas le programme pendant la mesure
  ecran.init();
  ecran.backlight();
  sondesPresentes = (sondes.getDeviceCount() >= NB_SONDES_ATTENDUES);
  if (!sondesPresentes) Serial.println("Il faut 2 sondes DS18B20 sur le meme bus !");
  recommencer(millis());
  derniereMesureMs = 0;
  afficherEcran();
}

void loop() {
  unsigned long maintenantMs = millis();

  // Boutons (appuyé = LOW).
  int recommence = digitalRead(PIN_BOUTON_RECOMMENCER);
  int intervertit = digitalRead(PIN_BOUTON_INTERVERTIR);
  if (maintenantMs - dernierAppuiMs >= ANTI_REBOND_MS) {
    if (recommence == LOW && boutonRecPrecedent == HIGH) {
      dernierAppuiMs = maintenantMs;
      recommencer(maintenantMs);
    } else if (intervertit == LOW && boutonInvPrecedent == HIGH) {
      dernierAppuiMs = maintenantMs;
      int temp = indexNoir; indexNoir = indexBlanc; indexBlanc = temp;      // on échange les deux sondes
      Serial.println("Sondes inversees : la sonde 0 / 1 est maintenant sous l'autre feuille.");
      recommencer(maintenantMs);
    }
  }
  boutonRecPrecedent = recommence;
  boutonInvPrecedent = intervertit;

  // 1. ATTENTE puis 2. ACTION : on demande une mesure toutes les 5 s, puis on la lit 800 ms plus tard.
  if (!conversionEnCours && maintenantMs - derniereMesureMs >= PERIODE_MESURE_MS) {
    sondes.requestTemperatures();
    conversionEnCours = true;
    debutConversionMs = maintenantMs;
    derniereMesureMs = maintenantMs;
  }
  if (conversionEnCours && maintenantMs - debutConversionMs >= TEMPS_CONVERSION_MS) {
    conversionEnCours = false;
    float tN = sondes.getTempCByIndex(indexNoir);
    float tB = sondes.getTempCByIndex(indexBlanc);
    sondesPresentes = temperatureValable(tN) && temperatureValable(tB);
    if (sondesPresentes) {
      // 3. TRAITEMENT
      temperatureNoir = tN;
      temperatureBlanc = tB;
      if (!departConnu) { departNoir = tN; departBlanc = tB; departConnu = true; }
      mesureDisponible = true;
      // 4. RÉSULTAT
      float monteeN = monteeDeTemperature(temperatureNoir, departNoir);
      float monteeB = monteeDeTemperature(temperatureBlanc, departBlanc);
      float albedo = albedoEstimePourcent(monteeN, monteeB);
      Serial.print("t = "); Serial.print((maintenantMs - debutExperienceMs) / 60000UL); Serial.print(" min | noir ");
      Serial.print(temperatureNoir, 1); Serial.print(" C (+"); Serial.print(monteeN, 1); Serial.print(") | blanc ");
      Serial.print(temperatureBlanc, 1); Serial.print(" C (+"); Serial.print(monteeB, 1); Serial.print(") | ");
      if (albedo < 0) Serial.println("albedo : en attente de chauffe");
      else { Serial.print("albedo ~ "); Serial.print(albedo, 0); Serial.print(" % (ressemble a : "); Serial.print(surfaceSimilaire(albedo)); Serial.println(")"); }
    }
    redessiner = true;
  }

  // L'écran alterne entre "températures + albédo" et "montées de température".
  if (maintenantMs - dernierChangementMs >= ALTERNANCE_MS) {
    dernierChangementMs = maintenantMs;
    ecranAffiche = 1 - ecranAffiche;
    redessiner = true;
  }
  if (redessiner) {
    redessiner = false;
    afficherEcran();
  }
}
