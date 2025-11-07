#include "proto.h"
#include "dedup.h"

String protoTypeToStr(uint8_t t){
  switch(t){
    case MSG_TYPE_HELLO: return "HELLO";
    case MSG_TYPE_JOINRQ: return "JOIN_REQ";
    case MSG_TYPE_JOINAK: return "JOIN_ACK";
    case MSG_TYPE_DATA: return "DATA";
    case MSG_TYPE_ACK: return "ACK";
  }
  return "UNK";
}

uint32_t deriveOriginFromMac(const uint8_t mac[6]){
  // simple 32-bit hash (xor+mix)
  uint32_t v = 0;
  for(int i=0;i<6;i++) v = (v<<5) ^ (v>>27) ^ mac[i];
  v ^= 0xA5A5A5A5;
  return v;
}

bool parseHeader(const uint8_t *buf, int len, MsgHeader &h){
  if(len < (int)sizeof(MsgHeader)) return false;
  memcpy(&h, buf, sizeof(MsgHeader));
  return true;
}

size_t buildHello(uint8_t *buf, size_t buflen, uint32_t origin, const HelloTiming &ht){
  size_t need = sizeof(MsgHeader) + sizeof(HelloTiming);
  if(buflen < need) return 0;
  MsgHeader h;
  h.type = MSG_TYPE_HELLO; h.origin = origin; h.seq = 0; h.ttl = 0; h.payload_len = sizeof(HelloTiming);
  
  uint8_t crc_data[sizeof(origin) + sizeof(HelloTiming)];
  memcpy(crc_data, &origin, sizeof(origin));
  memcpy(crc_data + sizeof(origin), &ht, sizeof(HelloTiming));
  h.crc16 = g_dedup.calculateCRC16(crc_data, sizeof(crc_data));
  
  memcpy(buf, &h, sizeof(h));
  memcpy(buf + sizeof(h), &ht, sizeof(HelloTiming));
  return need;
}

size_t buildData(uint8_t *buf, size_t buflen, uint32_t origin, uint32_t seq, int8_t ttl, const uint8_t *pl, uint16_t plen){
  size_t need = sizeof(MsgHeader) + plen;
  if(buflen < need) return 0;
  MsgHeader h;
  h.type = MSG_TYPE_DATA; h.origin = origin; h.seq = seq; h.ttl = ttl; h.payload_len = plen;
  
  uint8_t crc_data[sizeof(origin) + sizeof(seq) + plen];
  memcpy(crc_data, &origin, sizeof(origin));
  memcpy(crc_data + sizeof(origin), &seq, sizeof(seq));
  memcpy(crc_data + sizeof(origin) + sizeof(seq), pl, plen);
  h.crc16 = g_dedup.calculateCRC16(crc_data, sizeof(crc_data));
  
  memcpy(buf, &h, sizeof(h));
  memcpy(buf + sizeof(h), pl, plen);
  return need;
}

size_t buildAck(uint8_t *buf, size_t buflen, uint32_t origin, uint32_t seq){
  size_t need = sizeof(MsgHeader);
  if(buflen < need) return 0;
  MsgHeader h;
  h.type = MSG_TYPE_ACK; h.origin = origin; h.seq = seq; h.ttl = 0; h.payload_len = 0;
  
  uint8_t crc_data[sizeof(origin) + sizeof(seq)];
  memcpy(crc_data, &origin, sizeof(origin));
  memcpy(crc_data + sizeof(origin), &seq, sizeof(seq));
  h.crc16 = g_dedup.calculateCRC16(crc_data, sizeof(crc_data));
  
  memcpy(buf, &h, sizeof(h));
  return need;
}
