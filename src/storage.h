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
  bool is_foreign; // fremde Datei (relay)
};

bool fsMount();
uint8_t fsFreePercent();

String fsMakeOwnRecName(uint32_t origin, uint32_t seq);
bool fsWriteOwnRecord(uint32_t origin, uint32_t seq, const uint8_t *pl, uint16_t plen);

bool fsListNextPending(RecordInfo &out);
bool fsDelete(const String &path);

void fsGcIfNeeded();
