#pragma once

// ---------- DEBUG ----------
#define DEBUG_VERBOSE     1     // mehr Serielle Logs
#define DEBUG_NO_SLEEP    1     // Deep-Sleep vorübergehend AUS
#define DEBUG_SHORT_TIMERS 1    // kurze Zeiten für schnelle Tests

// Duty-Cycle (für Debug stark verkürzt)
#if DEBUG_SHORT_TIMERS
  #define SUPERFRAME_MS     15000UL   // 15 s
  #define GUARD_MS          500UL     // 0.5 s
  #define LISTEN_MS         5000UL    // 5 s
  #define DATA_WINDOW_MS    3000UL    // 3 s
  #define ACK_TIMEOUT_MS    1000UL    // 1 s
#else
  #define SUPERFRAME_MS     120000UL  // 120 s
  #define GUARD_MS          8000UL
  #define LISTEN_MS         10000UL
  #define DATA_WINDOW_MS    5000UL
  #define ACK_TIMEOUT_MS    2500UL
#endif

// Protokoll / Netz
#define TTL_DATA             5
#define TTL_HELLO            3
#define TTL_ACK              5
#define DATA_PER_WAKE        2
#define RATE_LIMIT_PER_MIN   12

// Speicher-Politik
#define SUMMARY_THRESHOLD_PCT 80
#define BACKPRESSURE_PCT      90
#define QUOTA_PER_ORIGIN      30

// Dateisystem
#define FS_MOUNT_RETRIES      2

// Protokoll: Typen
#define MSG_TYPE_HELLO  0x01
#define MSG_TYPE_JOINRQ 0x02
#define MSG_TYPE_JOINAK 0x03
#define MSG_TYPE_DATA   0x04
#define MSG_TYPE_ACK    0x05

// Funk
#define WIFI_CHANNEL        1
