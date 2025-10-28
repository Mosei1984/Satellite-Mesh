#pragma once
#include <Arduino.h>

// HMAC-Stubs (für schnellen Start „aus“, später mit mbedTLS aktivierbar)
inline void securityInit(){ /* reserve for mbedTLS init */ }

// Placeholder, falls du später HMAC über (header||payload||nonce||epoch) legst.
inline bool securitySign(uint8_t *buf, size_t len){ (void)buf; (void)len; return true; }
inline bool securityVerify(const uint8_t *buf, size_t len){ (void)buf; (void)len; return true; }
