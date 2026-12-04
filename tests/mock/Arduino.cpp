// Définition des variables globales du faux Arduino (voir Arduino.h).
#include "Arduino.h"

int mockEtatBroche[MOCK_NB_BROCHES] = {0};
int mockModeBroche[MOCK_NB_BROCHES] = {0};
unsigned long mockMillis = 0;
std::string mockSerialSortie;
FauxSerial Serial;
