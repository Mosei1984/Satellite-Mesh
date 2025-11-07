#include "timing.h"
#include <WiFi.h>
#include <esp_sleep.h>

RTC_DATA_ATTR static uint64_t rtc_next_wake_ms = 0;
RTC_DATA_ATTR static uint32_t rtc_seq_counter = 0;

uint64_t unixMillisNow(){
  // Ohne RTC/Internet approximieren wir mit millis() relativ (OK für Sync-Delta).
  // Optional: SNTP/NTP ergänzen => präziser.
  static uint64_t boot_unix_base = 0;
  if(boot_unix_base == 0){
    // „Fake“: setze auf Kompilierzeit-Approx + uptime. Für relative Syncs reicht's.
    boot_unix_base = (uint64_t) ( (uint64_t)time(NULL) * 1000ULL );
    if(boot_unix_base == 0) boot_unix_base = 1729660000000ULL; // fallback: fester Wert
    boot_unix_base -= millis();
  }
  return boot_unix_base + millis();
}

void timingInit(TimingState &ts){
  ts.next_wake_unix_ms = rtc_next_wake_ms;
  ts.seq_counter       = rtc_seq_counter;
}

uint64_t computeNextWakeMs(uint64_t current_unix_ms){
  return current_unix_ms + SUPERFRAME_MS;
}

void applyPeerSync(TimingState &ts, uint64_t peer_next_wake_ms, float alpha){
  if(ts.next_wake_unix_ms == 0) return;
  
  int64_t delta = (int64_t)peer_next_wake_ms - (int64_t)ts.next_wake_unix_ms;
  
  // Clamp adjustment to +/- GUARD_MS
  int64_t max_adj = (int64_t)GUARD_MS;
  if (delta > max_adj) delta = max_adj;
  if (delta < -max_adj) delta = -max_adj;
  
  int64_t adj = (int64_t)((float)delta * alpha);
  ts.next_wake_unix_ms = (uint64_t)((int64_t)ts.next_wake_unix_ms + adj);
  
#if DEBUG_VERBOSE
  Serial.printf("Sync adjust: delta=%lld adj=%lld new_wake=%llu\n", 
    delta, adj, ts.next_wake_unix_ms);
#endif
}

void goDeepSleepUntil(uint64_t target_unix_ms){
  uint64_t now = unixMillisNow();
  uint64_t dur = (target_unix_ms > now) ? (target_unix_ms - now) : 0;
  rtc_next_wake_ms = target_unix_ms; // persist
  esp_sleep_enable_timer_wakeup(dur * 1000ULL);
  esp_deep_sleep_start();
}

uint8_t calcSlotIndex(uint32_t origin){
  return (origin ^ (origin>>8) ^ (origin>>16) ^ (origin>>24)) % 10;
}
