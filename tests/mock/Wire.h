// Faux Wire.h (bus I2C) pour les tests : un capteur "MPU-6050" simulé répond à la lecture des registres.
#ifndef MOCK_WIRE_H
#define MOCK_WIRE_H
#include "Arduino.h"
extern int mockWireRegistres[14];      // les 14 octets que le capteur renvoie (accel, temp, gyro)
extern bool mockWireCapteurAbsent;     // true = personne ne répond sur le bus
extern int mockWireEcritures[64];      // tout ce que le croquis a écrit
extern int mockWireNbEcritures;
struct FauxWire {
  int position = 0, restant = 0;
  void begin() {}
  void beginTransmission(int) {}
  void write(int octet) { if (mockWireNbEcritures < 64) mockWireEcritures[mockWireNbEcritures++] = octet; }
  int endTransmission(bool = true) { return mockWireCapteurAbsent ? 2 : 0; }
  int requestFrom(int, int quantite, bool = true) {
    if (mockWireCapteurAbsent) { restant = 0; return 0; }
    position = 0; restant = quantite > 14 ? 14 : quantite; return restant;
  }
  int available() { return restant; }
  int read() { if (restant <= 0) return -1; restant--; return mockWireRegistres[position++] & 0xFF; }
};
extern FauxWire Wire;
#endif
