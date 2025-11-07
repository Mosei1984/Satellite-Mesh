#include "storage.h"
#include <SPIFFS.h>

bool fsMount(){
  for(int i=0;i<FS_MOUNT_RETRIES;i++){
    if(SPIFFS.begin(true)) return true;
    delay(200);
  }
  return false;
}

uint8_t fsFreePercent(){
  size_t total = SPIFFS.totalBytes();
  size_t used  = SPIFFS.usedBytes();
  if(total == 0) return 0;
  uint8_t used_pct = (uint8_t)((used * 100) / total);
  return (uint8_t)(100 - used_pct);
}

String fsMakeOwnRecName(uint32_t origin, uint32_t seq){
  char buf[64];
  snprintf(buf, sizeof(buf), "/rec_%08X_%08X.bin", origin, seq);
  return String(buf);
}

String fsMakeFwdRecName(uint32_t origin, uint32_t seq){
  char buf[64];
  snprintf(buf, sizeof(buf), "/fwd_%08X_%08X.bin", origin, seq);
  return String(buf);
}

bool fsWriteOwnRecord(uint32_t origin, uint32_t seq, int8_t ttl, const uint8_t *pl, uint16_t plen){
  String name = fsMakeOwnRecName(origin, seq);
  Serial.printf("fsWriteOwnRecord: trying to write %s\n", name.c_str());
  File f = SPIFFS.open(name, "w");
  if(!f) {
    Serial.println("fsWriteOwnRecord: open failed");
    return false;
  }
  // Header (origin, seq, ttl, len) + payload
  size_t w1 = f.write((uint8_t*)&origin, sizeof(origin));
  size_t w2 = f.write((uint8_t*)&seq, sizeof(seq));
  size_t w3 = f.write((uint8_t*)&ttl, sizeof(ttl));
  size_t w4 = f.write((uint8_t*)&plen, sizeof(plen));
  size_t w5 = f.write(pl, plen);
  f.close();
  Serial.printf("fsWriteOwnRecord: written %d %d %d %d %d, total %d\n", w1, w2, w3, w4, w5, w1+w2+w3+w4+w5);
  Serial.println("fsWriteOwnRecord: wrote successfully");
  return true;
}

static bool readHeader(const String &name, uint32_t &origin, uint32_t &seq, int8_t &ttl, uint16_t &plen){
  File f = SPIFFS.open(name, "r");
  if(!f) return false;
  // if(f.size() < (int)(sizeof(origin)+sizeof(seq)+sizeof(ttl)+sizeof(plen))) { f.close(); return false; }
  size_t r1 = f.read((uint8_t*)&origin, sizeof(origin));
  size_t r2 = f.read((uint8_t*)&seq, sizeof(seq));
  size_t r3 = f.read((uint8_t*)&ttl, sizeof(ttl));
  size_t r4 = f.read((uint8_t*)&plen, sizeof(plen));
  f.close();
  if(r1 != 4 || r2 != 4 || r3 != 1 || r4 != 2) return false;
  return true;
}

bool fsListNextPending(RecordInfo &out){
  Serial.println("fsListNextPending: listing files");
  File root = SPIFFS.open("/");
  if(!root) {
    Serial.println("fsListNextPending: root open failed");
    return false;
  }
  File f;
  while ( (f = root.openNextFile()) ){
    String name = String("/") + f.name();  // f.name() may not have /
    f.close();
    Serial.printf("fsListNextPending: checking %s\n", name.c_str());
    if(name.startsWith("/rec_") || name.startsWith("/fwd_")){
      Serial.println("fsListNextPending: matches rec or fwd");
      uint32_t o,s; int8_t t; uint16_t l;
      if(readHeader(name, o, s, t, l)){
        Serial.println("fsListNextPending: header ok");
        out.path = name; out.origin=o; out.seq=s; out.ttl=t; out.len=l;
        out.is_foreign = name.startsWith("/fwd_");
        return true;
      } else {
        Serial.println("fsListNextPending: header failed");
      }
    }
  }
  Serial.println("fsListNextPending: no pending found");
  return false;
}

bool fsDelete(const String &path){
  return SPIFFS.remove(path);
}

// sehr einfache GC-Strategie (nur Platz für Hook)
void fsGcIfNeeded(){
  uint8_t free_pct = fsFreePercent();
  if(free_pct <= (100 - BACKPRESSURE_PCT)){
    // TODO: Summaries bilden & ältere RAW löschen
    // Vorläufig: nichts tun (nur Hinweis)
    // Serial.println("[GC] Backpressure aktiv – (Hook für Summaries/FIFO)");
  }
}
