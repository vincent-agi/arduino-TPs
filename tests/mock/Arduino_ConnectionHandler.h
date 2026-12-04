// Faux Arduino_ConnectionHandler.h pour les tests.
#ifndef MOCK_CONNECTIONHANDLER_H
#define MOCK_CONNECTIONHANDLER_H
#include "ArduinoIoTCloud.h"
class WiFiConnectionHandler : public ConnectionHandler {
 public:
  WiFiConnectionHandler(const char*, const char*) {}
};
#endif
