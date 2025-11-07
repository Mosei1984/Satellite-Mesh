#include "dedup.h"

MessageDedup g_dedup;

uint16_t MessageDedup::calculateCRC16(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= (uint16_t)data[i];
    for (uint8_t j = 0; j < 8; j++) {
      if (crc & 0x0001) {
        crc >>= 1;
        crc ^= 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

int MessageDedup::checkMessage(uint16_t crc, uint8_t ttl) {
  for (int i = 0; i < DEDUP_CACHE_SIZE; i++) {
    if (cache[i].crc16 == crc && cache[i].crc16 != 0) {
      if (cache[i].ttl < ttl) {
        cache[i].ttl = ttl;
        cache[i].timestamp = millis();
        return 2;
      }
      return 1;
    }
  }
  return 0;
}

void MessageDedup::addMessage(uint16_t crc, uint8_t ttl) {
  cache[index].crc16 = crc;
  cache[index].ttl = ttl;
  cache[index].timestamp = millis();
  index = (index + 1) % DEDUP_CACHE_SIZE;
}

void MessageDedup::cleanup(uint32_t maxAgeMs) {
  uint32_t now = millis();
  for (int i = 0; i < DEDUP_CACHE_SIZE; i++) {
    if (cache[i].crc16 != 0) {
      uint32_t age = now - cache[i].timestamp;
      if (age > maxAgeMs) {
        cache[i].crc16 = 0;
      }
    }
  }
}
