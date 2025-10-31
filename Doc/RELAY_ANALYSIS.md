# Relay Functionality Analysis

## Overview
This document provides a comprehensive analysis of all relay ON/OFF paths, precedence of different modes, and potential threats/issues in the relay functionality.

---

## 1. RELAY ON - All Possible Ways

### 1.1 Manual Command (RELAYON)
**Source:** `EVENT_SOURCE_MANUAL_COMMAND`  
**Trigger:** User command via BLE packet `"RELAYON"`  
**Location:** `cmd_relay.c::handle_relay_on()`  
**Mode Restrictions:**
- ✅ Works in: `MODE_MANUAL`, `MODE_AUTOMATIC`
- ❌ Blocked in: `MODE_SERVICE`
- ❌ Blocked in: Invalid/Unknown modes

**Validation Checks:**
1. Device mode check (must be MANUAL or AUTOMATIC)
2. Speed validity check (speed must be updated within 20 seconds)
3. Speed threshold check (speed must be < 10 km/h)

**Flow:**
```
RELAYON command → handle_relay_on()
  → relay_turn_on(EVENT_SOURCE_MANUAL_COMMAND)
    → Acquire mutex (prevents race conditions)
    → Check if already ON (idempotent - return if already ON)
    → relay_is_speed_valid() (checks both 20 sec window AND < 10 km/h threshold)
    → GPIO control (scr_realy, boost_enable)
    → Update storage (relay_status=ON, relay_triggered_mode=MANUAL_COMMAND, relay_on_pending=false)
    → Release mutex
```

---

### 1.2 Auto: 3x Charge Off Packets (Scenario A)
**Source:** `EVENT_SOURCE_AUTO_CHARGE_OFF_3X`  
**Trigger:** 3 continuous charge off packets received  
**Location:** `event_notify_manager.c::process_charge_off_event()`  
**Mode Restrictions:**
- ✅ Works in: `MODE_AUTOMATIC` only
- ❌ Blocked in: `MODE_MANUAL`, `MODE_SERVICE`

**Configuration Requirements:**
- `auto_relay_charge_off_3x` must be `true` in storage
- Must receive 3 charge off packets within `auto_timeout_ms` window

**Validation Checks:**
1. Automatic mode check
2. Auto relay 3x enabled check
3. Charge off counter >= 3
4. Speed validity check (20 sec window) - **via relay_turn_on()**
5. Speed threshold check (< 10 km/h) - **via relay_turn_on()**

**Flow:**
```
CHARGE OFF packet → process_charge_off_event()
  → Increment counter
  → Check if counter >= 3 AND auto_relay_charge_off_3x enabled
    → notify_relay_turn_on(EVENT_SOURCE_AUTO_CHARGE_OFF_3X)
      → relay_turn_on()
        → Acquire mutex (prevents race conditions)
        → Check if already ON (idempotent - return if already ON)
        → relay_is_speed_valid() (checks both 20 sec window AND < 10 km/h threshold)
        → GPIO control (scr_realy, boost_enable)
        → Update storage
        → Release mutex
```

---

### 1.3 Auto: Charge Off + BLE Disconnect + Timeout (Scenario B)
**Source:** `EVENT_SOURCE_AUTO_CHARGE_BLE`  
**Trigger:** Charge off packet → BLE disconnect → Auto timeout expires  
**Location:** `event_notify_manager.c::event_notify_manager_process_auto_logic()`  
**Mode Restrictions:**
- ✅ Works in: `MODE_AUTOMATIC` only
- ❌ Blocked in: `MODE_MANUAL`, `MODE_SERVICE`

**Configuration Requirements:**
- `auto_relay_charge_ble` must be `true` in storage
- Sequence: Charge OFF received → BLE disconnect → Wait for timeout

**Validation Checks:**
1. Automatic mode check
2. Auto relay BLE enabled check
3. Charge off received flag check
4. BLE disconnected flag check
5. Auto timer active and timeout expired
6. Speed validity check (20 sec window) - **via relay_turn_on()**
7. Speed threshold check (< 10 km/h) - **via relay_turn_on()**

**Flow:**
```
CHARGE OFF packet → process_charge_off_event()
  → Set charge_off_received = true
BLE DISCONNECT → process_ble_disconnected_event()
  → Set ble_disconnected = true
  → Start auto timer (if charge_off_received && auto_relay_charge_ble enabled)
Periodic processing → event_notify_manager_process_auto_logic()
  → Check timer expired
    → notify_relay_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE)
      → relay_turn_on()
        → Acquire mutex (prevents race conditions)
        → Check if already ON (idempotent - return if already ON)
        → relay_is_speed_valid() (checks both 20 sec window AND < 10 km/h threshold)
        → GPIO control (scr_realy, boost_enable)
        → Update storage
        → Release mutex
```

---

### 1.4 Auto: SIM Remove + 3 Packets (Scenario C)
**Source:** `EVENT_SOURCE_AUTO_SIM_REMOVE`  
**Trigger:** SIM removed → 3 packets received  
**Location:** `event_notify_manager.c::process_packet_received_event()`  
**Mode Restrictions:**
- ✅ Works in: `MODE_AUTOMATIC` only
- ❌ Blocked in: `MODE_MANUAL`, `MODE_SERVICE`

**Configuration Requirements:**
- `auto_relay_sim_remove` must be `true` in storage
- Must receive `sim_packet_trigger_count` packets (default: 3) after SIM remove

**Validation Checks:**
1. Automatic mode check
2. Auto relay SIM enabled check
3. SIM removed flag check
4. SIM monitoring active check
5. Packet counter >= sim_packet_trigger_count
6. Speed validity check (20 sec window) - **via relay_turn_on()**
7. Speed threshold check (< 10 km/h) - **via relay_turn_on()**

**Flow:**
```
SIM REMOVED event → process_sim_removed_event()
  → Set sim_removed = true, sim_monitoring_active = true
PACKET RECEIVED → process_packet_received_event()
  → Increment sim_packet_counter
  → Check if counter >= sim_packet_trigger_count AND auto_relay_sim_remove enabled
    → notify_relay_turn_on(EVENT_SOURCE_AUTO_SIM_REMOVE)
      → relay_turn_on()
        → Acquire mutex (prevents race conditions)
        → Check if already ON (idempotent - return if already ON)
        → relay_is_speed_valid() (checks both 20 sec window AND < 10 km/h threshold)
        → GPIO control (scr_realy, boost_enable)
        → Update storage
        → Release mutex
```

---

### 1.5 Post-Reboot Restoration
**Source:** Preserved from storage (`relay_triggered_mode`)  
**Trigger:** System reboot when relay was ON before reboot  
**Location:** `relay_manager.c::relay_restore_if_valid()`  
**Mode Restrictions:**
- Works in: All modes (restoration is mode-agnostic)

**Prerequisites:**
1. `relay_status` = `RELAY_STATUS_ON` in storage (from previous session)
2. `relay_on_pending` = `true` (set during init if relay was ON)
3. A packet must be received (triggers `process_packet_received_event()`)
4. Speed must be valid (updated within 20 seconds)
5. Speed must be < 10 km/h

**Flow:**
```
REBOOT → relay_init()
  → If relay_status == ON in storage:
    → Set relay_status = OFF (hardware is OFF)
    → Set relay_on_pending = true
    → Save to storage
    → Hardware stays OFF (default safe state)
PACKET RECEIVED → process_packet_received_event()
  → relay_restore_if_valid()
    → Check relay_on_pending == true
    → relay_turn_on() (with preserved trigger mode)
      → Acquire mutex
      → Check if already ON (should be OFF at this point)
      → relay_is_speed_valid() (checks both 20 sec window AND < 10 km/h threshold)
      → GPIO control
      → Update storage (relay_on_pending=false, relay_status=ON)
      → Release mutex
```

**✅ FIXED:** Restoration now checks both speed validity (20 sec window) AND speed threshold (< 10 km/h) via `relay_turn_on()`, which calls `relay_is_speed_valid()`.

---

## 2. RELAY OFF - All Possible Ways

### 2.1 Manual Command (RELAYOFF)
**Source:** User command via BLE packet `"RELAYOFF"`  
**Location:** `cmd_relay.c::handle_relay_off()`  
**Mode Restrictions:**
- ✅ Works in: `MODE_MANUAL`, `MODE_AUTOMATIC`
- ❌ Blocked in: `MODE_SERVICE`

**Flow:**
```
RELAYOFF command → handle_relay_off()
  → relay_turn_off()
    → Acquire mutex (prevents race conditions)
    → GPIO control (scr_realy = 0)
    → Update storage (relay_status=OFF, relay_triggered_mode=NONE, relay_on_pending=false)
    → Release mutex
```

---

### 2.2 Auto Relay Turn-Off (Charge On Event)
**Source:** Charge ON packet received  
**Location:** `event_notify_manager.c::process_charge_on_event()`  
**Mode Restrictions:**
- ✅ Works in: `MODE_AUTOMATIC` only

**Conditions:**
- Relay must be ON (`relay_status == ON`)
- Relay must have been triggered by auto logic:
  - `relay_triggered_mode == RELAY_TRIGGER_AUTO_CHARGE_OFF_3X` OR
  - `relay_triggered_mode == RELAY_TRIGGER_AUTO_CHARGE_BLE` OR
  - `relay_triggered_mode == RELAY_TRIGGER_AUTO_SIM_REMOVE`

**Flow:**
```
CHARGE ON packet → process_charge_on_event()
  → Check relay_triggered_mode is auto (3X/BLE/SIM)
    → notify_relay_turn_off()
      → relay_turn_off()
        → Acquire mutex (prevents race conditions)
        → GPIO control (scr_realy = 0)
        → Update storage (relay_status=OFF, relay_triggered_mode=NONE, relay_on_pending=false)
        → Release mutex
```

**Note:** Manual relay ON (`RELAY_TRIGGER_MANUAL_COMMAND`) is NOT turned off by charge ON.

---

## 3. PRECEDENCE OF RELAY ON MODES

### Priority Order (High to Low):
1. **Manual Command (RELAYON)** - Highest priority
   - Can override any auto-triggered relay state
   - Requires speed validation and threshold checks

2. **Post-Reboot Restoration** - Medium-high priority
   - Automatic restoration attempt on first packet after reboot
   - Requires valid speed (but bypasses threshold check!)
   - Preserves original trigger mode

3. **Auto: 3x Charge Off** - Medium priority
   - Requires 3 consecutive charge off packets
   - Only in AUTOMATIC mode

4. **Auto: Charge Off + BLE Disconnect** - Medium priority
   - Requires charge off + BLE disconnect + timeout
   - Only in AUTOMATIC mode

5. **Auto: SIM Remove + Packets** - Medium priority
   - Requires SIM remove + packet count
   - Only in AUTOMATIC mode

### Important Notes:
- **All relay ON operations require speed checks:**
  - Speed must be updated within 20 seconds
  - Speed must be < 10 km/h
  - Both checks are performed by `relay_is_speed_valid()` function
  
- **Mutex Protection:**
  - All relay operations (turn on/off) are protected by `relay_operation_mutex`
  - Prevents race conditions when multiple auto scenarios trigger simultaneously
  - Uses `K_NO_WAIT` - if mutex is busy, operation is skipped (prevents blocking)
  
- **Idempotent Operation:**
  - `relay_turn_on()` checks if relay is already ON before attempting operation
  - If already ON, preserves the original trigger source and returns success
  - Prevents duplicate operations and storage conflicts

---

## 4. POTENTIAL THREATS AND ISSUES

### 4.1 Critical Issues

#### ⚠️ **Issue #1: No Hardware State Verification**
**Problem:** Code assumes GPIO state matches storage state  
**Impact:** If hardware fails or GPIO gets stuck, storage state becomes inaccurate  
**Risk Level:** 🟡 **MEDIUM**  
**Suggestion:** Add periodic hardware state verification or GPIO read-back

---

### 4.2 Medium Priority Issues

#### ⚠️ **Issue #2: GPIO Error Handling Incomplete**
**Location:** `relay_turn_off()`, `relay_init()`  
**Problem:** 
- In `relay_turn_off()`: If GPIO write fails (line 168), function returns early but mutex is unlocked
- In `relay_turn_on()`: GPIO operations are performed, but if they fail, storage is still updated (lines 140-145)
- Impact:** Inconsistent state (storage says ON but hardware is OFF or vice versa)  
**Risk Level:** 🟡 **MEDIUM**  
**Fix Required:** 
- Update storage only after successful GPIO operations
- Check GPIO operation return values before updating storage

---

#### ⚠️ **Issue #3: Pending Flag Not Cleared on Failed Restoration**
**Location:** `relay_restore_if_valid()`  
**Problem:** If restoration fails multiple times (e.g., speed check fails), `relay_on_pending` stays true indefinitely  
**Impact:** System keeps trying to restore on every packet received  
**Risk Level:** 🟢 **LOW**  
**Current Behavior:** 
- Restoration is attempted on every packet until successful
- If speed is never valid, restoration will keep retrying indefinitely
**Suggestion:** Add retry counter or timeout for pending restoration (e.g., clear pending after N failed attempts or after timeout period)

---

#### ⚠️ **Issue #4: No Mode Validation in Auto Scenarios**
**Location:** `event_notify_manager.c`  
**Problem:** Auto relay scenarios check mode, but if mode changes during sequence, behavior is undefined  
**Impact:** Auto relay may trigger after mode change  
**Risk Level:** 🟢 **LOW**  
**Current Behavior:** Mode is checked at trigger time, not during sequence

---

#### ⚠️ **Issue #5: Speed Threshold is Hardcoded**
**Location:** `relay_manager.c::SPEED_THRESHOLD`  
**Problem:** Speed threshold (10 km/h) is hardcoded, not configurable  
**Impact:** Cannot adjust threshold per application  
**Risk Level:** 🟢 **LOW** (if 10 km/h is always acceptable)

---

## 5. RECOMMENDATIONS

### Immediate Fixes (High Priority):
1. ⚠️ **Fix Issue #1:** Add periodic hardware state verification (PENDING)
2. ⚠️ **Fix Issue #2:** Update storage only after successful GPIO operations (PENDING)

### Short-term Improvements:
1. ⚠️ **Fix Issue #3:** Add retry counter for failed restoration attempts (PENDING)
2. ⚠️ **Fix Issue #4:** Add mode validation during auto scenarios sequence (PENDING)

---

## 6. RELAY STATE DIAGRAM

```
[OFF] ←─────────────────────────────────────────┐
  │                                               │
  │ RELAYOFF command                             │
  │ Charge ON (if auto-triggered)                │
  │                                               │
  ↓                                               │
[PENDING] ──(valid speed + < 10 km/h)─────────→ [ON]
  │                                               │
  │ (Post-reboot, relay was ON)                  │
  │                                               │
  │ RELAYON command                               │
  │ Auto: 3x Charge Off                           │
  │ Auto: Charge Off + BLE Disconnect             │
  │ Auto: SIM Remove + Packets                    │
  │                                               │
  └───────────────────────────────────────────────┘
```

---

## 7. SUMMARY TABLE

| Trigger Method | Mode | Speed Validity | Speed Threshold | Storage Update | Priority |
|---------------|------|----------------|-----------------|----------------|----------|
| Manual RELAYON | MANUAL/AUTO | ✅ Required | ✅ Required | ✅ Yes | High |
| Auto: 3x Charge Off | AUTO only | ✅ Required | ✅ Required | ✅ Yes | Medium |
| Auto: Charge+BLE | AUTO only | ✅ Required | ✅ Required | ✅ Yes | Medium |
| Auto: SIM+Packets | AUTO only | ✅ Required | ✅ Required | ✅ Yes | Medium |
| Post-Reboot Restore | All | ✅ Required | ✅ Required | ✅ Yes | High |
| Manual RELAYOFF | MANUAL/AUTO | ❌ N/A | ❌ N/A | ✅ Yes | High |
| Auto: Charge ON | AUTO only | ❌ N/A | ❌ N/A | ✅ Yes | Medium |

---

**Document Version:** 2.0  
**Last Updated:** Updated to reflect current implementation with mutex protection and idempotent operations  
**Author:** 

**Key Updates in v2.0:**
- Updated function names: `relay_manager_*` → `relay_*`
- Documented mutex protection for all relay operations
- Documented idempotent operation in `relay_turn_on()`
- Fixed restoration speed check documentation (now checks both time and threshold)
- Added service mode enhancement (auto turn-off relay/siren)
- Updated all flow diagrams to reflect current implementation

