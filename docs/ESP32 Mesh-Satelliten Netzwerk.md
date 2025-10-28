ESP32 Mesh-Satelliten Netzwerk – Erweiterte Software-Planungsdokumentation

Version: 1.2
Autor: Projektteam HoferTecSat
Stand: Oktober 2025

🛰️ Projektüberblick

Dieses Dokument beschreibt die vollständige Architektur, Kommunikationslogik und Sicherheitsmechanismen eines ESP32-basierten Mesh-Satellitensystems auf Basis von ESP-NOW.
Alle Satelliten sind gleichberechtigt, relay-fähig und können autark Daten erfassen, speichern, weiterleiten und synchronisiert schlafen.
Der RX dient als zentraler Master-Knoten mit erweitertem Empfangs- und Kontrollfenster.
Ziel ist ein selbstheilendes, energieeffizientes und ausfallsicheres Sensornetz.

📖 Inhaltsverzeichnis

Systemüberblick & Ziele

Architektur & Kommunikationsmodell

Protokollstruktur & Nachrichtentypen

Sicherheitsdesign (PSK/HMAC, Replay, Rotation)

Timing, Synchronisation & Duty-Cycle

Speicher- und Datenmanagement

Dezentrales Onboarding & Peer-Verwaltung

RX-Offline-Betrieb, Recovery & Priorisierung

Service-Interfaces (USB, Web, Serial)

Teststrategie & Validierung

Parameter, Defaults & Empfehlungen

Grenzen, Risiken & Zukunftsausblick

1. Systemüberblick & Ziele

Das Mesh-Satellitennetz besteht aus 1–10 autonomen ESP32-Knoten (Satelliten) und einem zentralen RX-Knoten.

Ziele:

Dezentrale Datenerfassung mit minimalem Energieverbrauch

Store-&-Forward mit garantierter Zustellung (ACK-basiert)

Robuster Betrieb bei RX-Ausfall durch persistente Speicherung (LittleFS)

Selbstheilende Synchronisation durch Next-Wake-Time

Sicherheit durch PSK/HMAC und Replay-Schutz

2. Architektur & Kommunikationsmodell

Satelliten: Sensoren, Relays und lokale Speicher

RX: Listener, Zeit-Master, Downlink für ACKs und Policies

Kommunikation: ESP-NOW (IEEE 802.11 PHY, keine Association)

Relaying: Alle Daten tragen TTL, werden bis ACK weitergereicht

Speicherschichten: RAW → SUMMARY → INDEX

Modulstruktur:

radio.cpp → ESP-NOW Setup, Callbacks

proto.cpp → Nachrichtencodierung

security.cpp → PSK, HMAC, Nonce, Replay

timing.cpp → Wake, Guard, Slotting

storage.cpp → LittleFS, GC, Index

peers.cpp → Peer-DB, Sync, Quorum

scheduler.cpp → Duty-Cycle, Zustandsautomat

3. Protokollstruktur & Nachrichtentypen

HELLO: Präsenz, Zeit, Features
JOIN_REQ / JOIN_ACK: Knotenaufnahme mit HMAC
PEER_SYNC: MAC-Tabellendelta
DATA / ACK: Nutzdaten und Bestätigung
ADMIN: Remote-Kommandos (RX-only)

HMAC: SHA256 über alle sicherheitsrelevanten Felder (origin_id, seq, nonce, epoch_ms).
Dedupe: (origin, seq)-Cache mit LRU-Prinzip.
TTL: Stoppt Weiterleitung nach Ablauf.

4. Sicherheitsdesign (PSK/HMAC, Replay, Rotation)

PSK (32 Byte) mit HMAC-SHA256

Nonce-Cache + Zeitfensterprüfung (±2 min)

PSK-Rotation mit Dual-Accept (alt+neu gleichzeitig erlaubt)

Revocation per PEER_SYNC (Prioritätsflag)

Lease-Mechanismus für Zeitlich begrenzte Teilnahme

Ziel: Kein Knoten darf ohne gültige PSK-Version kommunizieren.

5. Timing, Synchronisation & Duty-Cycle

Superframe T: 60–120 s (RC) / 300 s (Quarz)

Wake-Phasen: Listen → HELLO → DATA → Sleep

Guard: 6–8 s (RC) / 150–200 ms (Quarz)

Synchronisation: next_wake = my + α*(peer - my) (α≈0.4)

Slotting: slot_idx = hash(origin_id) % N

RX: Längeres Listenfenster (30–60 s alle 2–5 min)

6. Speicher- und Datenmanagement

RAW-Daten: Messwerte im Binärformat mit CRC

SUMMARYs: Aggregierte 15m/60m-Daten

BACKPRESSURE: bei 90 % → FIFO alter Summaries

Priorität Upload: Summaries → neue RAW → alte RAW

Metadaten: /meta/index.json mit Status, Füllstand, letzte ACKs

LittleFS-Politik:

80 % = Summaries aktivieren

90 % = FIFO und Sampling reduzieren

7. Dezentrales Onboarding & Peer-Verwaltung

Jeder Peer kann neue Knoten mit PSK/HMAC prüfen

JOIN_ACK mit Lease-Zeit (Standard: 14 Tage)

PEER_SYNC repliziert MAC-Datenbanken

Quorum-Light-Prinzip (2 Peers = Zulassung)

Revoked-Peers werden global gesperrt

Peer-Daten:
mac, origin_id, state, lease_until, last_seen, trust_score

8. RX-Offline-Betrieb, Recovery & Priorisierung

RX kann temporär ausfallen

Satelliten speichern weiter

Bei Wiederkehr → PEER_SYNC, ACK und Upload

Priorisierung: Summaries → neue RAW → alte RAW

backpressure=critical → Sampling-Stopp

9. Service-Interfaces (USB, Web, Serial)

USB-CDC Kommandos:

LIST       → Dateien anzeigen  
GET <path> → Datei übertragen  
DEL <path> → Datei löschen  
STAT       → Speicherstatus  
PEERS      → Peer-Liste  
HELP       → Hilfe anzeigen


Web-UI (optional):

/files, /download, /delete

Dark-Theme, Mini-Chart für Summaries

USB-MSC (ESP32-S2/S3):

Schreibgeschützter Zugriff auf LittleFS als Laufwerk

10. Teststrategie & Validierung

Kommunikationstest (HELLO, JOIN, DATA, ACK)

Deep-Sleep-Test (Drift < Guard/2)

Multi-Hop-Relaying (2–3 Hops)

RX-Offline-Test (72 h)

PSK-Rotationstest

Speicherbelastungstest (Summaries + FIFO)

Timing-Drift (RC vs Quarz)

11. Parameter, Defaults & Empfehlungen
Kategorie	Parameter	Default
Sicherheit	PSK_VERSION	1
Lease	Dauer	14 Tage
TTL	DATA = 5 / ACK = 5	
Timing (RC)	Superframe	60–120 s
Guard (RC)		6–8 s
Timing (Quarz)	Superframe	300 s
Guard (Quarz)		150–200 ms
Speicher	Summaries / Backpressure	80 % / 90 %
Listenfenster RX		30–60 s
Rate Limit		12 DATA/min
12. Grenzen, Risiken & Zukunftsausblick

Grenzen:

PSK-Leak → Netz kompromittiert

RC-Drift → große Guard-Zeiten nötig

LittleFS = limitiert für große Netze

ESP-NOW Payload ≤ 250 Bytes → Chunking nötig

Zukunft:

Adaptive Wake-Time per Machine Learning

Automatische PSK-Rotation

Hybrides Mesh (ESP-NOW + LoRa + BLE)

💡 Fazit

Das Systemdesign erlaubt:

robuste Datenerfassung mit Null-Datenverlust,

verteilte Sicherheit durch gemeinsame Schlüssel,

und flexible Skalierung zwischen 1 und 10 Knoten.

Dieses Dokument dient als Grundlage für Implementierung, Tests und GitHub-Release-Version.