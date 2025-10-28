# AGENT.md – Projektübersicht ESP32 Mesh-Satelliten Netzwerk

## 🎯 Ziel

Dezentrales ESP-NOW-Mesh mit 1–10 Satelliten und optionalem RX.
Alle Satelliten sind gleichzeitig Sensor, Relay und Datenspeicher.
Das Netz funktioniert auch ohne RX (autarker Betrieb, Store-&-Forward).

---

## 🧩 Architektur

* **Kommunikation:** ESP-NOW implementiert (PSK + HMAC-SHA256 Stub vorhanden, aber deaktiviert für Test)
* **Nachrichten:** HELLO (Broadcast), DATA (Unicast/Broadcast), ACK implementiert; JOIN_REQ, JOIN_ACK, PEER_SYNC nicht implementiert
* **Speicher:** SPIFFS persistent implementiert, Summaries ab 80 %, FIFO ab 90 % (nicht implementiert)
* **Timing:** Einfache Superframe-Timing implementiert, Next-Wake-Time + Guard-Fenster (keine Wake-Sync)
* **Synchronisation:** Kein RX implementiert, Satelliten synchronisieren nicht

---

## 🔐 Sicherheit

* Gemeinsamer Netz-PSK (32 Byte) Stub
* HMAC-Signatur + Nonce + Epoch-Zeit (Stub, nicht aktiviert)
* Jeder Satellit kann neue Knoten aufnehmen (Peers via HELLO)
* MAC-Tabelle dezentral verwaltet (kein PEER_SYNC)

---

## 🕒 Wake-Timing

| Taktquelle    | Superframe | Guard  | Listen  |
| ------------- | ---------- | ------ | ------- |
| 32 kHz-Quarz  | 300 s      | 150 ms | 0.8 s   |
| RC-Oszillator | 60–120 s   | 6–8 s  | 10–15 s |

*(Aktuell: Debug-Modus mit kurzen Timern für Tests)*

---

## 💾 Speicherpolitik

* 80 % → Summaries (15 min / 1 h) – nicht implementiert
* 90 % → FIFO / Backpressure / Sampling ↓ – nicht implementiert
* USB- oder Web-Download der gespeicherten Daten – nicht implementiert
* Grundspeicher für Records und Forwarding implementiert

---

## 🧠 Entwicklungsphasen

1. ✅ Grundkommunikation (ESP-NOW) – fertig
2. ✅ Persistente Speicherung (SPIFFS) – fertig
3. 🔄 JOIN/ACK mit HMAC – teilweise (Stub)
4. ❌ Next-Wake-Synchronisation – nicht implementiert
5. ❌ PEER_SYNC-Verteilung – nicht implementiert
6. ❌ Speicherpolitik testen – nicht implementiert
7. ❌ RX-Offline-Recovery – nicht implementiert

---

## ⚙️ Parameter (Aktuelle Werte)

* PSK-Version = 1
* Lease = 14 Tage (nicht implementiert)
* TTL = 5 Hops
* HELLO-Bursts = 4 (±100 ms Jitter)
* Rate-Limit = 12 DATA/min (nicht implementiert)
* WIFI_CHANNEL = 1 (für ESP32-Kompatibilität)
* DEBUG_NO_SLEEP = 1 (für Tests, Deep-Sleep aus)