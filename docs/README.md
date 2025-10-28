# ESP32 Mesh-Satelliten Netzwerk (ESP-NOW, Store-&-Forward)

> Dezentrales Sensornetz mit 1–10 Satelliten (alle relaying-fähig) und optionalem RX, robust bei RX-Ausfall, mit persistenter Speicherung (LittleFS), Wake-Zeitsynchronisation und sicherem Onboarding per PSK/HMAC.  

**Dokumentation:** Siehe ausführliche PDF mit Deckblatt & Inhaltsverzeichnis:  
- [`docs/ESP32_Mesh_Software_Planung_GitHub.pdf`](./ESP32_Mesh_Software_Planung_GitHub.pdf)

---

## Inhaltsverzeichnis
- [Ziele & Überblick](#ziele--überblick)
- [Funktionen (Feature-Set)](#funktionen-feature-set)
- [Architektur](#architektur)
- [Nachrichten & Protokoll](#nachrichten--protokoll)
- [Sicherheit (PSK/HMAC, Replay-Schutz)](#sicherheit-pskhmac-replay-schutz)
- [Timing & Next-Wake-Synchronisation](#timing--next-wake-synchronisation)
- [Speicherpolitik (LittleFS, Summaries, FIFO)](#speicherpolitik-littlefs-summaries-fifo)
- [Onboarding & Peer-Synchronisation](#onboarding--peer-synchronisation)
- [Abhängigkeiten & Bibliotheken](#abhängigkeiten--bibliotheken)
- [Projektstruktur](#projektstruktur)
- [Build & Flash (Arduino IDE / PlatformIO)](#build--flash-arduino-ide--platformio)
- [Konfiguration (Parameter, Policies)](#konfiguration-parameter-policies)
- [Dateiformate & JSON-Schemata](#dateiformate--json-schemata)
- [USB/Web-Download & Service-Kommandos](#usbweb-download--service-kommandos)
- [Test-Plan & Abnahmekriterien](#test-plan--abnahmekriterien)
- [Energieprofil & Duty-Cycle](#energieprofil--duty-cycle)
- [Wartung, PSK-Rotation & Recovery](#wartung-psk-rotation--recovery)
- [Lizenz](#lizenz)

---

## Ziele & Überblick
- **Dezentrales ESP-NOW Mesh**: alle Satelliten agieren als **Sensor**, **Datenspeicher** und **Relay**.
- **Store-&-Forward**: Daten werden persistiert, über Relays zum RX transportiert und erst nach **ACK** gelöscht.
- **Autarker Betrieb**: Bei RX-Ausfall läuft das Mesh weiter; späterer RX-Reconnect triggert priorisierten Upload.
- **Skalierung**: 1–10 aktive Satelliten (Reserve in Peer-DB möglich).
- **Sicherheit**: PSK + HMAC-SHA256, Nonce + Zeitfenster gegen Replay, PSK-Rotation.
- **Synchronisation**: Next-Wake-Time, Guard-Zeit, Slotting zur Treff-Wahrscheinlichkeit bei Deep-Sleep-Betrieb.

---

## Funktionen (Feature-Set)
- **ESP-NOW Unicast/Broadcast** für HELLO / JOIN / PEER_SYNC / DATA / ACK.
- **Dezentrales Onboarding**: Jeder genehmigte Knoten kann neue Knoten prüfen (PSK/HMAC) und freigeben.
- **Peer-DB** (MAC-Tabelle) mit Status (`approved|pending|revoked|blocked`), Lease, Capabilities.
- **Persistenz (LittleFS)**: Rohdaten (RAW), Weiterleitungsdaten (FWD), Summaries (15m/60m), Metadaten.
- **Speichergrenzen**: 80 % → Summaries; 90 % → Backpressure, FIFO, Sampling-Reduktion.
- **Timing**: Superframe, Listen-Phase, HELLO-Bursts (mit Jitter), DATA/ACK-Fenster.
- **ACK-Handling**: Reverse-Path (falls prevHop bekannt) + optional Broadcast-ACK als Fallback.
- **Download**: USB-CDC Service-Kommandos; optional Web-UI (HTTP) oder USB-Mass-Storage (S2/S3).

---

## Architektur
- **Kommunikation:** ESP-NOW (IEEE 802.11-basiert, ohne WiFi-Association), feste Kanalwahl empfohlen.
- **Rollen:** *RX (Zeit-Master, großes Listenfenster)* und *Satelliten (gleichberechtigte Peers)*.
- **Relaying:** Alle Satelliten speichern **eigene** und **fremde** Datensätze (Dedup, TTL), leiten mit TTL↓ weiter.
- **ACK-Fluss:** Rückweg via `prevHop` (gespeichert bei Empfang), Fallback: Broadcast-ACK mit kleinem TTL.
- **Speicher:** LittleFS, robuste File-Namen & Index/Manifeste, Summaries zur Platzersparnis.
- **Sync:** next_wake_unix_ms + sf_period_ms + guard_ms + listen_len_ms, sanftes Nachziehen (α-Filter).

---

## Nachrichten & Protokoll
**Typen:**
- `HELLO`: Präsenz, Timing, Features, HMAC.
- `JOIN_REQ`: `{origin_id, mac_hash, device_serial, capabilities, nonce, epoch_ms, psk_version} + HMAC`.
- `JOIN_ACK`: `{status, lease_s, policy_flags, channel?} + HMAC`.
- `PEER_SYNC`: komprimierte Peer-DB-Deltas (Version, Diffs) + HMAC.
- `DATA`: `{type, origin, seq, ttl, payload_len, payload} + HMAC`.
- `ACK`: `{type, origin, seq} + HMAC`.
- `ADMIN` (optional): `REVOKE`, `SET_RATE`, `REQUEST_SUMMARY`, … + HMAC.

**Deduplizierung:** `(origin, seq)`-Cache je Node (LRU, z. B. die letzten N IDs pro Origin).  
**TTL:** bei jedem Hop dekrementieren; bei `ttl==0` nicht weiterleiten (aber ggf. für GC behalten).

---

## Sicherheit (PSK/HMAC, Replay-Schutz)
- **PSK (32 Bytes)** für HMAC-SHA256; über alle sicherheitsrelevanten Felder + `nonce` + `epoch_ms`.  
- **Replay-Schutz:** Nonce-Cache pro Sender + Zeitfensterprüfung (z. B. ±2 min).  
- **PSK-Rotation:** `psk_version` + „Dual-Accept“-Fenster (alt+neu) bis `next_valid_from`.  
- **Revocation:** `state=revoked|blocked` hat Vorrang; per PEER_SYNC mit Prioritätsflag verteilt.

> Hinweis: HMAC-Funktionen sind in der ESP32-Toolchain via **mbedTLS** verfügbar; ESP32 Arduino Core bringt mbedTLS mit.

---

## Timing & Next-Wake-Synchronisation
- **Superframe** `T`: 60–120 s (RC) oder 300 s (mit 32 kHz-Quarz).  
- **Phasen** pro Wake: `Listen (L)` → `HELLO (H)` → `DATA/ACK (D)` → Sleep.
- **Guard-Zeit:** kompensiert Drift (z. B. 150–200 ms mit Quarz; 6–8 s mit RC bei T≈60–120 s).  
- **Sanftes Nachziehen:** `my_next_wake += α * (peer_next_wake - my_next_wake)` (α≈0.4–0.5).  
- **Slotting:** `slot_idx = hash(origin_id) % S` (z. B. S=10), reduziert TX-Kollisionen.  
- **RX-Strategie:** längeres Listenfenster (z. B. 30–60 s je 2–5 min), Kanal-Fixierung.

---

## Speicherpolitik (LittleFS, Summaries, FIFO)
- **< 80 %:** RAW normal speichern.  
- **80–90 %:** Hintergrund-Summarizing (15m → avg/min/max/stddev/count, optional 60m-Aggregate), Löschung beteiligter RAW.  
- **≥ 90 %:** Backpressure (Sampling ↓), FIFO der ältesten RAW je Origin **nur wenn** bereits in Summaries enthalten.  
- **Priorität Upload:** Summaries → neue RAW → ältere RAW.  
- **Metadaten:** `/meta/index.json` (Füllstand, letzte ACKs, Backpressure-Status).

---

## Onboarding & Peer-Synchronisation
- **JOIN_REQ** wird von jedem genehmigten Knoten geprüft (HMAC, Nonce, Zeit).  
- **JOIN_ACK(approved)**: Peer sofort in ESP-NOW (`esp_now_add_peer`) + Lease setzen.  
- **Peer-DB** (LittleFS + RAM): `mac`, `origin_id`, `first_seen`, `last_seen`, `state`, `lease_until`, `capabilities`, `psk_version`, `trust_score`.  
- **PEER_SYNC**: Verteilung von Deltas (`table_version`, `deltas`); Konflikte durch höhere Version oder jüngeres `last_seen` lösen.  
- **Quorum-Light:** ≥2 Peers melden `approved` ⇒ übernehmen; `revoked` überschreibt stets.

---

## Abhängigkeiten & Bibliotheken
> Getestet/gedacht für ESP32-WROOM/WROVER; RX kann identische Hardware sein.  

- **Arduino Core for ESP32** (enthält `WiFi.h`, `esp_now.h`, `Preferences.h`, mbedTLS, etc.).  
- **LittleFS** für persistente Speicherung (über `LittleFS.h`).  
- **(Optional) USB-MSC**: Für ESP32-S2/S3 als Mass-Storage-Device (als Alternative zu USB-CDC).  
- **(Optional) HTTP-Server**: Web-UI/Download (z. B. `WebServer` oder `ESPAsyncWebServer`).

> Hinweis: ESP-NOW Paketgrößen (~250 Bytes max Nutzlast) beachten → ggf. **Chunking** für größere Payloads.

---

## Projektstruktur
