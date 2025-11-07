#pragma once
#include <Arduino.h>
#include "config.h"

#define DEDUP_CACHE_SIZE 50

class MessageDedup {
private:
  struct DedupEntry {
    uint16_t crc16;
    uint8_t ttl;
    uint32_t timestamp;
  };
  
  DedupEntry cache[DEDUP_CACHE_SIZE];
  uint8_t index;
  
public:
  MessageDedup() : index(0) {
    memset(cache, 0, sizeof(cache));
  }
  
  uint16_t calculateCRC16(const uint8_t *data, size_t len);
  
  int checkMessage(uint16_t crc, uint8_t ttl);
  
  void addMessage(uint16_t crc, uint8_t ttl);
  
  void cleanup(uint32_t maxAgeMs = 30000);
};

extern MessageDedup g_dedup;
