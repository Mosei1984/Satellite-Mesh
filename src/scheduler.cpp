#include "scheduler.h"
#include <SPIFFS.h>
#include "config.h"
#include "radio.h"
#include "peers.h"
#include "storage.h"
#include "proto.h"
#include "security.h"
#include "dedup.h"
#ifndef HELLO_BURSTS
  #define HELLO_BURSTS 4
#endif
#ifndef HELLO_JITTER_MS
  #define HELLO_JITTER_MS 100UL
#endif

static TimingState ts;
static uint32_t g_origin = 0;

// Warten auf ACK für genau einen Datensatz
static volatile bool s_waitingAck = false;
static volatile uint32_t s_waitAckOrigin = 0;
static volatile uint32_t s_waitAckSeq    = 0;
static volatile uint64_t s_waitStartMs   = 0;

// Rate limiting per origin
struct RateLimitEntry {
  uint32_t origin;
  uint8_t count;
  uint32_t window_start;
};

static RateLimitEntry rate_limits[10];
static uint8_t rate_limit_count = 0;

// Retry/backoff tracking
static uint8_t current_retry_count = 0;
static uint32_t last_send_attempt = 0;

// ======= Rate Limiting =======
static bool checkRateLimit(uint32_t origin) {
  uint32_t now = millis();
  
  // Find or create entry
  for (uint8_t i = 0; i < rate_limit_count; i++) {
    if (rate_limits[i].origin == origin) {
      // Reset window if > 60s
      if (now - rate_limits[i].window_start > 60000UL) {
        rate_limits[i].count = 0;
        rate_limits[i].window_start = now;
      }
      
      if (rate_limits[i].count >= RATE_LIMIT_PER_MIN) {
        Serial.printf("Rate limit exceeded for origin %x\n", origin);
        return false;
      }
      
      rate_limits[i].count++;
      return true;
    }
  }
  
  // New entry
  if (rate_limit_count < 10) {
    rate_limits[rate_limit_count].origin = origin;
    rate_limits[rate_limit_count].count = 1;
    rate_limits[rate_limit_count].window_start = now;
    rate_limit_count++;
  }
  return true;
}

// ======= Sensor-Dummy =======
static void makeSensorPayload(uint8_t *buf, uint16_t &plen){
  // Minimal: Temperatur/Hum simulieren
  float temp = 20.0 + (millis()%1000)/100.0;
  int hum    = 50 + (millis()%200)/10;
  String s = "T:" + String(temp,1) + ";H:" + String(hum);
  plen = s.length();
  memcpy(buf, s.c_str(), plen);
}

// ======= HELLO/ACK/DATA Handlers =======
static void onHello(const uint8_t *mac, const HelloTiming &ht){
  Serial.printf("received HELLO from %02X:%02X:%02X:%02X:%02X:%02X\n", mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
  // „sanftes Nachziehen“ an Peer (Alpha 0.4)
  applyPeerSync(ts, ht.next_wake_ms, 0.4f);
}

static void onData(const uint8_t *mac, const MsgHeader &h, const uint8_t *payload){
  Serial.printf("received DATA from %02X:%02X:%02X:%02X:%02X:%02X origin=%x seq=%d ttl=%d\n", mac[0],mac[1],mac[2],mac[3],mac[4],mac[5], h.origin, h.seq, h.ttl);
  
  if (h.origin == g_origin) {
    Serial.println("DATA from self, not forwarding");
    return;
  }
  
  int dedupResult = g_dedup.checkMessage(h.crc16, h.ttl);
  if (dedupResult == 1) {
    Serial.println("Duplicate DATA, dropping");
    return;
  }
  
  String fname = fsMakeFwdRecName(h.origin, h.seq);
  if(SPIFFS.exists(fname)) return;

  // Persistieren als „fremd“
  File f = SPIFFS.open(fname, "w");
  if(!f) return;
  f.write((uint8_t*)&h.origin, sizeof(h.origin));
  f.write((uint8_t*)&h.seq, sizeof(h.seq));
  f.write((uint8_t*)&h.ttl, sizeof(h.ttl));
  uint16_t plen = h.payload_len;
  f.write((uint8_t*)&plen, sizeof(plen));
  f.write(payload, plen);
  f.close();

  g_dedup.addMessage(h.crc16, h.ttl);

  uint8_t ack_buf[sizeof(MsgHeader)];
  size_t ack_n = buildAck(ack_buf, sizeof(ack_buf), h.origin, h.seq);
  radioSendRaw(mac, ack_buf, ack_n);
  Serial.println("sent ACK");
}

static void onAck(const uint8_t *mac, const MsgHeader &h){
  Serial.printf("received ACK from %02X:%02X:%02X:%02X:%02X:%02X origin=%x seq=%d\n", mac[0],mac[1],mac[2],mac[3],mac[4],mac[5], h.origin, h.seq);
  
  // Delete both possible custody files
  String own = fsMakeOwnRecName(h.origin, h.seq);
  String fwd = fsMakeFwdRecName(h.origin, h.seq);
  
  if(SPIFFS.exists(own)) fsDelete(own);
  if(SPIFFS.exists(fwd)) fsDelete(fwd);
  
  // Check if we're waiting for this ACK
  if(s_waitingAck && s_waitAckOrigin == h.origin && s_waitAckSeq == h.seq){
    s_waitingAck = false;
    current_retry_count = 0; // Reset retry count on successful ACK
  }
}

// ======= HELLO senden =======
static void sendHelloBurst(){
  HelloTiming ht;
  ht.epoch_ms     = unixMillisNow();
  ht.next_wake_ms = ts.next_wake_unix_ms ? ts.next_wake_unix_ms : (ht.epoch_ms + SUPERFRAME_MS);
  ht.sf_period_ms = SUPERFRAME_MS;
  ht.guard_ms     = GUARD_MS;
  ht.listen_ms    = LISTEN_MS;
  ht.slot_idx     = calcSlotIndex(g_origin);

  uint8_t buf[sizeof(MsgHeader)+sizeof(HelloTiming)];
  size_t n = buildHello(buf, sizeof(buf), g_origin, ht);
  for(int i=0;i<HELLO_BURSTS;i++){
    radioBroadcast(buf, n);
#if DEBUG_VERBOSE
    Serial.printf("HELLO #%d sent (next_wake=%llu)\n", i+1, (unsigned long long)ht.next_wake_ms);
#endif
    delay(20 + random(HELLO_JITTER_MS));
  }
}


// ======= DATA senden (an Central bevorzugt, sonst 1 Peer) =======
static bool trySendOnePending(){
  // Handle ACK timeout with exponential backoff
  if (s_waitingAck) {
    uint32_t elapsed = millis() - s_waitStartMs;
    if (elapsed < ACK_TIMEOUT_MS) {
      return false; // Still waiting for ACK
    }
    
    // Timeout - increment retry
    current_retry_count++;
    uint32_t backoff_ms = min(1000UL << min((uint8_t)current_retry_count, (uint8_t)5), 30000UL);
    
    Serial.printf("ACK timeout, retry %d, backoff %ums\n", current_retry_count, backoff_ms);
    
    if (current_retry_count >= 5) {
      Serial.println("Max retries, giving up");
      s_waitingAck = false;
      current_retry_count = 0;
      return false;
    }
    
    if (millis() - last_send_attempt < backoff_ms) {
      return false; // Still in backoff period
    }
    
    s_waitingAck = false; // Allow retry
  }

  RecordInfo rec;
  if(!fsListNextPending(rec)) return false;

  Serial.printf("trySendOnePending: rec.path=%s origin=%x seq=%x len=%d ttl=%d\n", rec.path.c_str(), rec.origin, rec.seq, rec.len, rec.ttl);
  
  // Apply rate limiting
  if (!checkRateLimit(rec.origin)) {
    Serial.println("Rate limited, skipping");
    return false;
  }
  
  // Check and decrement TTL for forwarding
  int8_t forward_ttl;
  if (rec.is_foreign) {
    forward_ttl = rec.ttl - 1;
    if (forward_ttl <= 0) {
      Serial.println("TTL expired, deleting");
      fsDelete(rec.path);
      return false;
    }
  } else {
    // Own record, use configured TTL
    forward_ttl = TTL_DATA;
  }
  
  // Lade Payload
  File f = SPIFFS.open(rec.path, "r");
  if(!f) {
    Serial.println("trySendOnePending: open failed");
    return false;
  }
  Serial.println("trySendOnePending: opened");
  uint32_t o; uint32_t s; int8_t t; uint16_t plen;
  size_t r1 = f.read((uint8_t*)&o, sizeof(o));
  size_t r2 = f.read((uint8_t*)&s, sizeof(s));
  size_t r3 = f.read((uint8_t*)&t, sizeof(t));
  size_t r4 = f.read((uint8_t*)&plen, sizeof(plen));
  Serial.printf("read sizes: %d %d %d %d, o=%x s=%x ttl=%d plen=%d\n", r1, r2, r3, r4, o, s, t, plen);
  if(r1 != 4 || r2 != 4 || r3 != 1 || r4 != 2) {
    Serial.println("read failed");
    f.close();
    return false;
  }
  std::unique_ptr<uint8_t[]> payload(new uint8_t[plen]);
  f.read(payload.get(), plen);
  f.close();

  // Paket bauen
  uint8_t buf[sizeof(MsgHeader)+250]; // Achtung: ESP-NOW nutzlast ~ ≤ 250B
  if(plen > 250) {
    Serial.println("ERROR: record too large, needs chunking");
    return false;
  }
  size_t n = buildData(buf, sizeof(buf), o, s, forward_ttl, payload.get(), plen);
  Serial.printf("built data packet n=%d\n", n);

  // Ziel: Central -> sonst first peer -> notfalls broadcast
  uint8_t mac[6];
  bool ok = false;
  if(peersGetCentral(mac)){
    Serial.println("sending to central");
    ok = radioSendRaw(mac, buf, n);
  } else if(peersGetAny(mac)){
    Serial.println("sending to peer");
    ok = radioSendRaw(mac, buf, n);
  } else {
    Serial.println("broadcasting data");
    ok = radioBroadcast(buf, n);
  }
  Serial.printf("send ok=%d\n", ok);

  if(ok){
    // auf ACK warten
    s_waitingAck = true; s_waitAckOrigin = o; s_waitAckSeq = s;
    s_waitStartMs = millis();
    last_send_attempt = millis(); // Record send attempt for backoff
    Serial.println("waiting ack");
  } else {
    Serial.println("send failed");
  }
  return ok;
}

// ======= Sensor-Datensatz erzeugen (eigener record) =======
static void makeOneOwnRecord(){
  uint8_t pl[128]; uint16_t plen=0;
  makeSensorPayload(pl, plen);

  // einfache Sequenz: aus RTC-State (oder hochzählen, wenn leer)
  ts.seq_counter++;
  fsWriteOwnRecord(g_origin, ts.seq_counter, TTL_DATA, pl, plen);
}

// ======= Setup / Loop =======
void schedulerSetup(){
  Serial.println("Scheduler init");
  securityInit();
  peersInit();

  if(!fsMount()){
    Serial.println("SPIFFS mount failed");
  } else {
#if DEBUG_VERBOSE
    Serial.printf("FS total=%uB used=%uB free≈%u%%\n",
      (unsigned)SPIFFS.totalBytes(), (unsigned)SPIFFS.usedBytes(), fsFreePercent());
#endif
  }

  radioInit(g_origin);
  radioRegister(onHello, onData, onAck);

  // Timing initialisieren
   timingInit(ts);
  if(ts.next_wake_unix_ms == 0){
    ts.next_wake_unix_ms = computeNextWakeMs(unixMillisNow());
  }
#if DEBUG_VERBOSE
  Serial.printf("next_wake=%llu ms\n", (unsigned long long)ts.next_wake_unix_ms);
#endif
}

void schedulerLoop(){
#if DEBUG_VERBOSE
  Serial.println("Listen phase start");
#endif
  uint32_t listen_target = LISTEN_MS;
  // Sanity: don't listen longer than half the superframe
  if (listen_target > SUPERFRAME_MS / 2) {
    listen_target = SUPERFRAME_MS / 2;
  }
  Serial.printf("Listen target: %u ms\n", listen_target);
  uint32_t start = millis();
  while((uint32_t)(millis() - start) < listen_target){
    delay(10);
  }
  Serial.printf("Listen phase end, millis: %lu\n", millis());
#if DEBUG_VERBOSE
  Serial.println("HELLO burst");
#endif
  sendHelloBurst();

#if DEBUG_VERBOSE
  Serial.println("make own record");
#endif
  makeOneOwnRecord(); 

  // 4) Senden (max DATA_PER_WAKE) + auf ACK warten
int sentCount = 0;
  uint32_t data_start = millis();
#if DEBUG_VERBOSE
  Serial.println("DATA window");
#endif
  while( ((uint32_t)(millis() - data_start) < DATA_WINDOW_MS) && (sentCount < DATA_PER_WAKE) ){
    if(!s_waitingAck){
      if(trySendOnePending()){
        sentCount++;
#if DEBUG_VERBOSE
        Serial.printf("sent pending (count=%d), wait ACK...\n", sentCount);
#endif
      } else {
#if DEBUG_VERBOSE
        Serial.println("no pending records");
#endif
        break;
      }
    }

    if(s_waitingAck && (millis() - s_waitStartMs) > ACK_TIMEOUT_MS){
#if DEBUG_VERBOSE
      Serial.println("ACK timeout");
#endif
      s_waitingAck = false;
    }
    delay(10);
  }

  fsGcIfNeeded();
  peersPrune(5UL * 60UL * 1000UL);
  g_dedup.cleanup();

  uint64_t now_unix = unixMillisNow();
  if(ts.next_wake_unix_ms < now_unix + 5000){
    ts.next_wake_unix_ms = computeNextWakeMs(now_unix);
  }

  uint64_t target = ts.next_wake_unix_ms;
  if(GUARD_MS > 0 && target > (uint64_t)GUARD_MS){
    target -= GUARD_MS;
  }

#if DEBUG_NO_SLEEP
  Serial.printf("DEBUG_NO_SLEEP: would sleep until %llu, loop again after 2s\n",
      (unsigned long long)target);
  delay(2000);
  return;
#else
  Serial.printf("Sleep until %llu (unix ms), guard applied\n", (unsigned long long)target);
  goDeepSleepUntil(target);
#endif
}