// ============================================================
//  Faux "Arduino.h" pour tester les croquis (.ino) sur ordinateur.
//  Il imite juste assez de fonctions pour que le code compile
//  et qu'on puisse simuler boutons, temps et LED dans les tests.
//  Ce fichier n'est PAS utilisé par l'IDE Arduino.
// ============================================================
#ifndef MOCK_ARDUINO_H
#define MOCK_ARDUINO_H

#include <cstdlib>
#include <cstdio>
#include <string>
#include <cmath>

// ---- Constantes Arduino ----
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define A0 14
#define A1 15
#define A2 16
#define A3 17
#define A4 18
#define A5 19

typedef unsigned char byte;
#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif

// ---- État simulé de la carte (modifiable par les tests) ----
const int MOCK_NB_BROCHES = 20;
extern int mockEtatBroche[MOCK_NB_BROCHES];  // niveau lu / écrit sur chaque broche
extern int mockModeBroche[MOCK_NB_BROCHES];  // INPUT / OUTPUT / INPUT_PULLUP
extern unsigned long mockMillis;             // horloge simulée
extern std::string mockSerialSortie;
extern unsigned long mockPulseDuree;         // durée (µs) renvoyée par pulseIn (0 = pas d'écho)
extern std::string mockSerialEntree;         // ce que l'élève "tape" dans le moniteur série (lu par Serial.read)
extern unsigned long mockMicrosExtra;        // microsecondes en plus des millisecondes (précision fine)
extern int mockNbPulseIn;                    // nombre d'appels à pulseIn
extern int mockFrequenceTone[MOCK_NB_BROCHES]; // fréquence jouée par tone() (0 = silence)
extern int mockNbTone;                       // nombre d'appels à tone()
extern int mockAnalogWrite[MOCK_NB_BROCHES]; // dernière valeur PWM         // tout ce qui est "affiché" sur le moniteur série

// ---- Fonctions Arduino simulées ----
inline void pinMode(int broche, int mode) { mockModeBroche[broche] = mode; }
inline void digitalWrite(int broche, int niveau) { mockEtatBroche[broche] = niveau; }
inline int digitalRead(int broche) { return mockEtatBroche[broche]; }
extern int (*mockAnalogHook)(int broche);   // si défini : génère le signal analogique (sinusoïde, bruit...)
inline int analogRead(int broche) { if (mockAnalogHook) return mockAnalogHook(broche); return mockEtatBroche[broche]; }
inline void analogWrite(int broche, int valeur) { mockAnalogWrite[broche] = valeur; }
extern unsigned long (*mockPulseHook)(int broche, int niveau);   // si défini : calcule la durée selon l'état des broches
inline unsigned long pulseIn(int broche, int niveau, unsigned long = 1000000UL) {
  mockNbPulseIn++;
  if (mockPulseHook) return mockPulseHook(broche, niveau);
  return mockPulseDuree;
}
inline void delayMicroseconds(unsigned int) {}
inline void tone(int broche, unsigned int frequence, unsigned long = 0) { mockFrequenceTone[broche] = frequence; mockNbTone++; }
inline void noTone(int broche) { mockFrequenceTone[broche] = 0; }
inline unsigned long millis() { return mockMillis; }
inline unsigned long micros() { return mockMillis * 1000UL + mockMicrosExtra; }
inline void delay(unsigned long ms) { mockMillis += ms; }
inline void randomSeed(unsigned long graine) { srand((unsigned int)graine); }
// Comme sur Arduino : tire un entier dans [mini ; maxi[ (maxi exclu)
inline long random(long mini, long maxi) { return mini + rand() % (maxi - mini); }
inline long random(long maxi) { return rand() % maxi; }
inline long map(long x, long inMin, long inMax, long outMin, long outMax) {
  return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}
inline long constrain(long x, long a, long b) { return x < a ? a : (x > b ? b : x); }

// ---- Faux moniteur série ----
struct FauxSerial {
  void begin(long) {}
  int available() { return (int)mockSerialEntree.size(); }
  int read() { if (mockSerialEntree.empty()) return -1; int c = (unsigned char)mockSerialEntree[0]; mockSerialEntree.erase(0, 1); return c; }
  void print(char c) { mockSerialSortie += c; }
  void print(const char* t) { mockSerialSortie += t; }
  void print(int n) { mockSerialSortie += std::to_string(n); }
  void print(long n) { mockSerialSortie += std::to_string(n); }
  void print(unsigned long n) { mockSerialSortie += std::to_string(n); }
  void print(double n, int decimales = 2) {
    char tampon[32];
    snprintf(tampon, sizeof(tampon), "%.*f", decimales, n);
    mockSerialSortie += tampon;
  }
  void println() { mockSerialSortie += "\n"; }
  void println(char c) { print(c); println(); }
  void println(const char* t) { print(t); println(); }
  void println(int n) { print(n); println(); }
  void println(long n) { print(n); println(); }
  void println(unsigned long n) { print(n); println(); }
  void println(double n, int decimales = 2) { print(n, decimales); println(); }
};
extern FauxSerial Serial;

// ---- Fonctions du croquis, déclarées pour les tests ----
void setup();
void loop();

#endif
