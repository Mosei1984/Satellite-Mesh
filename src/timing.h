#pragma once
#include <Arduino.h>
#include "config.h"

// Across deep sleep
struct TimingState {
  uint64_t next_wake_unix_ms;  // RTC-persistente Zielzeit
  uint32_t seq_counter;        // Sequenz für eigene Daten
};

void timingInit(TimingState &ts);
uint64_t unixMillisNow();
uint64_t computeNextWakeMs(uint64_t current_unix_ms);
void applyPeerSync(TimingState &ts, uint64_t peer_next_wake_ms, float alpha);
void goDeepSleepUntil(uint64_t target_unix_ms);
uint8_t calcSlotIndex(uint32_t origin);
