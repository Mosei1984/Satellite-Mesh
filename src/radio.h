#pragma once
#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include "proto.h"
#include "timing.h"
#include "esp_wifi.h"
typedef void (*HelloHandler)(const uint8_t *mac, const HelloTiming &ht);
typedef void (*DataHandler)(const uint8_t *mac, const MsgHeader &h, const uint8_t *payload);
typedef void (*AckHandler)(const uint8_t *mac, const MsgHeader &h);

void radioInit(uint32_t &originOut);
bool radioSendRaw(const uint8_t *mac, const uint8_t *buf, size_t len);
bool radioBroadcast(const uint8_t *buf, size_t len);

void radioRegister(HelloHandler hh, DataHandler dh, AckHandler ah);
