# TTL Implementation Summary

## Changes Made

### 1. Storage Layer (storage.h/cpp)
- ✅ RecordInfo struct already includes `int8_t ttl` field
- ✅ fsWriteOwnRecord() already accepts TTL parameter and persists it
- ✅ readHeader() already reads TTL from file
- ✅ fsListNextPending() already populates TTL in RecordInfo

**File format:** `origin(4) + seq(4) + ttl(1) + len(2) + payload(n)`

### 2. Scheduler (scheduler.cpp)

#### onData() Handler
- Added TTL to debug output
- **Self-origin check:** Prevents forwarding own packets
  ```cpp
  if (h.origin == g_origin) {
    Serial.println("DATA from self, not forwarding");
    return;
  }
  ```
- **TTL persistence:** Write TTL to foreign record files
  ```cpp
  f.write((uint8_t*)&h.ttl, sizeof(h.ttl)); // After seq, before plen
  ```

#### trySendOnePending()
- **TTL decrement for forwarding:**
  ```cpp
  int8_t forward_ttl;
  if (rec.is_foreign) {
    forward_ttl = rec.ttl - 1;
    if (forward_ttl <= 0) {
      Serial.println("TTL expired, deleting");
      fsDelete(rec.path);
      return false;
    }
  } else {
    forward_ttl = TTL_DATA;  // Own records use configured TTL
  }
  ```
- Updated file reading to include TTL field
- Pass `forward_ttl` to buildData() instead of hardcoded TTL_DATA

#### makeOneOwnRecord()
- Updated to pass TTL_DATA when creating own records

### 3. Radio Layer (radio.cpp)

#### onRecv()
- **TTL=0 check:** Drop packets with expired TTL
  ```cpp
  if(h.type == MSG_TYPE_DATA && h.ttl == 0) {
    Serial.println("TTL=0, dropping");
    return;
  }
  ```

### 4. Configuration (config.h)
- TTL values already configured:
  - `TTL_DATA = 5` (allows up to 5 hops)
  - `TTL_HELLO = 3`
  - `TTL_ACK = 5`

## Behavior

### Own Records
1. Created with TTL=5 from config
2. Sent with TTL=5 on first transmission
3. Each relay decrements TTL before forwarding
4. Deleted when TTL reaches 0

### Foreign Records (Relayed)
1. Received with current TTL (e.g., 5, 4, 3...)
2. Stored with received TTL
3. On forwarding: TTL decremented by 1
4. If TTL-1 <= 0: record deleted, not forwarded
5. Otherwise: forwarded with decremented TTL

### Loop Prevention
- Packets with origin matching own ID are dropped immediately
- Prevents forwarding own packets back to self

## Testing Checklist

- [ ] Compile and upload to ESP32
- [ ] Verify own records created with TTL=5
- [ ] Verify forwarded packets show decremented TTL
- [ ] Verify packets dropped when TTL=0
- [ ] Verify own packets not re-forwarded
- [ ] Check serial output for TTL values in logs
- [ ] Test multi-hop scenario (3+ nodes)
