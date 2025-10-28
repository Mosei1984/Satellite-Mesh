# Beitrag zum ESP32 Mesh-Satelliten-Projekt

Danke, dass du helfen möchtest, dieses Projekt zu verbessern!
Bitte lies die folgenden Richtlinien, bevor du Pull Requests einreichst.

## Wie man beiträgt

Es gibt viele Möglichkeiten, zu diesem Projekt beizutragen:
- **Code beitragen**: Implementiere neue Funktionen, behebe Bugs oder verbessere den Code.
- **Dokumentation**: Verbessere die Dokumentation, füge Beispiele hinzu oder korrigiere Fehler.
- **Tests**: Erstelle oder verbessere Tests, um die Codequalität sicherzustellen.
- **Feedback**: Melde Issues oder schlage Verbesserungen vor.

## Issues melden

Wenn du einen Bug findest oder eine Verbesserung vorschlagen möchtest:
- Verwende die GitHub Issues-Seite.
- Gib eine klare Beschreibung des Problems oder der Idee.
- Füge Schritte zur Reproduktion hinzu, falls es ein Bug ist.
- Verwende Labels, um die Art des Issues zu kategorisieren (z.B. bug, enhancement, documentation).

## Sicherheitsprobleme

Wenn du ein Sicherheitsproblem entdeckst, melde es bitte nicht öffentlich. Siehe [SECURITY.md](../SECURITY.md) für detaillierte Anweisungen.

## Entwicklungsumgebung
- **Framework:** Arduino Core for ESP32 oder PlatformIO
- **Libraries:** mbedTLS (im ESP32-Core enthalten), LittleFS, esp_now.h, Preferences.h
- **Build-Umgebung:**  
  - Arduino IDE ≥ 2.2  
  - oder PlatformIO mit `platform = espressif32`

## Branching-Modell
- `main` → stabile Releases  
- `develop` → aktiver Entwicklungszweig  
- `feature/*` → neue Module  
- `fix/*` → Bugfixes  
- `docs/*` → Dokumentationsupdates

## Pull Requests
- Nutze beschreibende Commit-Messages (Deutsch oder Englisch).
- Stelle sicher, dass `README.md` und `config.h` aktuell bleiben.
- Teste deinen Code mindestens mit 2 ESP32-Geräten (1 RX, 1 Sat).
- Füge bei Änderungen an Kommunikation oder Timing ein Logfile bei.

## Code-Stil
- Einrückung: 2 Spaces
- Kommentarsprache: **Deutsch**
- Funktionsbeschreibungen über Doxygen-kompatible Kommentare
- Keine delay() in Main-Loop; verwende Scheduler/Backoff
- Konstanten in `config.h`, keine magischen Zahlen

## Tests
- Grundfunktion (JOIN/DATA/ACK) muss innerhalb 60 s sichtbar funktionieren.
- Kein dauerhafter Flash-Wear (LittleFS flush < 1/min empfohlen).
- Energieverbrauch unter 100 µA im Deep-Sleep.

## Lizenz

Dieses Projekt ist unter der MIT License lizenziert. Beiträge werden unter derselben Lizenz akzeptiert.

## Danksagungen

Danke an alle Mitwirkenden und die Community für ihre Unterstützung und Beiträge!

Besonderer Dank gilt den Bereitstellern der verwendeten Libraries und Software:
- **mbedTLS**: Für die Kryptographie-Bibliothek (ARM mbed).
- **LittleFS**: Für das Dateisystem (Arduino und Espressif).
- **ESP-NOW**: Für das Mesh-Kommunikationsprotokoll (Espressif Systems).
- **Preferences.h**: Für die nicht-flüchtige Speicherung (Espressif ESP32 Core).
- **PlatformIO**: Für die Build-Umgebung.
- **Arduino Core for ESP32**: Für die ESP32-Unterstützung.
