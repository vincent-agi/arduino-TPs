// Faux DallasTemperature.h : un capteur DS18B20 dont la température est choisie par les tests.
#ifndef MOCK_DALLAS_H
#define MOCK_DALLAS_H
#include "Arduino.h"
#include "OneWire.h"
#define DEVICE_DISCONNECTED_C -127.0
extern float mockDsTemperature;     // DEVICE_DISCONNECTED_C = capteur absent
extern float mockDsTemperature2;    // 2e sonde (index 1)
extern int mockDsNbSondes;          // nombre de sondes sur le bus (1 par défaut)
extern int mockDsNbRequetes;
class DallasTemperature {
 public:
  DallasTemperature(OneWire*) {}
  void begin() {}
  void setWaitForConversion(bool) {}
  void setResolution(int) {}
  int getDeviceCount() { return mockDsTemperature == DEVICE_DISCONNECTED_C ? 0 : mockDsNbSondes; }
  void requestTemperatures() { mockDsNbRequetes++; }
  float getTempCByIndex(int i) { return i == 0 ? mockDsTemperature : mockDsTemperature2; }
};
#endif
