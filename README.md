# ESP32 Mesh-Satelliten Netzwerk

[![MIT License](https://img.shields.io/badge/License-MIT-green.svg)](https://choosealicense.com/licenses/mit/)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-3.6.0-blue.svg)](https://platformio.org/)

Dezentrales Sensornetz mit ESP-NOW und Store-&-Forward-Funktionalität. Unterstützt 1–10 Satelliten, die als Sensor, Datenspeicher und Relay fungieren. Robuster Betrieb auch ohne RX, mit persistenter Speicherung (LittleFS), Wake-Zeitsynchronisation und sicherem Onboarding per PSK/HMAC.

## Features

- **Dezentrales ESP-NOW Mesh**: Alle Knoten sind gleichberechtigt.
- **Store-&-Forward**: Datenpersistenz und Relay-Funktionalität.
- **Autarker Betrieb**: Funktioniert ohne RX; späterer Reconnect möglich.
- **Sicherheit**: PSK + HMAC-SHA256, Replay-Schutz.
- **Synchronisation**: Next-Wake-Time mit Guard-Zeiten.

## Installation

### Voraussetzungen
- Arduino IDE ≥ 2.2 oder PlatformIO
- ESP32-WROOM/WROVER Module

### Build & Flash
1. Repository klonen: `git clone https://github.com/yourusername/esp32-mesh-satellite.git`
2. PlatformIO: Öffne in VS Code, baue und flashe.
3. Arduino IDE: Importiere `src/` als Sketch.

Konfiguriere Parameter in `config.h`.

## Verwendung

- Satelliten starten automatisch und suchen nach Peers via HELLO.
- Daten werden gesammelt, persistiert und weitergeleitet.
- RX sammelt Daten via ACK-gestütztem Download.

## Dokumentation

Ausführliche Dokumentation in [`docs/`](./docs/):
- [Projektübersicht](./docs/README.md)
- [Beitragen](./docs/CONTRIBUTING.md)
- [Verhaltenskodex](./docs/CODE_OF_CONDUCT.md)

## Tests

- Grundfunktionen: JOIN/DATA/ACK innerhalb 60s sichtbar.
- Energie: < 100 µA im Deep-Sleep.

## Lizenz

Dieses Projekt ist unter der MIT License lizenziert.

## Beitragen

Siehe [CONTRIBUTING.md](./docs/CONTRIBUTING.md) für Richtlinien.

## Kontakt

Für Fragen oder Issues: [GitHub Issues](https://github.com/yourusername/esp32-mesh-satellite/issues)
