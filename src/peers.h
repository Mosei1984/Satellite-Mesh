#pragma once
#include <Arduino.h>
#include <vector>

struct Peer {
  uint8_t mac[6];
  bool isCentral;        // optional Flag
  uint32_t lastSeenMs;   // millis()
};

void peersInit();
bool peersUpsert(const uint8_t mac[6], bool isCentral);
bool peersGetCentral(uint8_t mac_out[6]);
bool peersGetAny(uint8_t mac_out[6]);
uint8_t peersCount();
void peersPrune(uint32_t olderThanMs);
