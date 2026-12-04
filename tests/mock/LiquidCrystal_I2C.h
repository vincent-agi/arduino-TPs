// Faux LiquidCrystal_I2C.h : mémorise le texte de chaque ligne de l'écran.
#ifndef MOCK_LCD_H
#define MOCK_LCD_H
#include "Arduino.h"
#include <string>
class LiquidCrystal_I2C {
 public:
  std::string lignes[4];
  int colonne = 0, ligne = 0;
  int nbClear = 0;
  int nbDebordements = 0;   // caractères écrits au-delà de la 16e colonne (à éviter !)
  LiquidCrystal_I2C(int, int, int) {}
  void init() {}
  void begin(int = 16, int = 2) {}
  void backlight() {}
  void noBacklight() {}
  void clear() { for (auto& l : lignes) l.clear(); colonne = ligne = 0; nbClear++; nbDebordements = 0; }
  void setCursor(int c, int l) { colonne = c; ligne = l; }
  void write(int) {}
  void createChar(int, unsigned char*) {}
  void ecrire(const std::string& t) {
    if (ligne > 3) return;
    std::string& L = lignes[ligne];
    if ((int)L.size() < colonne) L.resize(colonne, ' ');
    for (size_t i = 0; i < t.size(); i++) {
      if (colonne + (int)i >= 16) { nbDebordements++; break; }   // l'écran fait 16 colonnes
      if (colonne + i < L.size()) L[colonne + i] = t[i]; else L.push_back(t[i]);
    }
    colonne += (int)t.size();
  }
  void print(const char* t) { ecrire(t); }
  void print(int n) { ecrire(std::to_string(n)); }
  void print(long n) { ecrire(std::to_string(n)); }
  void print(unsigned long n) { ecrire(std::to_string(n)); }
  void print(char c) { ecrire(std::string(1, c)); }
  void print(double n, int d = 2) { char b[32]; snprintf(b, sizeof(b), "%.*f", d, n); ecrire(b); }
};
#endif
