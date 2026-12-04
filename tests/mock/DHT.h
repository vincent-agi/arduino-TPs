// Faux DHT.h (bibliothèque "DHT sensor library" d'Adafruit) pour les tests.
#ifndef MOCK_DHT_H
#define MOCK_DHT_H
#include "Arduino.h"
#define DHT11 11
#define DHT22 22
extern float mockDhtTemperature;   // valeur renvoyée par readTemperature (NAN = erreur)
extern float mockDhtHumidite;      // valeur renvoyée par readHumidity (NAN = erreur)
extern int mockDhtNbLectures;
class DHT {
 public:
  DHT(int, int) {}
  void begin() {}
  float readTemperature() { mockDhtNbLectures++; return mockDhtTemperature; }
  float readHumidity() { return mockDhtHumidite; }
};
#endif
