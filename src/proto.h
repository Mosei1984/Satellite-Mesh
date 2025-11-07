#pragma once
#include <Arduino.h>
#include "config.h"

#pragma pack(push,1)
struct MsgHeader {
  uint8_t  type;             // HELLO/DATA/ACK...
  uint32_t origin;           // 32-bit Origin-ID (aus MAC abgeleitet)
  uint32_t seq;              // Sequenznummer (DATA/ACK)
  int8_t   ttl;              // Hops left (DATA/ACK)
  uint16_t payload_len;      // Länge Payload
  uint16_t crc16;            // CRC16 for deduplication
};
#pragma pack(pop)

// HELLO-Zusatz (klein halten)
#pragma pack(push,1)
struct HelloTiming {
  uint64_t epoch_ms;         // lokale Sicht (ms seit Unix)
  uint64_t next_wake_ms;     // nächste Wake-Zeit (Unix ms)
  uint32_t sf_period_ms;     // Superframe
  uint32_t guard_ms;         // Guard
  uint32_t listen_ms;        // Listen-Fenster
  uint8_t  slot_idx;         // optionales Slotting
};
#pragma pack(pop)

String protoTypeToStr(uint8_t t);
uint32_t deriveOriginFromMac(const uint8_t mac[6]);

// Build/Parse Hilfen
size_t buildHello(uint8_t *buf, size_t buflen, uint32_t origin, const HelloTiming &ht);
size_t buildData(uint8_t *buf, size_t buflen, uint32_t origin, uint32_t seq, int8_t ttl, const uint8_t *pl, uint16_t plen);
size_t buildAck(uint8_t *buf, size_t buflen, uint32_t origin, uint32_t seq);

bool parseHeader(const uint8_t *buf, int len, MsgHeader &h);
