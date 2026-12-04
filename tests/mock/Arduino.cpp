// Définition des variables globales du faux Arduino (voir Arduino.h).
#include "Arduino.h"

int mockEtatBroche[MOCK_NB_BROCHES] = {0};
int mockModeBroche[MOCK_NB_BROCHES] = {0};
unsigned long mockMillis = 0;
std::string mockSerialSortie;
unsigned long mockPulseDuree = 0;
int mockNbPulseIn = 0;
int mockFrequenceTone[MOCK_NB_BROCHES] = {0};
int mockNbTone = 0;
int mockAnalogWrite[MOCK_NB_BROCHES] = {0};
FauxSerial Serial;
unsigned long (*mockPulseHook)(int, int) = nullptr;
unsigned long mockMicrosExtra = 0;
std::string mockSerialEntree;
int (*mockAnalogHook)(int) = nullptr;
