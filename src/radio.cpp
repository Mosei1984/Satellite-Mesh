#include "radio.h"
#include "peers.h"

static HelloHandler s_hello = nullptr;
static DataHandler  s_data  = nullptr;
static AckHandler   s_ack   = nullptr;

static uint32_t g_origin = 0;

static void onRecv(const uint8_t *mac, const uint8_t *incoming, int len){
  MsgHeader h;
  if(!parseHeader(incoming, len, h)) return;

  if(h.type == MSG_TYPE_HELLO){
    if((size_t)len < sizeof(MsgHeader)+sizeof(HelloTiming)) return;
    HelloTiming ht;
    memcpy(&ht, incoming + sizeof(MsgHeader), sizeof(HelloTiming));
    peersUpsert(mac, false);
    if(s_hello) s_hello(mac, ht);
    return;
  }

  if(h.type == MSG_TYPE_DATA){
    if(h.ttl == 0) {
      Serial.println("TTL=0, dropping");
      return;
    }
    if((size_t)len < sizeof(MsgHeader)+h.payload_len) return;
    peersUpsert(mac, false);
    if(s_data) s_data(mac, h, incoming + sizeof(MsgHeader));
    return;
  }

  if(h.type == MSG_TYPE_ACK){
    peersUpsert(mac, false);
    if(s_ack) s_ack(mac, h);
    return;
  }
}

static void onSent(const uint8_t *mac, esp_now_send_status_t status){
  (void)mac;
  (void)status;
  // Wir nutzen im Sketch keine Blockierung auf den Send-Callback,
  // aber hier könnte man Status zählen/loggen.
}

void radioInit(uint32_t &originOut){
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ esp_now_init failed");
  }
  delay(1000);
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);

  // Add broadcast peer
  uint8_t broadcastAddress[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = WIFI_CHANNEL;
  peerInfo.encrypt = false;
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add broadcast peer");
  }

  esp_now_register_recv_cb(onRecv);
  esp_now_register_send_cb(onSent);

  uint8_t mac[6]; WiFi.macAddress(mac);
  g_origin = deriveOriginFromMac(mac);
  originOut = g_origin;

#if DEBUG_VERBOSE
  Serial.printf("📶 WiFi ch=%d  MAC=%02X:%02X:%02X:%02X:%02X:%02X  origin=0x%08X\n",
      WIFI_CHANNEL, mac[0],mac[1],mac[2],mac[3],mac[4],mac[5], g_origin);
#endif
}

bool radioSendRaw(const uint8_t *mac, const uint8_t *buf, size_t len){
  esp_err_t result = esp_now_send(mac, buf, len);
  Serial.printf("esp_now_send unicast result: %d\n", result);
  return result == ESP_OK;
}

bool radioBroadcast(const uint8_t *buf, size_t len){
  uint8_t bc[6]; memset(bc, 0xFF, 6);
  esp_err_t result = esp_now_send(bc, buf, len);
  Serial.printf("esp_now_send broadcast result: %d\n", result);
  return result == ESP_OK;
}

void radioRegister(HelloHandler hh, DataHandler dh, AckHandler ah){
  s_hello = hh; s_data = dh; s_ack = ah;
}
