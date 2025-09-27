# ESP32 TFT Encoder MD10C Demo

Dieses Projekt enthält eine vollständige PlatformIO Firmware für ein ESP32 DevKit,
das einen VL53L1X Time-of-Flight-Sensor, ein 1.77" ST7735-TFT, einen KY-040
Drehencoder und einen Cytron MD10C R3 Motortreiber kombiniert. Die Anwendung
steuert eine Pumpe, die eine "Wurst" in einem Zylinder anhand von Tiefenvorgaben
positioniert.

## Features

- Menüführung (RUN, MANUAL, SETTINGS) über TFT in Hochformat und Drehencoder
  mit Kurz-/Langdruck und Drehen.
- VL53L1X Distanzmessung mit Moving-Median-Filter und Kalibrierfunktion.
- Programmgesteuerter Ablauf mit Sequenzen von Ziel-Tiefen und PWM-Werten.
- Manueller Betrieb mit Closed-Loop (Tiefe) und Open-Loop (PWM) Modi inklusive
  Hysterese, Rampe und Richtungsauswahl.
- Persistente Konfiguration (Cylinderhöhe, Hysterese, PWM-Parameter, Filter,
  Timeout-Faktor) im ESP32-NVS.
- LEDC PWM-Ansteuerung des MD10C bei 20 kHz, inklusive Mindest-PWM je Richtung.
- Serielle Diagnoseausgaben (115200 Baud).

## PlatformIO Setup

Erforderliche Bibliotheken werden automatisch über `platformio.ini` eingebunden:

- `adafruit/Adafruit GFX Library`
- `adafruit/Adafruit ST7735 and ST7789 Library`
- `pololu/VL53L1X`

### Build & Upload

```bash
pio run
pio run --target upload
pio device monitor
```

## Dateistruktur

- `src/main.cpp` – Initialisierung, Hauptloop.
- `src/ui/*` – Bildschirm- und Widget-Logik.
- `src/hw/*` – Hardwareabstraktionen für Sensor, PWM, Encoder.
- `src/logic/*` – Regelung und Program Engine.
- `src/sys/Config.*` – NVS-Konfigurationsspeicher.

## Hinweise

- GPIO0 (Encoder DT) ist ein ESP32-Strapping-Pin. Sicherstellen, dass er beim
  Booten auf HIGH gehalten wird (Pull-up).
- Bei Sensorfehlern oder Timeouts wird der Motor gestoppt und der Status im UI
  auf ERR gesetzt.
- Eine lange Encoder-Betätigung stoppt laufende Aktionen, ein erneuter langer
  Druck ohne aktive Bewegung wechselt im Manual-Menü den Modus; ein zweiter
  schneller langer Druck kehrt zum Hauptmenü zurück.

