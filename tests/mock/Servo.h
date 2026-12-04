// Faux Servo.h : mémorise l'angle demandé.
#ifndef MOCK_SERVO_H
#define MOCK_SERVO_H
#include "Arduino.h"
class Servo {
 public:
  int angle = -1;
  int broche = -1;
  bool attache = false;
  void attach(int b) { broche = b; attache = true; }
  void detach() { attache = false; }
  void write(int a) { angle = a; }
  int read() { return angle; }
};
#endif
