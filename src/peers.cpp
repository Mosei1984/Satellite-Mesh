#include "peers.h"
#include "config.h"
#include <esp_now.h>

static std::vector<Peer> tbl;

void peersInit(){ tbl.clear(); }

static bool macEq(const uint8_t a[6], const uint8_t b[6]){
  return memcmp(a,b,6)==0;
}

bool peersUpsert(const uint8_t mac[6], bool isCentral){
  for(auto &p: tbl){
    if(macEq(p.mac, mac)){
      p.isCentral = p.isCentral || isCentral;
      p.lastSeenMs = millis();
      return true;
    }
  }
  
  Peer x; 
  memcpy(x.mac, mac, 6); 
  x.isCentral = isCentral; 
  x.lastSeenMs = millis();
  tbl.push_back(x);
  
  // Add peer for unicast - check if not already exists
  if (!esp_now_is_peer_exist(mac)) {
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, mac, 6);
    peerInfo.channel = WIFI_CHANNEL;
    peerInfo.encrypt = false;
    esp_err_t result = esp_now_add_peer(&peerInfo);
    if (result != ESP_OK) {
      Serial.printf("Failed to add peer: %d\n", result);
    }
  }
  return true;
}

bool peersGetCentral(uint8_t mac_out[6]){
  for(auto &p: tbl){ if(p.isCentral){ memcpy(mac_out, p.mac, 6); return true; } }
  return false;
}

bool peersGetAny(uint8_t mac_out[6]){
  if(tbl.empty()) return false;
  memcpy(mac_out, tbl.front().mac, 6);
  return true;
}

uint8_t peersCount(){ return (uint8_t)tbl.size(); }

void peersPrune(uint32_t olderThanMs){
  auto now = millis();
  std::vector<Peer> keep;
  keep.reserve(tbl.size());
  for(auto &p: tbl){
    if( (now - p.lastSeenMs) <= olderThanMs) {
      keep.push_back(p);
    } else {
      // Remove from ESP-NOW peer table
      esp_now_del_peer(p.mac);
    }
  }
  tbl.swap(keep);
}
