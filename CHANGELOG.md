# Changelog

Alle nennenswerten Änderungen an diesem Projekt werden hier dokumentiert.

Das Format basiert auf [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
und dieses Projekt hält sich an [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Grundlegende ESP-NOW Kommunikation
- Persistente Speicherung mit LittleFS
- Sicherheitsstubs (PSK/HMAC)

### Changed
- Aktualisierung der Dokumentation und Open-Source-Standards

### Fixed
- Diverse Bugfixes in der Kommunikationslogik

## [0.1.0] - 2025-01-01

### Added
- Initiale Implementierung des ESP32 Mesh-Netzwerks
- Unterstützung für HELLO, DATA, ACK Nachrichten

### Known Issues
- JOIN/ACK mit HMAC teilweise implementiert
- Next-Wake-Synchronisation nicht implementiert
- Speicherpolitik unvollständig
