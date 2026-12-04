// Variables globales des fausses bibliothèques (DHT, ArduinoIoTCloud...).
#include "DHT.h"
#include "ArduinoIoTCloud.h"
#include "Arduino_ConnectionHandler.h"
#include "Wire.h"
#include "LiquidCrystal_I2C.h"
#include "Servo.h"
float mockDhtTemperature = 20.0;
float mockDhtHumidite = 50.0;
int mockDhtNbLectures = 0;
int mockCloudNbProprietes = 0;
int mockCloudNbUpdate = 0;
bool mockCloudDemarre = false;
ArduinoCloudClass ArduinoCloud;
FauxWire Wire;
int mockWireRegistres[14] = {0};
bool mockWireCapteurAbsent = false;
int mockWireEcritures[64] = {0};
int mockWireNbEcritures = 0;
#include "DallasTemperature.h"
float mockDsTemperature = 20.0;
int mockDsNbRequetes = 0;
