#pragma once
#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include "config.h"

struct RecordInfo {
  String path;
  uint32_t origin;
  uint32_t seq;
  size_t len;
  int8_t ttl;
  bool is_foreign; // fremde Datei (relay)
  uint8_t retry_count;      // Number of retry attempts
  uint32_t last_attempt_ms; // Last send attempt timestamp
};

bool fsMount();
uint8_t fsFreePercent();

String fsMakeOwnRecName(uint32_t origin, uint32_t seq);
String fsMakeFwdRecName(uint32_t origin, uint32_t seq);
bool fsWriteOwnRecord(uint32_t origin, uint32_t seq, int8_t ttl, const uint8_t *pl, uint16_t plen);

bool fsListNextPending(RecordInfo &out);
bool fsDelete(const String &path);

void fsGcIfNeeded();
