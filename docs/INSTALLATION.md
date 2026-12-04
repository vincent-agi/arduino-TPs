# Installation et dépendances

Tout ce qui est installé sur la machine pour **compiler** les TP, **pourquoi**, et comment le réinstaller d'un coup.

```bash
scripts/install-deps.sh          # Uno + bibliothèques (cas général)
scripts/install-deps.sh --mkr    # + MKR WiFi 1010 et Arduino IoT Cloud (TP 03, ~ 1 Go)
scripts/compile-all.sh           # vérifie que tous les TP compilent
make test                        # tests unitaires sur ordinateur (aucune installation Arduino requise)
```

Les **tests** (`make test`) n'utilisent que `g++`/`make` : aucune bibliothèque Arduino n'est nécessaire (tout est simulé dans `tests/mock/`).
Seule la **compilation réelle** (`scripts/compile-all.sh`) a besoin de ce qui suit.

## Outil

| Outil | Installation | Pourquoi |
|---|---|---|
| `arduino-cli` | `brew install arduino-cli` (macOS) | compiler les `.ino` avec le vrai compilateur AVR, comme l'IDE Arduino. Il n'est pas installé par le script : c'est le seul prérequis. |

## Cartes (cores)

| Carte | Installée par | Pourquoi |
|---|---|---|
| `arduino:avr` | toujours | Arduino **Uno** : cible de tous les TP (compilateur `avr-gcc`, fichiers de la carte). |
| `arduino:samd` | `--mkr` seulement | Arduino **MKR WiFi 1010** : uniquement pour le **TP 03** (station météo connectée). Optionnel car lourd. |

## Bibliothèques

| Bibliothèque | TP concernés | Pourquoi |
|---|---|---|
| `LiquidCrystal I2C` | 05, 08, 09, 11, 12, 15, 16, 17, 20, 22, 23, 24, 25 et 26 à 44 (sauf 27 et 37 pour les écrans sans LCD : 27 n'en a pas) | piloter l'écran LCD 16×2 via le bus I2C (2 fils seulement : SDA, SCL). |
| `Servo` | 12, 19 | piloter un servomoteur SG90. N'est **pas** incluse dans le cœur `arduino:avr` : l'IDE graphique la fournit, `arduino-cli` non. |
| `DHT sensor library` | 03, 34, 37 | lire le capteur de température/humidité DHT11/DHT22. |
| `Adafruit Unified Sensor` | 03, 34, 37 | dépendance obligatoire de la bibliothèque DHT. |
| `OneWire` | 21, 32, 35, 36, 40 | bus 1-Wire utilisé par la sonde DS18B20. |
| `DallasTemperature` | 21, 32, 35, 36, 40 | lire la sonde de température DS18B20 (par-dessus `OneWire`). |
| `Adafruit BMP280 Library` | 38 | lire le capteur de pression/température BMP280 (baromètre, altitude). Choisie parce que le BMP280 demande un étalonnage compliqué (coefficients internes) : mieux vaut une bibliothèque éprouvée qu'un code illisible pour des élèves. |
| `Adafruit BusIO` | 38 | dépendance obligatoire de la bibliothèque BMP280 (communication I2C/SPI). |
| `ArduinoIoTCloud` | 03 (`--mkr`) | connexion à Arduino IoT Cloud. |
| `Arduino_ConnectionHandler` | 03 (`--mkr`) | gestion du Wi-Fi pour Arduino IoT Cloud. |

**Sans bibliothèque (volontairement)** : MPU-6050 (TP 10, 33, 39, via `Wire`), Pulse Sensor (TP 23), MAX4466 (TP 43), capteurs analogiques (LDR, MQ, UV, turbidité…), capteurs Hall / reed / infrarouges / PIR (TP 26, 29, 30, 41, 42, 44), potentiomètres, boutons et LED. On lit les registres ou les broches directement, avec des commentaires : c'est plus pédagogique et il n'y a rien à installer.

## Historique des installations faites sur cette machine

| Quand | Quoi | Pourquoi |
|---|---|---|
| 2026-12 | `arduino:avr`, `LiquidCrystal I2C`, `DHT sensor library`, `Adafruit Unified Sensor`, `OneWire`, `DallasTemperature` | compiler les TP 01 à 25 |
| 2026-12 | `Servo` | `Servo.h` introuvable pour les TP 12 et 19 |
| 2026-12 | `Adafruit BMP280 Library`, `Adafruit BusIO` | TP 38 (baromètre) : installés par `arduino-cli lib install "Adafruit BMP280 Library"` (BusIO vient en dépendance) |
| — | `arduino:samd`, `ArduinoIoTCloud`, `Arduino_ConnectionHandler` | **non installés** (demande explicite : TP 03 non compilé). Disponibles via `--mkr`. |

## Quand on ajoute un TP qui demande une nouvelle bibliothèque

1. L'installer : `arduino-cli lib install "Nom exact"`.
2. L'ajouter dans `scripts/install-deps.sh` (tableau `BIBLIOTHEQUES`).
3. Ajouter une ligne dans les tableaux ci-dessus **avec le pourquoi**, et dans l'historique.
4. Ajouter un faux `.h` dans `tests/mock/` pour que `make test` continue de fonctionner sans la vraie bibliothèque.
