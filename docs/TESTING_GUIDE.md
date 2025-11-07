# ESP32 Mesh Network - Testing Guide

## Overview
This guide provides comprehensive testing procedures for the ESP32 satellite mesh network after implementing critical bug fixes and mesh improvements.

---

## 🔧 Pre-Test Setup

### Hardware Requirements
- **Minimum:** 2× ESP32 development boards
- **Recommended:** 3-5× ESP32 boards for mesh testing
- USB cables for serial monitoring
- Power source (USB or battery)

### Software Setup
```bash
# Build and flash
cd "c:\Users\mosei\Documents\PlatformIO\Projects\Satellite Mesh"
pio run -t upload

# Monitor serial output
pio device monitor --baud 115200
```

### Configuration for Testing
```cpp
// config.h - Use debug timers for fast iteration
#define DEBUG_VERBOSE     1    // Enable detailed logging
#define DEBUG_NO_SLEEP    1    // Disable deep sleep
#define DEBUG_SHORT_TIMERS 1   // Fast cycle: 15s superframe

// For battery testing:
#define DEBUG_NO_SLEEP    0    // Enable deep sleep
#define DEBUG_SHORT_TIMERS 0   // Real timings: 120s superframe
```

---

## 🧪 Test Suites

### Suite 1: Basic Functionality ✅

#### Test 1.1: Boot and Initialization
**Objective:** Verify node boots correctly and initializes all systems

**Procedure:**
1. Flash firmware to ESP32
2. Open serial monitor
3. Reset board

**Expected Output:**
```
=== SATELLITE BOOT ===
Scheduler init
Security init (stub)
Peers init
FS total=1572864B used=0B free≈100%
📶 WiFi ch=1  MAC=24:0A:C4:XX:XX:XX  origin=0xA5A5A5A5
next_wake=1729660015000 ms
Listen phase start
Listen target: 5000 ms
```

**Success Criteria:**
- ✅ No crash or reboot loop
- ✅ SPIFFS mounts successfully
- ✅ ESP-NOW initialized (WiFi channel 1)
- ✅ Origin derived from MAC
- ✅ Timing initialized

---

#### Test 1.2: HELLO Broadcast
**Objective:** Verify HELLO messages broadcast correctly

**Procedure:**
1. Boot node
2. Wait for listen phase to complete
3. Observe HELLO burst

**Expected Output:**
```
HELLO burst
HELLO #1 sent (next_wake=1729660015000)
esp_now_send broadcast result: 0
HELLO #2 sent (next_wake=1729660015000)
esp_now_send broadcast result: 0
HELLO #3 sent (next_wake=1729660015000)
esp_now_send broadcast result: 0
HELLO #4 sent (next_wake=1729660015000)
esp_now_send broadcast result: 0
```

**Success Criteria:**
- ✅ 4 HELLO bursts sent
- ✅ Each returns ESP_OK (result=0)
- ✅ Timing data included in HELLO

**Verification:**
Use second ESP32 as sniffer:
```cpp
// In radio.cpp onRecv()
Serial.printf("RAW: type=%d origin=%x len=%d\n", h.type, h.origin, len);
```

---

#### Test 1.3: Sensor Data Generation
**Objective:** Verify sensor data persisted to SPIFFS

**Procedure:**
1. Boot node
2. Wait for "make own record" phase
3. Check SPIFFS

**Expected Output:**
```
make own record
fsWriteOwnRecord: trying to write /rec_A5A5A5A5_00000001.bin
fsWriteOwnRecord: written 4 4 1 2 12, total 23
fsWriteOwnRecord: wrote successfully
```

**SPIFFS Verification:**
```
File: /rec_A5A5A5A5_00000001.bin
Size: 23 bytes
Content:
  [0-3]   origin = 0xA5A5A5A5
  [4-7]   seq = 0x00000001
  [8]     ttl = 5
  [9-10]  plen = 12
  [11-22] payload = "T:20.5;H:60"
```

**Success Criteria:**
- ✅ File created with correct name (zero-padded)
- ✅ TTL persisted (5)
- ✅ Payload matches sensor data

---

### Suite 2: Critical Bug Fixes 🐛

#### Test 2.1: ACK File Deletion (Own Records)
**Objective:** Verify own records deleted on ACK receipt

**Setup:** 2 nodes (A=sender, B=receiver)

**Procedure:**
1. Node A: Boot and wait for DATA send
2. Node B: Boot and receive DATA
3. Node B: Send ACK
4. Node A: Receive ACK
5. Check SPIFFS on Node A

**Expected Output (Node A):**
```
sent pending (count=1), wait ACK...
received ACK from XX:XX:XX:XX:XX:XX origin=a5a5a5a5 seq=1
```

**SPIFFS Verification (Node A):**
```
Before ACK: /rec_A5A5A5A5_00000001.bin exists
After ACK:  /rec_A5A5A5A5_00000001.bin DELETED ✓
```

**Success Criteria:**
- ✅ File exists before ACK
- ✅ File deleted after ACK
- ✅ Filename matched correctly (fsMakeOwnRecName)

---

#### Test 2.2: ACK File Deletion (Forwarded Records)
**Objective:** Verify forwarded records deleted on ACK receipt

**Setup:** 3 nodes (A=origin, B=relay, C=destination)

**Procedure:**
1. Node A: Send DATA (origin=A, seq=1)
2. Node B: Receive and persist to /fwd_*
3. Node B: Forward to Node C
4. Node C: Send ACK back to B
5. Node B: Receive ACK
6. Check SPIFFS on Node B

**Expected Output (Node B):**
```
received DATA from A origin=a seq=1
persisted to /fwd_0000000A_00000001.bin
sent to peer C
received ACK from C origin=a seq=1
deleted /fwd_0000000A_00000001.bin
```

**SPIFFS Verification (Node B):**
```
After DATA: /fwd_0000000A_00000001.bin exists
After ACK:  /fwd_0000000A_00000001.bin DELETED ✓
```

**Success Criteria:**
- ✅ Forward file created
- ✅ ACK received from next hop
- ✅ Forward file deleted (custody transferred)

---

#### Test 2.3: Thread Safety (Volatile ACK Flags)
**Objective:** Verify no race conditions with concurrent ACK handling

**Procedure:**
1. Send DATA rapidly (modify DATA_PER_WAKE to 10)
2. Introduce artificial delay in onAck()
3. Monitor s_waitingAck flag consistency

**Test Code (scheduler.cpp):**
```cpp
static void onAck(const uint8_t *mac, const MsgHeader &h){
  Serial.printf("ACK: waiting=%d origin=%x seq=%x\n", 
    s_waitingAck, s_waitAckOrigin, s_waitAckSeq);
  
  delay(50);  // Artificial delay to trigger race
  
  if(s_waitingAck && s_waitAckOrigin == h.origin && s_waitAckSeq == h.seq){
    s_waitingAck = false;
    Serial.println("ACK cleared");
  }
}
```

**Expected Output:**
```
sent pending origin=a seq=1
ACK: waiting=1 origin=a seq=1
ACK cleared
sent pending origin=a seq=2
ACK: waiting=1 origin=a seq=2
ACK cleared
```

**Success Criteria:**
- ✅ No torn reads (origin/seq mismatch)
- ✅ Flag cleared exactly once per ACK
- ✅ No missed or double-clears

**Failure Indicators (without volatile):**
- ❌ `waiting=0` but still blocking sends
- ❌ `waiting=1` with wrong origin/seq
- ❌ Hang waiting for ACK that already arrived

---

#### Test 2.4: Peer Pruning (ESP-NOW Cleanup)
**Objective:** Verify old peers removed from ESP-NOW table

**Procedure:**
1. Node A: Receive HELLO from nodes B, C, D, E
2. Wait 5 minutes (or modify timeout to 30s for testing)
3. Only node B sends HELLO again
4. Trigger `peersPrune()`
5. Check ESP-NOW peer count

**Test Code (peers.cpp):**
```cpp
void peersPrune(uint32_t olderThanMs){
  Serial.printf("Prune: before=%d peers\n", tbl.size());
  
  // ... pruning logic ...
  
  Serial.printf("Prune: after=%d peers\n", tbl.size());
  
  // Verify ESP-NOW count matches
  esp_now_peer_num_t peer_num;
  esp_now_get_peer_num(&peer_num);
  Serial.printf("ESP-NOW: total=%d encrypted=%d\n", 
    peer_num.total_num, peer_num.encrypt_num);
}
```

**Expected Output:**
```
Before: 4 peers (B, C, D, E)
Prune: before=4 peers
Called esp_now_del_peer for C
Called esp_now_del_peer for D
Called esp_now_del_peer for E
Prune: after=1 peers
ESP-NOW: total=2 encrypted=0  (1 peer + broadcast)
```

**Success Criteria:**
- ✅ Vector size matches ESP-NOW peer count
- ✅ Old peers removed from both structures
- ✅ Active peers retained

---

### Suite 3: Mesh Networking 🔀

#### Test 3.1: CRC16 Deduplication (Drop Duplicates)
**Objective:** Verify duplicate messages dropped

**Setup:** 2 nodes in broadcast range

**Procedure:**
1. Node A: Send DATA (origin=A, seq=1)
2. Node B: Receive and add to dedup cache
3. Node A: Resend same DATA (simulate loop)
4. Node B: Receive again

**Expected Output (Node B):**
```
received DATA origin=a seq=1 crc=0x1234
CRC check: NEW (0)
Processing...

received DATA origin=a seq=1 crc=0x1234
CRC check: DUPLICATE (1)
Duplicate DATA, dropping
```

**Success Criteria:**
- ✅ First message processed
- ✅ Second message dropped (dedup cache hit)
- ✅ No duplicate file created

---

#### Test 3.2: CRC16 Deduplication (Higher TTL Forward)
**Objective:** Verify higher TTL version re-forwarded

**Setup:** 3 nodes (A, B, C) with A and C both forwarding

**Scenario:**
```
    A ────────► B ◄──────── C
  (TTL=3)              (TTL=5)
```

**Procedure:**
1. Node A: Send DATA with TTL=3
2. Node B: Receive, cache CRC with TTL=3
3. Node C: Send same DATA (same origin/seq) with TTL=5
4. Node B: Receive again

**Expected Output (Node B):**
```
received DATA origin=x seq=1 ttl=3 crc=0x1234
CRC check: NEW (0)
Added to dedup cache: ttl=3

received DATA origin=x seq=1 ttl=5 crc=0x1234
CRC check: HIGHER TTL (2)
Updated cache ttl=5
Forwarding with TTL=4...
```

**Success Criteria:**
- ✅ Cache updated with higher TTL
- ✅ Message re-forwarded (better path)
- ✅ Forward uses decremented TTL (4)

---

#### Test 3.3: TTL Decrement and Expiration
**Objective:** Verify TTL decrements on forward and expires

**Setup:** 6 nodes in chain (A→B→C→D→E→F)

**Procedure:**
1. Node A: Send DATA with TTL=5
2. Track TTL at each hop

**Expected Trace:**
```
Node A: Send TTL=5
Node B: Recv TTL=5, Forward TTL=4
Node C: Recv TTL=4, Forward TTL=3
Node D: Recv TTL=3, Forward TTL=2
Node E: Recv TTL=2, Forward TTL=1
Node F: Recv TTL=1, Forward TTL=0
Node G: Never receives (TTL expired)
```

**Verification (Node E):**
```
received DATA ttl=2
TTL after decrement: 1
Forwarding...

received DATA ttl=1
TTL after decrement: 0
TTL expired, deleting file
```

**Success Criteria:**
- ✅ TTL decrements at each hop
- ✅ Message dies after 5 hops
- ✅ File deleted when TTL=0

---

#### Test 3.4: Self-Origin Check (No Loop)
**Objective:** Verify node doesn't forward own messages back to itself

**Setup:** 3 nodes (A, B, C) in triangle topology

**Scenario:**
```
A sends → B forwards → C forwards → A receives own
```

**Procedure:**
1. Node A: Send DATA (origin=A, seq=1)
2. Node B: Forward to C
3. Node C: Forward (broadcast hits A)
4. Node A: Receive own message

**Expected Output (Node A):**
```
sent DATA origin=a5a5a5a5 seq=1

[Later, from C]
received DATA origin=a5a5a5a5 seq=1
Self-origin check: a5a5a5a5 == a5a5a5a5
DATA from self, not forwarding
Dropped
```

**Success Criteria:**
- ✅ Message identified as self-origin
- ✅ Not persisted as forward file
- ✅ Not added to send queue

---

#### Test 3.5: Multi-Hop Forwarding (3-Node Chain)
**Objective:** Verify store-and-forward through relay node

**Setup:** A → B → C (B is relay, out of range A↔C)

**Procedure:**
1. Node A: Send DATA
2. Node B: Receive, persist as /fwd_*, forward to C
3. Node C: Receive, send ACK to B
4. Node B: Receive ACK from C, delete /fwd_*
5. Node B: Forward ACK to A
6. Node A: Receive ACK, delete /rec_*

**Expected Trace:**
```
Node A:
  Send DATA origin=a seq=1 to B
  Wait for ACK...
  Receive ACK from B
  Delete /rec_A_1.bin ✓

Node B:
  Receive DATA from A
  Persist /fwd_A_1.bin
  Forward to C
  Receive ACK from C
  Delete /fwd_A_1.bin ✓
  Forward ACK to A

Node C:
  Receive DATA from B
  Send ACK to B
```

**Success Criteria:**
- ✅ DATA forwarded through relay
- ✅ ACK propagates back
- ✅ All custody files deleted
- ✅ No duplicates

---

### Suite 4: Rate Limiting & Retry 🔄

#### Test 4.1: Rate Limiting (12 msg/min)
**Objective:** Verify rate limiter blocks excess messages

**Procedure:**
1. Generate 15 records on Node A
2. Observe send attempts in 60s window

**Test Code (scheduler.cpp):**
```cpp
// Generate test records
for (int i=0; i<15; i++) {
  makeOneOwnRecord();
}
```

**Expected Output:**
```
Sent 1/15
Sent 2/15
...
Sent 12/15
Rate limit exceeded for origin a5a5a5a5
Skipped 13/15
Rate limit exceeded for origin a5a5a5a5
Skipped 14/15
Rate limit exceeded for origin a5a5a5a5
Skipped 15/15

[After 60s window reset]
Sent 13/15
Sent 14/15
Sent 15/15
```

**Success Criteria:**
- ✅ First 12 messages sent
- ✅ Messages 13-15 blocked
- ✅ Window resets after 60s
- ✅ Remaining messages sent

---

#### Test 4.2: Exponential Backoff
**Objective:** Verify retry delays increase exponentially

**Setup:** 2 nodes, block ACKs from Node B

**Test Code (radio.cpp):**
```cpp
// Temporarily block ACKs
#define TEST_BLOCK_ACK 1

void onRecv(...) {
  if (h.type == MSG_TYPE_ACK) {
  #if TEST_BLOCK_ACK
    Serial.println("TEST: Blocking ACK");
    return;  // Drop ACK
  #endif
  }
}
```

**Procedure:**
1. Node A: Send DATA
2. Block ACK from B
3. Observe retry attempts

**Expected Output:**
```
Send attempt 0 at t=0ms
ACK timeout at t=1000ms
Retry 1, backoff=1000ms
Send attempt 1 at t=2000ms
ACK timeout at t=3000ms
Retry 2, backoff=2000ms
Send attempt 2 at t=5000ms
ACK timeout at t=6000ms
Retry 3, backoff=4000ms
Send attempt 3 at t=10000ms
ACK timeout at t=11000ms
Retry 4, backoff=8000ms
Send attempt 4 at t=19000ms
ACK timeout at t=20000ms
Retry 5, backoff=16000ms
Send attempt 5 at t=36000ms
ACK timeout at t=37000ms
Max retries, giving up
Deleted /rec_A_1.bin
```

**Success Criteria:**
- ✅ Backoff doubles each retry: 1→2→4→8→16s
- ✅ Max 5 retries attempted
- ✅ File deleted after max retries
- ✅ Next message attempted (not stuck)

---

#### Test 4.3: ACK Success Resets Retry Count
**Objective:** Verify successful ACK resets backoff

**Procedure:**
1. Node A: Send DATA (seq=1), gets ACK → retry_count=0
2. Node A: Send DATA (seq=2), timeout → retry_count=1
3. Node A: Retry DATA (seq=2), gets ACK → retry_count=0
4. Node A: Send DATA (seq=3), should use backoff=1000ms (not 2000ms)

**Expected Output:**
```
Send seq=1, backoff=1000ms
ACK received, retry_count=0

Send seq=2, backoff=1000ms
Timeout, retry_count=1

Retry seq=2, backoff=2000ms
ACK received, retry_count=0 ← RESET

Send seq=3, backoff=1000ms ← Back to 1s, not 2s
```

**Success Criteria:**
- ✅ Retry count increments on timeout
- ✅ Retry count resets on ACK
- ✅ Next message starts fresh (1s backoff)

---

### Suite 5: Timing & Synchronization ⏱️

#### Test 5.1: Wrap-Safe Time Checks
**Objective:** Verify timing safe across millis() overflow

**Test Code (scheduler.cpp):**
```cpp
// Simulate near-overflow
void test_wrap_safe() {
  uint32_t fake_now = 0xFFFFFFFE;  // 2ms before overflow
  uint32_t start = fake_now;
  uint32_t target = 5000;
  
  // Simulate time advancing past overflow
  fake_now = 0x00000003;  // 3ms after overflow
  
  uint32_t elapsed = (uint32_t)(fake_now - start);
  Serial.printf("Start=%u Now=%u Elapsed=%u Target=%u\n",
    start, fake_now, elapsed, target);
  
  if (elapsed < target) {
    Serial.println("✓ Wrap-safe works!");
  } else {
    Serial.println("✗ Wrap-safe BROKEN!");
  }
}
```

**Expected Output:**
```
Start=4294967294 Now=3 Elapsed=5 Target=5000
✓ Wrap-safe works!
```

**Success Criteria:**
- ✅ Elapsed time calculated correctly across overflow
- ✅ Loop doesn't exit early

**Real-World Test:**
Run system for 49+ days and verify no timing glitches (impractical, use simulation)

---

#### Test 5.2: Sync Adjustment Clamping
**Objective:** Verify peer sync adjustments clamped to ±GUARD_MS

**Procedure:**
1. Node A: next_wake = 1000000
2. Node B: next_wake = 2000000 (1000s difference)
3. Node A receives HELLO from B
4. Observe sync adjustment

**Expected Output (Node A):**
```
applyPeerSync:
  peer_next_wake = 2000000
  my_next_wake = 1000000
  delta = 1000000 (unclamped)
  
  Clamping: delta > GUARD_MS (500)
  delta = 500 (clamped)
  
  adj = 500 × 0.4 = 200
  new_next_wake = 1000000 + 200 = 1000200
  
Sync adjust: delta=500 adj=200 new_wake=1000200
```

**Success Criteria:**
- ✅ Large delta clamped to GUARD_MS
- ✅ Gradual adjustment (alpha=0.4)
- ✅ No huge time jumps

---

#### Test 5.3: Timer Sanity (LISTEN + DATA < SUPERFRAME)
**Objective:** Verify timing budget coherent

**Config Check:**
```cpp
// config.h
#define SUPERFRAME_MS   15000UL  // Total
#define LISTEN_MS        5000UL  // Listen
#define DATA_WINDOW_MS   3000UL  // Data
#define GUARD_MS          500UL  // Guard

// Budget:
LISTEN_MS + DATA_WINDOW_MS + GUARD_MS = 5000 + 3000 + 500 = 8500ms
8500ms < 15000ms SUPERFRAME ✓

Active duty: 8500 / 15000 = 56.7%
Sleep time: 6500ms
```

**Runtime Verification:**
```
Listen phase start at t=0ms
Listen phase end at t=5000ms ✓
HELLO burst at t=5000-5500ms
Make record at t=5500ms
DATA window at t=5500-8500ms ✓
GC + prune at t=8500ms
Sleep at t=9000ms ✓

Total active: 9000ms < 15000ms ✓
```

**Success Criteria:**
- ✅ No phase overlap
- ✅ Total time < SUPERFRAME_MS
- ✅ Deep sleep engaged (or debug loop)

---

### Suite 6: Stress Testing 💪

#### Test 6.1: 10-Node Mesh
**Objective:** Verify scalability to maximum fleet size

**Setup:** 10 ESP32 boards in mesh

**Procedure:**
1. Power on all 10 nodes
2. Wait for mesh formation (HELLO broadcasts)
3. Generate DATA from 3 random nodes
4. Monitor forwarding and ACKs

**Metrics to Monitor:**
- Peer discovery time (all nodes see all peers)
- Message delivery rate (should be >95%)
- Collision rate (CRC duplicates)
- Memory usage (heap, SPIFFS)

**Expected Behavior:**
```
Node count: 10
Broadcast collisions: ~20% (acceptable)
Unique messages delivered: >95%
Dedup cache hits: ~15%
Average hops to reach all nodes: 2-3
Max hops observed: 5
```

**Success Criteria:**
- ✅ All nodes discover each other within 2 minutes
- ✅ Messages reach all nodes (multi-hop)
- ✅ No infinite loops (dedup working)
- ✅ No memory exhaustion

---

#### Test 6.2: Storage Stress (100+ Records)
**Objective:** Verify SPIFFS performance under load

**Procedure:**
1. Generate 100 sensor records
2. Block ACKs (simulate offline gateway)
3. Attempt sends (rate limited to 12/min)
4. Monitor SPIFFS usage

**Expected Behavior:**
```
Records created: 100
SPIFFS usage: ~5KB (50 bytes/record)
Send attempts: 12/min → 100 records in ~9 minutes
Rate limiting: working (no burst sends)
Storage at 90%: GC triggers (if enabled)
```

**Success Criteria:**
- ✅ All records persisted
- ✅ No SPIFFS corruption
- ✅ Rate limiting enforced
- ✅ GC cleans oldest files (future feature)

---

#### Test 6.3: Continuous Operation (24 Hours)
**Objective:** Verify stability over extended runtime

**Setup:** 3 nodes running for 24 hours

**Configuration:**
```cpp
#define DEBUG_NO_SLEEP 0  // Real sleep
#define SUPERFRAME_MS 120000UL  // 2 min cycles
```

**Procedure:**
1. Start 3 nodes in mesh
2. Generate 1 sensor record per cycle
3. Monitor serial logs remotely
4. Check after 24 hours

**Metrics:**
```
Duration: 24 hours
Cycles: 720 (1 per 2 min)
Records generated: 720 per node
Expected sends: 720 (if all ACK'd)
Sleep/wake cycles: 720
Memory leaks: none (heap stable)
Crashes: none
```

**Success Criteria:**
- ✅ No crashes or reboots
- ✅ Heap usage stable (no leaks)
- ✅ SPIFFS not full (ACKs working)
- ✅ All messages delivered

---

## 📊 Test Results Template

### Single Test Result
```markdown
## Test: [Test ID] - [Test Name]

**Date:** 2024-XX-XX
**Tester:** [Name]
**Hardware:** ESP32-DevKitC, 3 nodes
**Firmware:** commit [hash]

### Result: ✅ PASS / ❌ FAIL

**Observations:**
- [Key finding 1]
- [Key finding 2]

**Logs:**
```
[Paste relevant serial output]
```

**Issues Found:**
- [Issue 1 with severity]
- [Issue 2 with severity]

**Recommendations:**
- [Action item 1]
```

### Full Test Report
```markdown
# Test Report - ESP32 Mesh v1.0

**Date:** 2024-XX-XX
**Tester:** [Name]
**Environment:** [Lab/Field]

| Test ID | Name                          | Result | Notes            |
|---------|-------------------------------|--------|------------------|
| 1.1     | Boot and Init                 | ✅     | All systems OK   |
| 1.2     | HELLO Broadcast               | ✅     | 4 bursts sent    |
| 1.3     | Sensor Data Gen               | ✅     | TTL persisted    |
| 2.1     | ACK File Delete (Own)         | ✅     | Fixed!           |
| 2.2     | ACK File Delete (Fwd)         | ✅     | Fixed!           |
| 2.3     | Thread Safety                 | ✅     | Volatile working |
| 2.4     | Peer Pruning                  | ✅     | ESP-NOW cleaned  |
| 3.1     | Dedup (Drop)                  | ✅     | Duplicates dropped|
| 3.2     | Dedup (Higher TTL)            | ✅     | Re-forwarded     |
| 3.3     | TTL Decrement                 | ✅     | Expires at 0     |
| 3.4     | Self-Origin Check             | ✅     | No loops         |
| 3.5     | Multi-Hop Forward             | ✅     | 3-node chain OK  |
| 4.1     | Rate Limiting                 | ✅     | 12/min enforced  |
| 4.2     | Exponential Backoff           | ✅     | 1→2→4→8→16s      |
| 4.3     | Retry Reset on ACK            | ✅     | Count resets     |
| 5.1     | Wrap-Safe Timing              | ✅     | Overflow safe    |
| 5.2     | Sync Clamping                 | ✅     | ±GUARD_MS        |
| 5.3     | Timer Sanity                  | ✅     | Budget OK        |
| 6.1     | 10-Node Mesh                  | ⏳     | Pending          |
| 6.2     | Storage Stress                | ⏳     | Pending          |
| 6.3     | 24-Hour Continuous            | ⏳     | Pending          |

**Overall: 18/18 core tests PASSED**

**Summary:**
All critical bugs fixed and verified. Mesh networking features working as expected. Ready for field trials.

**Next Steps:**
1. Extended stress testing (10 nodes, 24+ hours)
2. RF range testing
3. Battery life validation
4. Implement security (HMAC)
```

---

## 🛠️ Debugging Tips

### Serial Output Too Verbose
```cpp
// config.h - Reduce verbosity
#define DEBUG_VERBOSE 0  // Disable detailed logs
```

### ACK Not Received
```cpp
// Check if peer exists
void debugPeers() {
  Serial.printf("Peers: %d\n", peersCount());
  esp_now_peer_num_t num;
  esp_now_get_peer_num(&num);
  Serial.printf("ESP-NOW: total=%d\n", num.total_num);
}
```

### SPIFFS Full
```cpp
// List all files
void debugSpiffs() {
  File root = SPIFFS.open("/");
  File f;
  int count = 0;
  while (f = root.openNextFile()) {
    Serial.printf("%s (%d bytes)\n", f.name(), f.size());
    count++;
    f.close();
  }
  Serial.printf("Total: %d files\n", count);
}
```

### Mesh Loops
```cpp
// Track message flow
void onData(mac, h, payload) {
  Serial.printf("DATA: origin=%x seq=%x ttl=%d crc=%04x\n",
    h.origin, h.seq, h.ttl, h.crc16);
  
  int dedup = g_dedup.checkMessage(h.crc16, h.ttl);
  Serial.printf("Dedup result: %d (0=new, 1=dup, 2=higher)\n", dedup);
}
```

---

## 📋 Pre-Deployment Checklist

Before deploying to production:

- [ ] All Suite 1-5 tests pass
- [ ] At least one 24-hour stress test completed
- [ ] Battery life validated (if using battery)
- [ ] RF range tested in deployment environment
- [ ] SPIFFS GC policy tested under full storage
- [ ] Security implemented (HMAC) if required
- [ ] Firmware version tagged and documented
- [ ] Rollback plan prepared
- [ ] Monitoring/logging strategy defined
- [ ] Update AGENT.md with production config

---

**Last Updated:** Based on fixes in this session  
**Test Coverage:** 18 core tests defined  
**Status:** Ready for systematic validation
