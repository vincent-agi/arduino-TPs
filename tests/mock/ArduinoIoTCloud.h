// Faux ArduinoIoTCloud.h pour les tests (aucun réseau).
#ifndef MOCK_ARDUINOIOTCLOUD_H
#define MOCK_ARDUINOIOTCLOUD_H
#include "Arduino.h"
#define READ 1
#define SECONDS 1
extern int mockCloudNbProprietes;
extern int mockCloudNbUpdate;
extern bool mockCloudDemarre;
class ConnectionHandler {};
class ArduinoCloudClass {
 public:
  void setBoardId(const char*) {}
  void setSecretDeviceKey(const char*) {}
  template <typename T> void addProperty(T&, int, long, void*, float = 0) { mockCloudNbProprietes++; }
  void begin(ConnectionHandler&) { mockCloudDemarre = true; }
  void update() { mockCloudNbUpdate++; }
  void printDebugInfo() {}
};
extern ArduinoCloudClass ArduinoCloud;
#endif
