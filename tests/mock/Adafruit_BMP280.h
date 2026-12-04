// Faux Adafruit_BMP280.h : capteur de pression simulé.
#ifndef MOCK_BMP280_H
#define MOCK_BMP280_H
#include "Arduino.h"
extern bool mockBmpPresent;
extern float mockBmpPressionPa;
extern float mockBmpTemperature;
class Adafruit_BMP280 {
 public:
  bool begin(int = 0x76) { return mockBmpPresent; }
  float readPressure() { return mockBmpPressionPa; }        // en pascals
  float readTemperature() { return mockBmpTemperature; }    // en degrés Celsius
};
#endif
