# Firmware Code Flow and Logic

This document provides comprehensive flowcharts and diagrams for the firmware code flow, initialization sequence, communication processing, command handling, and automatic relay logic.

---

## Table of Contents

1. [System Initialization Flow](#1-system-initialization-flow)
2. [BLE Communication Flow](#2-ble-communication-flow)
3. [Packet Processing Flow](#3-packet-processing-flow)
4. [Command Processing Flow](#4-command-processing-flow)
5. [Event Processing and Auto Relay Logic](#5-event-processing-and-auto-relay-logic)
6. [Relay Management Flow](#6-relay-management-flow)
7. [Storage Operations Flow](#7-storage-operations-flow)
8. [Main Application Loop](#8-main-application-loop)

---

## 1. System Initialization Flow

### Complete Initialization Sequence

```
┌─────────────────────────────────────────────────────────────────┐
│                         SYSTEM START                            │
│                         (main.c)                                │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                  device_manager_init()                          │
│                  (device_manager.c)                             │
└────────────────────────────┬────────────────────────────────────┘
                             │
         ┌───────────────────┴───────────────────┐
         │                                        │
         ▼                                        ▼
┌─────────────────────┐               ┌─────────────────────┐
│ Step 1: Storage     │               │ Step 2: Terminal    │
│ storage_init()      │               │ terminal_info_init()│
│ • Mount NVS         │               │ • Load defaults    │
│ • Initialize flash │               │ • Load from storage │
└─────────┬───────────┘               └───────────┬──────────┘
          │                                      │
          └──────────────────┬───────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 3: Peripheral Info                                         │
│ peripheral_info_init()                                          │
│ • Initialize runtime data structures                            │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 4: Watchdog (if enabled)                                    │
│ watchdog_init() → watchdog_enable()                             │
│ • Configure watchdog timer                                       │
│ • Enable watchdog                                                │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 5: PWM                                                      │
│ pwm_init()                                                       │
│ • Initialize PWM hardware                                        │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 6: ADC                                                      │
│ adc_init()                                                       │
│ • Initialize ADC hardware                                        │
│ • Configure voltage monitoring channels                          │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 7: Event Notify Manager                                     │
│ event_notify_manager_init()                                      │
│ • Initialize auto relay logic state                              │
│ • Reset event counters                                           │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 8: Relay Manager                                            │
│ relay_init()                                                     │
│ • Configure GPIO pins                                            │
│ • Initialize mutex                                               │
│ • Check stored relay state → Set pending if was ON              │
│ • Set relay to OFF (safe default)                                │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 9: Siren Manager                                            │
│ siren_manager_init()                                             │
│ • Initialize siren control                                      │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 10: Register Callbacks                                      │
│ • Register relay callbacks (turn_on, turn_off)                  │
│ • Register siren callbacks (turn_on, turn_off)                  │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 11: BLE Manager                                             │
│ ble_manager_init()                                               │
│ • Enable BLE stack                                               │
│ • Load BLE settings                                              │
│ • Get device MAC → terminal_info.runtime.macid                   │
│ • Register connection callbacks                                  │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 12: GATT Service                                            │
│ gatt_svc_init()                                                 │
│ • Register GATT service                                          │
│ • Register characteristics                                      │
│ • Set up write/notify callbacks                                 │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│ Step 13: Command Handlers                                        │
│ • cmd_siron_init()                                              │
│ • cmd_relay_init()                                              │
│ • cmd_mac_init()                                                │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    Initialization Complete                       │
│ • device_initialized = true                                      │
│ • current_state = DEVICE_STATE_READY                            │
│ • Feed watchdog                                                  │
│ • Print status                                                   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                   device_manager_start()                         │
│ • ble_manager_start_advertising()                                │
│ • current_state = DEVICE_STATE_RUNNING                          │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    SYSTEM READY                                  │
│                    Enter Main Loop                               │
└─────────────────────────────────────────────────────────────────┘
```

---

## 2. BLE Communication Flow

### BLE Packet Reception and Transmission

```
┌─────────────────────────────────────────────────────────────────┐
│                    BLE Device (Gateway)                          │
│                    Sends BLE Packet                              │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ BLE Protocol
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    Zephyr BLE Stack                             │
│                    (nRF Connect SDK)                             │
│ • Handles BLE connection                                         │
│ • Manages GATT operations                                        │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ GATT Write/Notify
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    GATT Service                                  │
│                    (gatt_svc.c)                                  │
│                                                                   │
│  cmd_data_write_cb()                                             │
│  • Check BLE connection status                                   │
│  • Receive packet data                                            │
│  • Extract RSSI (if available)                                   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ Call packet_parser()
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    Packet Parser                                 │
│                    (packet_parser.c)                             │
│ • Validate packet                                                │
│ • Process packet type                                            │
│ • Generate response (if needed)                                  │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ Return response_packet
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    GATT Service                                  │
│ • Send response via BLE notification                             │
│ • gatt_svc_notify_command()                                      │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ BLE Notification
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    BLE Device (Gateway)                          │
│                    Receives Response                             │
└─────────────────────────────────────────────────────────────────┘
```

### BLE Connection State Management

```
┌─────────────────────────────────────────────────────────────────┐
│              BLE Connection Events                              │
└────────────────────────────┬────────────────────────────────────┘
                             │
         ┌───────────────────┴───────────────────┐
         │                                       │
         ▼                                       ▼
┌──────────────────────┐            ┌──────────────────────┐
│ Connected Event      │            │ Disconnected Event   │
│ (ble_manager.c)      │            │ (ble_manager.c)      │
│                      │            │                      │
│ • Set                │            │ • Clear              │
│   peripheral_info.   │            │   peripheral_info.   │
│   ble_connected=1    │            │   ble_connected=0    │
│ • Update device name │            │ • Trigger auto relay │
│                      │            │   logic (if enabled) │
└──────────────────────┘            └──────────────────────┘
```

---

## 3. Packet Processing Flow

### Packet Parser Main Flow

```
┌─────────────────────────────────────────────────────────────────┐
│              packet_parser(data, len, ...)                      │
│              (packet_parser.c)                                  │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              Input Validation                                    │
│ • Check NULL pointers                                            │
│ • validate_packet_buffer()                                       │
│ • validate_packet_header()                                       │
│ • validate_packet_type()                                         │
│ • validate_packet_payload_length()                               │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ Valid?
         ┌───────────────────┴───────────────────┐
         │                                       │
         ▼ YES                                   ▼ NO
┌──────────────────────┐            ┌──────────────────────┐
│ Extract Packet Type  │            │ Log Error            │
│ Update RSSI          │            │ Return (no response) │
└──────────┬───────────┘            └──────────────────────┘
           │
           │
   ┌───────┴────────┐
   │                │
   ▼                ▼
┌─────────┐    ┌──────────┐
│ Type    │    │ Type     │
│ 0x01    │    │ 0x03     │
│ GW_HEALTH│   │ COMMAND  │
└────┬────┘    └────┬─────┘
     │              │
     │              │
     ▼              ▼
┌─────────────────────────────────────────────────────────────────┐
│          handle_gw_health_packet()                               │
│                                                                   │
│ 1. Validate packet length (14 bytes expected)                    │
│ 2. Extract IMEI (offset 4-11)                                   │
│ 3. Extract status byte (offset 12)                              │
│ 4. Extract speed (offset 13)                                     │
│ 5. Update peripheral_info:                                       │
│    • peripheral_info.imei                                        │
│    • peripheral_info.status                                      │
│    • peripheral_info.speed                                      │
│    • peripheral_info.speed_last_update_ms = k_uptime_get()     │
│ 6. Build health response:                                        │
│    • Get device MAC                                              │
│    • Build sensor data                                           │
│    • Calculate CRC                                               │
│ 7. Notify event manager:                                         │
│    • event_notify_manager_process_event(                         │
│        EVENT_TYPE_PACKET_RECEIVED)                              │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│          handle_command_packet()                                │
│                                                                   │
│ 1. Validate IMEI is set                                         │
│ 2. Extract payload length                                        │
│ 3. Calculate command string length                               │
│ 4. Extract MAC ID (offset 4-9)                                  │
│ 5. Extract command string (offset 10)                            │
│ 6. Validate command string                                       │
│ 7. Process command:                                              │
│    • process_cmd(command_str)                                   │
│ 8. Build response:                                               │
│    • Prepend device MAC (6 bytes)                                │
│    • Append command response content                             │
│ 9. Build final packet with CRC                                   │
└─────────────────────────────────────────────────────────────────┘
```

---

## 4. Command Processing Flow

### Command Handler Flow

```
┌─────────────────────────────────────────────────────────────────┐
│              process_cmd(cmd_raw, rsp_len)                      │
│              (cmd_handler.c)                                     │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              Extract Command and Value                           │
│ • extract_command_value()                                       │
│   - Parse "COMMAND,VALUE" format                                 │
│   - Validate command string                                      │
│   - Validate value (numeric or MAC)                              │
│   - Extract value if present                                     │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ Valid?
         ┌───────────────────┴───────────────────┐
         │                                       │
         ▼ YES                                   ▼ NO
┌──────────────────────┐            ┌──────────────────────┐
│ Lookup Command       │            │ Return                │
│ get_command_entry()  │            │ "Invalid Command"     │
│ (cmd_table.c)        │            │                       │
└──────────┬───────────┘            └──────────────────────┘
           │
           │ Found?
           │
     ┌─────┴─────┐
     │           │
     ▼ YES       ▼ NO
┌─────────┐  ┌──────────┐
│ Execute │  │ Return   │
│ Handler │  │ "Invalid │
│         │  │ Command" │
└────┬────┘  └──────────┘
     │
     │
     ▼
┌─────────────────────────────────────────────────────────────────┐
│              Command Handler Execution                          │
│              (Based on command type)                            │
│                                                                   │
│ ┌─────────────────────────────────────────────────────────────┐ │
│ │ Relay Commands (cmd_relay.c)                                │ │
│ │ • RELAYON → relay_turn_on(EVENT_SOURCE_MANUAL_COMMAND)     │ │
│ │ • RELAYOFF → relay_turn_off()                               │ │
│ └─────────────────────────────────────────────────────────────┘ │
│                                                                   │
│ ┌─────────────────────────────────────────────────────────────┐ │
│ │ Charge Commands (cmd_charge.c)                               │ │
│ │ • CHARGEON → event_notify_manager_process_event(            │ │
│ │              EVENT_TYPE_CHARGE_ON)                          │ │
│ │ • CHARGEOFF → event_notify_manager_process_event(           │ │
│ │               EVENT_TYPE_CHARGE_OFF)                         │ │
│ └─────────────────────────────────────────────────────────────┘ │
│                                                                   │
│ ┌─────────────────────────────────────────────────────────────┐ │
│ │ Siren Commands (cmd_siron.c)                                │ │
│ │ • SRNON → siren_manager_turn_on()                           │ │
│ │ • SRNOFF → siren_manager_turn_off()                         │ │
│ └─────────────────────────────────────────────────────────────┘ │
│                                                                   │
│ ┌─────────────────────────────────────────────────────────────┐ │
│ │ Mode Commands (cmd_config.c)                                │ │
│ │ • SETMODEMANUAL → Set mode to MANUAL                        │ │
│ │ • SETMODEAUTOMATIC → Set mode to AUTOMATIC                  │ │
│ │ • SETMODESERVICE → relay_turn_off() +                       │ │
│ │                    siren_manager_turn_off() +               │ │
│ │                    Set mode to SERVICE                       │ │
│ └─────────────────────────────────────────────────────────────┘ │
│                                                                   │
│ ┌─────────────────────────────────────────────────────────────┐ │
│ │ MAC Commands (cmd_mac.c)                                     │ │
│ │ • SETMAC → Validate and store whitelisted MAC                │ │
│ │ • GETMAC → Return current whitelisted MAC                     │ │
│ └─────────────────────────────────────────────────────────────┘ │
│                                                                   │
│ ┌─────────────────────────────────────────────────────────────┐ │
│ │ System Commands (cmd_system.c)                              │ │
│ │ • FACTORYRESET → storage_erase_all() +                      │ │
│ │                   Reset all to defaults                      │ │
│ │ • GETINFO → Return compact status string                     │ │
│ │ • RESET → sys_reboot(SYS_REBOOT_COLD)                       │ │
│ └─────────────────────────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────┘
```

---

## 5. Event Processing and Auto Relay Logic

### Event Manager Flow

```
┌─────────────────────────────────────────────────────────────────┐
│    event_notify_manager_process_event(event_type, data)         │
│    (event_notify_manager.c)                                      │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │
         ┌───────────────────┴───────────────────┐
         │                                       │
         ▼                                       ▼
┌──────────────────────┐            ┌──────────────────────┐
│ EVENT_TYPE_PACKET_  │            │ EVENT_TYPE_CHARGE_   │
│ RECEIVED             │            │ ON/OFF               │
└───────┬──────────────┘            └───────┬──────────────┘
        │                                   │
        ▼                                   ▼
┌─────────────────────────────────────────────────────────────────┐
│  process_packet_received_event()                                │
│                                                                   │
│  1. Check if relay restoration is pending                        │
│  2. relay_restore_if_valid()                                    │
│     • Check relay_on_pending flag                                │
│     • Check speed validity (< 10 km/h, < 20 sec old)            │
│     • Call relay_turn_on() if valid                              │
│                                                                   │
│  3. SIM Monitoring (if enabled):                                 │
│     • Check status byte for SIM removed                          │
│     • If SIM removed:                                            │
│       - Set sim_removed = true                                  │
│       - Start monitoring for 3 continuous packets                │
│     • If 3 packets received within window:                      │
│       - Trigger relay ON (Scenario C)                           │
│       - Trigger siren ON                                         │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│  process_charge_off_event()                                     │
│                                                                   │
│  (Only in AUTOMATIC mode)                                        │
│                                                                   │
│  Scenario A: 3x Charge Off                                       │
│  ┌────────────────────────────────────────────────────────────┐ │
│  │ 1. Increment charge_off_counter                            │ │
│  │ 2. If counter >= 3 AND auto_relay_charge_off_3x enabled:   │ │
│  │    • notify_relay_turn_on(EVENT_SOURCE_AUTO_CHARGE_OFF_3X) │ │
│  │    • notify_siren_turn_on(EVENT_SOURCE_AUTO_CHARGE_OFF_3X) │ │
│  │    • Reset counter                                          │ │
│  └────────────────────────────────────────────────────────────┘ │
│                                                                   │
│  Scenario B: Charge Off + BLE Disconnect                         │
│  ┌────────────────────────────────────────────────────────────┐ │
│  │ 1. Set charge_off_received = true                          │ │
│  │ 2. If BLE disconnects AND auto_relay_charge_ble enabled:   │ │
│  │    • Start auto_timer (60 sec timeout)                     │ │
│  │    • On timeout:                                            │ │
│  │      - notify_relay_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE)  │ │
│  │      - notify_siren_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE)  │ │
│  └────────────────────────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│  process_charge_on_event()                                       │
│                                                                   │
│  (Only in AUTOMATIC mode)                                        │
│                                                                   │
│  1. Cancel Scenario A:                                          │
│     • charge_off_counter = 0                                    │
│     • charge_off_sequence_active = false                         │
│                                                                   │
│  2. Cancel Scenario B:                                           │
│     • charge_off_received = false                                │
│     • auto_timer_active = false                                  │
│                                                                   │
│  3. Check if relay was auto-triggered:                          │
│     • If relay_triggered_mode is AUTO_*:                        │
│       - notify_relay_turn_off()                                  │
│                                                                   │
│  4. Check if siren is ON:                                        │
│     • If siren is ON:                                            │
│       - notify_siren_turn_off()                                  │
└─────────────────────────────────────────────────────────────────┘
```

### Auto Logic Processing (Periodic)

```
┌─────────────────────────────────────────────────────────────────┐
│    event_notify_manager_process_auto_logic()                    │
│    (Called every 100ms from main loop)                          │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│  Check Scenario B Timer (Charge Off + BLE Disconnect)           │
│                                                                   │
│  If auto_timer_active:                                            │
│    • Check if timeout (60 seconds)                              │
│    • If timeout AND charge_off_received:                        │
│      - notify_relay_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE)      │
│      - notify_siren_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE)      │
│      - Reset timer state                                         │
│                                                                   │
│  Check Scenario A Window (3x Charge Off)                        │
│    • If charge_off_sequence_active:                              │
│      - Check if time window exceeded (5 seconds)                │
│      - If exceeded: Reset counter and sequence                  │
│                                                                   │
│  Check Scenario C Window (SIM Remove + 3 Packets)              │
│    • If sim_monitoring_active:                                   │
│      - Check if time window exceeded (10 seconds)              │
│      - If exceeded: Reset counter and monitoring                │
└─────────────────────────────────────────────────────────────────┘
```

---

## 6. Relay Management Flow

### Relay Turn On Flow

```
┌─────────────────────────────────────────────────────────────────┐
│              relay_turn_on(source)                              │
│              (relay_manager.c)                                   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              Acquire Mutex                                      │
│              k_mutex_lock(&relay_operation_mutex, K_NO_WAIT)   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ Locked?
         ┌───────────────────┴───────────────────┐
         │                                       │
         ▼ YES                                   ▼ NO
┌──────────────────────┐            ┌──────────────────────┐
│ Check Already ON     │            │ Return false         │
│ (Idempotent)         │            │ (Operation in        │
│                      │            │  progress)          │
└──────────┬───────────┘            └──────────────────────┘
           │
           │ Already ON?
           │
     ┌─────┴─────┐
     │           │
     ▼ YES       ▼ NO
┌─────────┐  ┌──────────┐
│ Return │  │ Continue │
│ true   │  │          │
└────────┘  └────┬─────┘
                │
                ▼
┌─────────────────────────────────────────────────────────────────┐
│              Speed Validation                                    │
│              relay_is_speed_valid()                              │
│                                                                   │
│  1. Check if speed was updated:                                  │
│     • peripheral_info.speed_last_update_ms != 0                 │
│                                                                   │
│  2. Check time validity:                                          │
│     • current_time - speed_last_update_ms <= 20000ms             │
│                                                                   │
│  3. Check speed threshold:                                        │
│     • peripheral_info.speed < 10 km/h                            │
│                                                                   │
│  Return: true if all checks pass, false otherwise                │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ Valid?
         ┌───────────────────┴───────────────────┐
         │                                       │
         ▼ YES                                   ▼ NO
┌──────────────────────┐            ┌──────────────────────┐
│ Hardware Control     │            │ Release mutex        │
│                      │            │ Return false         │
│ • GPIO scr_realy=1   │            │                      │
│ • GPIO boost_enable=1│            │                      │
│ • Wait 100ms         │            │                      │
│ • GPIO boost_enable=0│            │                      │
└──────────┬───────────┘            └──────────────────────┘
           │
           ▼
┌─────────────────────────────────────────────────────────────────┐
│              Update Storage                                      │
│ • terminal_info.config.relay_settings.relay_status = ON        │
│ • terminal_info.config.relay_settings.relay_triggered_mode     │
│ • terminal_info.config.relay_settings.relay_on_pending = false │
│ • storage_save_device_config()                                   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              Release Mutex                                      │
│              k_mutex_unlock(&relay_operation_mutex)             │
│                                                                   │
│              Return true                                         │
└─────────────────────────────────────────────────────────────────┘
```

### Relay Turn Off Flow

```
┌─────────────────────────────────────────────────────────────────┐
│              relay_turn_off()                                    │
│              (relay_manager.c)                                   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              Acquire Mutex                                      │
│              k_mutex_lock(&relay_operation_mutex, K_NO_WAIT)   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ Locked?
         ┌───────────────────┴───────────────────┐
         │                                       │
         ▼ YES                                   ▼ NO
┌──────────────────────┐            ┌──────────────────────┐
│ Hardware Control     │            │ Return (already      │
│                      │            │  processing)         │
│ • GPIO scr_realy=0   │            │                      │
└──────────┬───────────┘            └──────────────────────┘
           │
           ▼
┌─────────────────────────────────────────────────────────────────┐
│              Update Storage                                      │
│ • terminal_info.config.relay_settings.relay_status = OFF       │
│ • terminal_info.config.relay_settings.relay_triggered_mode =   │
│   RELAY_TRIGGER_NONE                                            │
│ • terminal_info.config.relay_settings.relay_on_pending = false │
│ • storage_save_device_config()                                   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              Release Mutex                                      │
│              k_mutex_unlock(&relay_operation_mutex)             │
└─────────────────────────────────────────────────────────────────┘
```

### Relay Initialization and Restore

```
┌─────────────────────────────────────────────────────────────────┐
│              relay_init()                                        │
│              (relay_manager.c)                                   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│  1. Configure GPIO pins                                          │
│     • boost_enable (GPIO output)                                 │
│     • scr_realy (GPIO output)                                   │
│                                                                   │
│  2. Initialize mutex                                             │
│     • k_mutex_init(&relay_operation_mutex)                       │
│                                                                   │
│  3. Set relay to OFF (safe default)                              │
│     • gpio_pin_set_dt(&scr_realy, 0)                            │
│                                                                   │
│  4. Check stored relay state:                                    │
│     If terminal_info.config.relay_settings.relay_status == ON:  │
│       • Set relay_on_pending = true                              │
│       • Set relay_status = OFF (hardware is OFF)                │
│       • Save to storage                                          │
│     Else:                                                        │
│       • Set relay_on_pending = false                            │
│       • Set relay_triggered_mode = RELAY_TRIGGER_NONE            │
│       • Save to storage                                          │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│              relay_restore_if_valid()                           │
│              (relay_manager.c)                                   │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│  1. Check if restoration is pending:                             │
│     • relay_on_pending == true?                                  │
│                                                                   │
│  2. Check if relay was ON in storage:                            │
│     • relay_status == ON?                                         │
│                                                                   │
│  3. If both true, call:                                           │
│     • relay_turn_on(triggered_mode)                               │
│       - This will validate speed                                 │
│       - Turn on hardware if valid                                │
│       - Clear pending flag                                       │
└─────────────────────────────────────────────────────────────────┘
```

---

## 7. Storage Operations Flow

### Storage Save Flow

```
┌─────────────────────────────────────────────────────────────────┐
│              storage_save_device_config(config)                 │
│              (storage.c)                                         │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              storage_write(STORAGE_KEY_DEVICE_CONFIG,           │
│                            config,                              │
│                            sizeof(device_config_storage_t),     │
│                            verify=true)                          │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│  1. Delete existing key (clean write):                           │
│     • nvs_delete(&fs, key)                                       │
│                                                                   │
│  2. Write new data:                                              │
│     • nvs_write(&fs, key, data, size)                            │
│                                                                   │
│  3. If write fails:                                              │
│     • Retry with reinitialization (up to 3 times)               │
│                                                                   │
│  4. Verify data (if verify=true):                                │
│     • Wait 50ms (flash settle time)                              │
│     • Read back data                                             │
│     • Compare with written data                                  │
│     • If verification fails:                                     │
│       - Retry write+verify (up to 3 times)                       │
│                                                                   │
│  5. Update statistics                                            │
└─────────────────────────────────────────────────────────────────┘
```

### Storage Load Flow

```
┌─────────────────────────────────────────────────────────────────┐
│              storage_load_device_config(config)                 │
│              (storage.c)                                          │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              storage_read(STORAGE_KEY_DEVICE_CONFIG,            │
│                           config,                                │
│                           sizeof(device_config_storage_t))      │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│  1. Read data from NVS:                                          │
│     • nvs_read(&fs, key, buffer, size)                          │
│                                                                   │
│  2. Check if read successful:                                    │
│     • If successful: Return size read                            │
│     • If failed: Return error code                              │
│                                                                   │
│  3. terminal_info_init() uses this:                              │
│     • Load defaults first                                        │
│     • If storage_load_device_config() succeeds:                  │
│       - Overwrite defaults with stored values                   │
│     • If storage_load_device_config() fails:                     │
│       - Use defaults                                             │
└─────────────────────────────────────────────────────────────────┘
```

---

## 8. Main Application Loop

### Main Loop Processing

```
┌─────────────────────────────────────────────────────────────────┐
│                         Main Loop                                │
│                         (main.c)                                 │
│                                                                   │
│  while (1) {                                                     │
│      device_manager_process();                                   │
│      k_msleep(100);  // 100ms delay                              │
│  }                                                               │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│              device_manager_process()                           │
│              (device_manager.c)                                  │
│                                                                   │
│  (Called every 100ms)                                            │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│  1. Check device state:                                          │
│     • If not RUNNING: return                                     │
│                                                                   │
│  2. Process auto logic:                                          │
│     • event_notify_manager_process_auto_logic()                 │
│       - Check Scenario B timer (charge off + BLE disconnect)    │
│       - Check Scenario A window (3x charge off)                 │
│       - Check Scenario C window (SIM remove + 3 packets)        │
│                                                                   │
│  3. Process siren auto logic:                                    │
│     • siren_manager_process_auto_logic()                        │
│       - Check 2-minute siren timer                              │
│       - Auto turn off if timeout                                │
│                                                                   │
│  4. Update ADC readings (periodic):                              │
│     • If time elapsed >= reading_interval_ms:                    │
│       - adc_update_terminal_info()                              │
│       - Read all voltage channels                                │
│       - Update terminal_info.runtime voltages                    │
│                                                                   │
│  5. Print status (periodic):                                     │
│     • If time elapsed >= status_print_interval_ms:              │
│       - device_manager_print_status()                           │
│       - Log comprehensive device status                         │
│                                                                   │
│  6. Feed watchdog (periodic):                                    │
│     • If watchdog enabled:                                       │
│       - watchdog_feed()                                          │
└─────────────────────────────────────────────────────────────────┘
```

---

## Summary

This document provides comprehensive flowcharts for:

1. **System Initialization**: Complete 13-step initialization sequence
2. **BLE Communication**: Packet reception, processing, and transmission
3. **Packet Processing**: Validation, parsing, and response generation
4. **Command Processing**: Command extraction, validation, and execution
5. **Event Processing**: Auto relay logic with 3 scenarios (A, B, C)
6. **Relay Management**: Turn on/off with speed validation and mutex protection
7. **Storage Operations**: Save/load with verification and retry logic
8. **Main Loop**: Periodic processing of auto logic, ADC updates, and watchdog

All flows include error handling, validation checks, and state management to ensure reliable operation.

---

**Document Version**: 1.0  
**Last Updated**: 2024  
**Firmware Version**: AG v3.0

