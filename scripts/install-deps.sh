#!/usr/bin/env bash
# ============================================================
#  Installe tout ce qu'il faut pour COMPILER les TP avec arduino-cli.
#  Idempotent : on peut le relancer sans risque (ce qui est déjà installé est ignoré).
#
#  Usage :   scripts/install-deps.sh            # Uno + bibliothèques (cas général)
#            scripts/install-deps.sh --mkr      # + carte MKR WiFi 1010 et Arduino IoT Cloud (TP 03, lourd)
#
#  La liste détaillée, avec le POURQUOI de chaque ligne, est dans docs/INSTALLATION.md.
#  Quand on ajoute une dépendance : l'ajouter ICI **et** dans docs/INSTALLATION.md.
# ============================================================
set -euo pipefail

if ! command -v arduino-cli >/dev/null 2>&1; then
  echo "arduino-cli introuvable. Sur macOS :  brew install arduino-cli" >&2
  exit 1
fi

AVEC_MKR=0
for argument in "$@"; do
  case "$argument" in
    --mkr) AVEC_MKR=1 ;;
    -h|--help) sed -n '2,12p' "$0"; exit 0 ;;
    *) echo "Option inconnue : $argument" >&2; exit 2 ;;
  esac
done

echo "==> Mise à jour de l'index des cartes et bibliothèques"
arduino-cli core update-index
arduino-cli lib update-index

# --- Cartes (cores) ---------------------------------------------------------
CARTES=("arduino:avr")                       # Arduino Uno (tous les TP sauf le 03)
if [ "$AVEC_MKR" = "1" ]; then
  CARTES+=("arduino:samd")                   # MKR WiFi 1010 (TP 03)
fi
for carte in "${CARTES[@]}"; do
  echo "==> Carte : $carte"
  arduino-cli core install "$carte"
done

# --- Bibliothèques ----------------------------------------------------------
BIBLIOTHEQUES=(
  "LiquidCrystal I2C"        # écran LCD 16x2 en I2C (la plupart des TP)
  "Servo"                    # servomoteur SG90 (TP 12, 19)
  "DHT sensor library"       # capteur DHT11 / DHT22 (TP 03, 34, 37)
  "Adafruit Unified Sensor"  # dépendance de la bibliothèque DHT
  "OneWire"                  # bus 1-Wire (sondes DS18B20)
  "DallasTemperature"        # sonde DS18B20 (TP 21, 32, 35, 36, 40)
  "Adafruit BMP280 Library"  # capteur de pression BMP280 (TP 38)
  "Adafruit BusIO"           # dépendance de la bibliothèque BMP280 (I2C)
)
if [ "$AVEC_MKR" = "1" ]; then
  BIBLIOTHEQUES+=("ArduinoIoTCloud" "Arduino_ConnectionHandler")   # Arduino IoT Cloud (TP 03)
fi
for bibliotheque in "${BIBLIOTHEQUES[@]}"; do
  echo "==> Bibliothèque : $bibliotheque"
  arduino-cli lib install "$bibliotheque"
done

echo
echo "Terminé. Vérification :  scripts/compile-all.sh"
