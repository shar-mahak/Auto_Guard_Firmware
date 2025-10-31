# Auto-Guard Firmware Architecture Documentation

## Table of Contents

1. [Overview](#overview)
2. [System Architecture](#system-architecture)
3. [Module Organization](#module-organization)
4. [Initialization Flow](#initialization-flow)
5. [Communication Flow](#communication-flow)
6. [Command Processing Flow](#command-processing-flow)
7. [Configuration System](#configuration-system)
8. [Features](#features)
9. [Key Points for Adding New Configuration](#key-points-for-adding-new-configuration)
10. [Storage System](#storage-system)
11. [Development Guidelines](#development-guidelines)

---

## Overview

The Auto-Guard Firmware (v3.0) is a Zephyr RTOS-based embedded system for nRF52832 microcontroller. The firmware provides:

- **BLE Communication**: Secure Bluetooth Low Energy communication with gateway devices
- **Relay Control**: Manual and automatic relay control with multiple trigger conditions
- **Siren Control**: Manual and automatic siren activation
- **Voltage Monitoring**: Multi-channel ADC for monitoring power, battery, and ignition voltages
- **Event Management**: Automated event detection and response system
- **Persistent Storage**: Non-volatile configuration storage using NVS

---

## System Architecture

### High-Level Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     Application Layer                        │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐     │
│  │   Commands   │  │   Hardware   │  │ Management   │     │
│  │   Handler    │  │   Drivers    │  │   Modules     │     │
│  └──────────────┘  └──────────────┘  └──────────────┘     │
└─────────────────────────────────────────────────────────────┘
                           │
                           ▼
┌─────────────────────────────────────────────────────────────┐
│                     Core Layer                               │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐     │
│  │   Device     │  │  Terminal    │  │ Peripheral   │     │
│  │   Manager    │  │    Info      │  │    Info      │     │
│  └──────────────┘  └──────────────┘  └──────────────┘     │
└─────────────────────────────────────────────────────────────┘
                           │
                           ▼
┌─────────────────────────────────────────────────────────────┐
│                 Communication Layer                          │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐     │
│  │    BLE       │  │   Packet     │  │  Response    │     │
│  │   Manager    │  │   Parser     │  │   Builder    │     │
│  └──────────────┘  └──────────────┘  └──────────────┘     │
└─────────────────────────────────────────────────────────────┘
                           │
                           ▼
┌─────────────────────────────────────────────────────────────┐
│                  Storage & Hardware                         │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐     │
│  │    NVS       │  │     ADC      │  │   Watchdog   │     │
│  │   Storage    │  │   Hardware   │  │   Hardware   │     │
│  └──────────────┘  └──────────────┘  └──────────────┘     │
└─────────────────────────────────────────────────────────────┘
```

### Entry Point

The firmware starts at `main()` in `firmware/src/main.c`:

1. Initializes `device_manager` (orchestrates all modules)
2. Starts BLE advertising
3. Enters main loop processing device manager tasks

---

## Module Organization

The firmware is organized into logical modules:

### 1. **Core Modules** (`firmware/src/core/`)

#### `device_manager.c`
- **Purpose**: Central orchestrator for all system modules
- **Responsibilities**:
  - Initialize all subsystems in correct order
  - Manage device state (INITIALIZING → READY → RUNNING)
  - Process periodic tasks (ADC reads, status printing, watchdog feed)
  - Provide system status information

#### `terminal_info.c`
- **Purpose**: Global configuration and runtime data management
- **Key Structures**:
  - `device_config_storage_t`: Persistent configuration (packed, 17 bytes)
  - `device_config_runtime_t`: Runtime configuration and state
  - `terminal_info_t`: Combined structure containing both

#### `peripheral_info.c`
- **Purpose**: Peripheral device state tracking
- **Tracks**: IMEI, speed, status flags, charge count, connection states

### 2. **Communication Modules** (`firmware/src/communication/`)

#### `ble_manager.c`
- **Purpose**: BLE stack initialization and management
- **Features**:
  - BLE advertising and connection handling
  - Security (passkey, whitelisting)
  - Device MAC address retrieval
  - Dynamic device name generation

#### `packet_parser.c`
- **Purpose**: Parse incoming BLE packets
- **Handles**:
  - GW Health packets (type 0x01)
  - Command packets (type 0x03)
  - CRC validation
  - Command extraction

#### `response_builder.c`
- **Purpose**: Build response packets
- **Features**:
  - Health response packet construction
  - Command response packet construction
  - MAC address inclusion in responses

#### `gatt_svc.c`
- **Purpose**: GATT service implementation
- **Features**: Custom BLE service with notification support

### 3. **Command Modules** (`firmware/src/command/`)

#### `cmd_handler.c`
- **Purpose**: Command dispatcher
- **Process**:
  1. Parse command string (extract command and value)
  2. Validate input
  3. Lookup handler in command table
  4. Dispatch to appropriate handler

#### `cmd_table.c`
- **Purpose**: Command registration table
- **Contains**: Command strings mapped to handler functions

#### Command-Specific Modules:
- `cmd_config.c`: Configuration commands (mode, BLE settings, auto relay)
- `cmd_relay.c`: Relay control commands
- `cmd_siron.c`: Siren control commands
- `cmd_mac.c`: MAC address management commands
- `cmd_charge.c`: Charge status commands

### 4. **Hardware Modules** (`firmware/src/hardware/`)

#### `adc.c`
- **Purpose**: Multi-channel ADC for voltage monitoring
- **Channels**: Power in, Internal battery, Ignition in/out, Boost out
- **Updates**: `terminal_info.runtime` with voltage readings

#### `pwm.c`
- **Purpose**: PWM control for boost converter
- **Features**: Duty cycle control for voltage regulation

#### `watchdog.c`
- **Purpose**: Watchdog timer management
- **Features**: Auto-feed, timeout configuration

### 5. **Management Modules** (`firmware/src/management/`)

#### `relay_manager.c`
- **Purpose**: Relay control logic
- **Features**:
  - Manual and automatic relay control
  - Auto-off timer
  - Trigger mode tracking

#### `siren_manager.c`
- **Purpose**: Siren control logic
- **Features**:
  - Manual and automatic siren activation
  - Auto-off timer (2 minutes default)

#### `event_notify_manager.c`
- **Purpose**: Event detection and automatic response
- **Trigger Conditions**:
  - 3x charge-off packets
  - Charge-off + BLE disconnect
  - SIM removal + 3 packets
- **Actions**: Automatically triggers relay/siren based on conditions

#### `storage.c`
- **Purpose**: Non-volatile storage using NVS
- **Features**:
  - Generic read/write API
  - Configuration persistence
  - Verify-after-write
  - Retry mechanism

### 6. **Utility Modules** (`firmware/src/utils/`)

#### `utils.c`
- **Purpose**: Common utility functions
- **Functions**: IMEI/MAC validation, CRC calculation, content conversion

#### `input_validation.c`
- **Purpose**: Input validation for commands and packets
- **Validates**: Packet structure, lengths, IMEI, MAC addresses, values

#### `content_data.c`
- **Purpose**: Response content string management
- **Features**: Content ID to string conversion for responses

---

## Initialization Flow

### Sequence Diagram

```
main()
  │
  ├─► device_manager_init()
  │     │
  │     ├─► storage_init()                    [Step 1: Storage]
  │     │     └─► NVS mount and initialize
  │     │
  │     ├─► terminal_info_init()               [Step 2: Terminal Info]
  │     │     ├─► Load defaults
  │     │     └─► Load from storage (if available)
  │     │
  │     ├─► peripheral_info_init()             [Step 3: Peripheral Info]
  │     │
  │     ├─► watchdog_init()                    [Step 4: Watchdog]
  │     │     └─► (if enabled)
  │     │
  │     ├─► pwm_init()                         [Step 5: PWM]
  │     │
  │     ├─► adc_init()                         [Step 6: ADC]
  │     │
  │     ├─► event_notify_manager_init()        [Step 7: Event Manager]
  │     │
  │     ├─► relay_manager_init()               [Step 8: Relay Manager]
  │     │
  │     ├─► siren_manager_init()               [Step 9: Siren Manager]
  │     │
  │     ├─► Register callbacks                 [Step 10: Callbacks]
  │     │     ├─► Relay callbacks
  │     │     └─► Siren callbacks
  │     │
  │     ├─► ble_manager_init()                 [Step 11: BLE Manager]
  │     │     ├─► BLE stack enable
  │     │     ├─► Settings load
  │     │     ├─► Get device MAC → terminal_info.runtime.macid
  │     │     └─► Register callbacks
  │     │
  │     ├─► gatt_svc_init()                    [Step 12: GATT Service]
  │     │
  │     └─► Command handlers init              [Step 13: Commands]
  │           ├─► cmd_siron_init()
  │           ├─► cmd_relay_init()
  │           └─► cmd_mac_init()
  │
  ├─► device_manager_start()
  │     └─► ble_manager_start_advertising()
  │
  └─► Main Loop (device_manager_process())
        ├─► event_notify_manager_process_auto_logic()
        ├─► siren_manager_process_auto_logic()
        ├─► adc_update_terminal_info()         [Periodic]
        ├─► device_manager_print_status()     [Periodic]
        └─► watchdog_feed()                   [Periodic]
```

### Initialization Order Rationale

1. **Storage First**: Required to load persistent configuration
2. **Terminal Info Early**: Needed by most modules for configuration
3. **Hardware Before Management**: Hardware must be initialized before managers use it
4. **Managers Before BLE**: Event managers and relay/siren managers must be ready before BLE starts processing packets
5. **BLE Last**: BLE starts receiving packets immediately after initialization

---

## Communication Flow

### BLE Packet Reception Flow

```
┌─────────────┐
│   Gateway   │
│  (Remote)   │
└──────┬──────┘
       │ BLE Packet
       ▼
┌─────────────────────┐
│  BLE Stack          │
│  (Zephyr)           │
└──────┬──────────────┘
       │
       ▼
┌─────────────────────┐
│  GATT Service       │
│  (gatt_svc.c)       │
└──────┬──────────────┘
       │
       ▼
┌─────────────────────┐
│  Packet Parser      │
│  (packet_parser.c)   │
│                     │
│  • Validate header  │
│  • Check CRC        │
│  • Extract type     │
└──────┬──────────────┘
       │
       ├─► Type 0x01 (GW Health)
       │   │
       │   ├─► Extract IMEI, status, speed
       │   ├─► Update peripheral_info
       │   ├─► Notify event manager
       │   └─► Build health response
       │
       └─► Type 0x03 (Command)
           │
           ├─► Extract MAC, command string
           ├─► Process command (cmd_handler)
           ├─► Prepend device MAC to response
           └─► Build command response
```

### Response Flow

```
┌─────────────────────┐
│  Response Builder   │
│  (response_builder.c)│
│                     │
│  • Build header     │
│  • Add content      │
│  • Calculate CRC    │
│  • Add stop bytes   │
└──────┬──────────────┘
       │
       ▼
┌─────────────────────┐
│  GATT Service       │
│  (notification)     │
└──────┬──────────────┘
       │
       ▼
┌─────────────────────┐
│  BLE Stack          │
│  (Zephyr)           │
└──────┬──────────────┘
       │
       ▼
┌─────────────┐
│   Gateway   │
└─────────────┘
```

### Packet Format

**Incoming Packet Structure:**
```
[0x78][0x78][Type][Len][Payload...][CRC_H][CRC_L][0x0D][0x0A]
```

**GW Health Packet (Type 0x01):**
```
Header: 0x78 0x78
Type: 0x01
Length: 12 (payload only, excluding CRC)
Payload: [IMEI(8)][Status(1)][Speed(1)][Reserved(2)]
CRC: 2 bytes
Stop: 0x0D 0x0A
```

**Command Packet (Type 0x03):**
```
Header: 0x78 0x78
Type: 0x03
Length: Variable (8-57)
Payload: [MAC(6)][Command String(N)]
CRC: 2 bytes
Stop: 0x0D 0x0A
```

**Response Packet Structure:**
```
Header: 0x78 0x78
Type: 0x02 (Health) or 0x04 (Command)
Length: Content length + CRC (2)
Content: [Device MAC(6)][Response Content(N)]
CRC: 2 bytes
Stop: 0x0D 0x0A
```

---

## Command Processing Flow

### Command Processing Sequence

```
Incoming Command String
       │
       ▼
┌──────────────────────┐
│  cmd_handler.c       │
│  process_cmd()       │
│                      │
│  1. Extract command  │
│     and value        │
│  2. Validate input   │
│  3. Lookup handler  │
└──────┬───────────────┘
       │
       ▼
┌──────────────────────┐
│  cmd_table.c         │
│  get_command_entry() │
│                      │
│  Match command to    │
│  handler function    │
└──────┬───────────────┘
       │
       ▼
┌──────────────────────┐
│  Command Handler     │
│  (cmd_*.c)           │
│                      │
│  • Execute command   │
│  • Update config     │
│  • Save to storage   │
│  • Return response   │
└──────┬───────────────┘
       │
       ▼
┌──────────────────────┐
│  Response Builder    │
│  Build packet with:  │
│  • Device MAC        │
│  • Response content  │
└──────────────────────┘
```

### Command Examples

**HEALTHON:**
```
Input: "HEALTHON"
Handler: cmd_charge.c → handle_healthon()
Action: Enable health packet processing
Response: Content ID for success/failure
```

**RELAYON:**
```
Input: "RELAYON"
Handler: cmd_relay.c → handle_relayon()
Action: Turn relay ON, save to storage
Response: Content ID for success/failure
```

**SETMODEAUTO:**
```
Input: "SETMODEAUTO"
Handler: cmd_config.c → handle_mode_auto()
Action: Set mode to AUTO, save to storage
Response: Content ID for success/failure
```

**SETMAC,123456789ABC:**
```
Input: "SETMAC,123456789ABC"
Handler: cmd_mac.c → handle_set_mac()
Action: Set whitelisted MAC, save to storage
Response: Content ID for success/failure
```

---

## Configuration System

### Configuration Architecture

The configuration system is divided into two categories:

#### 1. Storage Configuration (`device_config_storage_t`)
**Location**: `firmware/inc/core/terminal_info.h`

**Purpose**: Persistent settings that survive power cycles

**Structure** (Packed, 17 bytes):
```c
typedef struct __attribute__((packed)) {
    struct {
        uint32_t ble_passkey;       // Offset 0-3 (aligned)
        bool ble_security_enabled;  // Offset 4
    } ble_security_settings;
    
    struct {
        uint8_t whitelisted_mac[6];  // Offset 5-10
    } identity_settings;
    
    struct {
        uint8_t mode;                // Offset 11
    } mode_settings;
    
    struct {
        uint8_t relay_status;        // Offset 12
        uint8_t relay_triggered_mode; // Offset 13
    } relay_settings;
    
    struct {
        bool auto_relay_charge_off_3x; // Offset 14
        bool auto_relay_charge_ble;    // Offset 15
        bool auto_relay_sim_remove;    // Offset 16
    } auto_relay_settings;
} device_config_storage_t;
```

**Key Points**:
- **Packed structure**: Ensures consistent binary storage (17 bytes)
- **Aligned fields**: `uint32_t ble_passkey` at offset 0 (4-byte aligned)
- **Persistent**: Saved to NVS flash on changes
- **Backward compatible**: Structure changes require storage migration

#### 2. Runtime Configuration (`device_config_runtime_t`)
**Location**: `firmware/inc/core/terminal_info.h`

**Purpose**: Volatile settings and runtime state

**Categories**:
- **BLE Settings**: Advertising, connection timeout, device name
- **Relay Settings**: Auto-off timeout, enable flags
- **Siren Settings**: Auto-off timeout, enable flags
- **Event Settings**: Timeouts, trigger counts, debug logging
- **ADC Settings**: Reading interval, voltage thresholds
- **Watchdog Settings**: Feed interval, timeout, enable flags
- **Device Manager Settings**: Status print interval, watchdog enable
- **Runtime Data**: MAC ID, voltages, status flags

**Key Points**:
- **Not packed**: Normal structure alignment (not stored to flash)
- **Defaults**: Defined in `DEVICE_CONFIG_RUNTIME_DEFAULT` macro
- **Runtime only**: Lost on power cycle (except via storage if explicitly saved)

### Global Configuration Access

All modules access configuration via global variable:
```c
extern terminal_info_t terminal_info;

// Access storage config
terminal_info.config.ble_security_settings.ble_passkey

// Access runtime config
terminal_info.runtime.adc_settings.reading_interval_ms

// Access runtime data
terminal_info.runtime.macid[6]
```

### Configuration Persistence

**Storage Flow**:
```
Configuration Change
       │
       ▼
┌──────────────────────┐
│  Command Handler     │
│  Updates terminal_   │
│  info.config         │
└──────┬───────────────┘
       │
       ▼
┌──────────────────────┐
│  storage_save_       │
│  device_config()     │
│                      │
│  1. Validate config  │
│  2. Write to NVS     │
│  3. Verify write     │
│  4. Retry if needed  │
└──────────────────────┘
```

**Storage Location**:
- Partition: `settings_storage` (from `pm_static.yml`)
- Format: NVS (Non-Volatile Storage)
- Key: `STORAGE_KEY_BASE_DEVICE_CONFIG`

---

## Features

### 1. BLE Communication
- **Secure pairing**: Passkey-based authentication
- **Whitelisting**: MAC-based device filtering
- **Dynamic device name**: Based on MAC address
- **GATT notifications**: Bidirectional communication

### 2. Relay Control
- **Manual control**: Via RELAYON/RELAYOFF commands
- **Automatic control**: Triggered by events
- **Auto-off timer**: Configurable timeout (default 5 minutes)
- **Trigger tracking**: Records how relay was activated

### 3. Siren Control
- **Manual control**: Via SIRON/SIROFF commands
- **Automatic control**: Triggered by events
- **Auto-off timer**: Fixed 2-minute timeout

### 4. Event Management
- **Charge-off detection**: Counts consecutive charge-off packets
- **SIM removal detection**: Monitors packet reception
- **BLE disconnect detection**: Tracks connection state
- **Automatic response**: Triggers relay/siren based on conditions

### 5. Voltage Monitoring
- **Multi-channel ADC**: 5 voltage channels
  - Power input
  - Internal battery
  - Ignition input
  - Ignition output
  - Boost output
- **Periodic updates**: Configurable reading interval (default 10s)
- **Threshold-based detection**: Configurable voltage thresholds

### 6. Watchdog
- **Auto-feed**: Periodic watchdog feeding
- **Configurable timeout**: Default 30 seconds
- **System protection**: Prevents system hang

---

## Key Points for Adding New Configuration

### Adding Storage Configuration

#### Step 1: Update Structure Definition
**File**: `firmware/inc/core/terminal_info.h`

```c
typedef struct __attribute__((packed)) {
    // ... existing fields ...
    
    // NEW: Your Settings Group
    struct {
        uint8_t new_setting1;
        uint16_t new_setting2;
        bool new_setting3;
    } new_settings_group;
} device_config_storage_t;
```

**Important**:
- **Keep packing**: Structure must remain `__attribute__((packed))`
- **Alignment**: Place `uint32_t` fields first if possible (offset 0, 4, 8, etc.)
- **Size consideration**: Total structure size affects storage layout
- **Backward compatibility**: Adding fields changes binary layout (breaks old data)

#### Step 2: Update Default Macro
**File**: `firmware/inc/core/terminal_info.h`

```c
#define DEVICE_CONFIG_STORAGE_DEFAULT { \
    // ... existing defaults ...
    
    .new_settings_group = { \
        .new_setting1 = 0, \
        .new_setting2 = 100, \
        .new_setting3 = false \
    } \
}
```

#### Step 3: Add Command Handler (Optional)
**File**: `firmware/src/command/cmd_config.c` (or new file)

```c
uint8_t *handle_new_setting(int value, uint8_t *rsp_len)
{
    LOG_INF("CFG: Setting new_setting1 to %d", value);
    
    terminal_info.config.new_settings_group.new_setting1 = (uint8_t)value;
    
    return save_config_and_respond(
        CONTENT_ID_SUCCESS,
        CONTENT_ID_ERROR,
        "new setting configuration",
        rsp_len
    );
}
```

#### Step 4: Register Command
**File**: `firmware/src/command/cmd_table.c`

```c
static const command_entry_t command_table[] = {
    // ... existing commands ...
    
    {
        .cmd = "SETNEWSETTING",
        .handler = handle_new_setting,
        .requires_value = true
    },
    
    // ... NULL terminator ...
};
```

### Adding Runtime Configuration

#### Step 1: Update Structure Definition
**File**: `firmware/inc/core/terminal_info.h`

```c
typedef struct {
    // ... existing fields ...
    
    // NEW: Your Module Settings
    struct {
        uint32_t timeout_ms;
        bool enable_feature;
        uint16_t threshold_value;
    } your_module_settings;
    
    // Runtime Data Fields
    // ... existing runtime data ...
    
    uint32_t your_runtime_data;  // NEW runtime data field
} device_config_runtime_t;
```

**Note**: Runtime structure is **not packed** (normal alignment).

#### Step 2: Update Default Macro
**File**: `firmware/inc/core/terminal_info.h`

```c
#define DEVICE_CONFIG_RUNTIME_DEFAULT { \
    // ... existing defaults ...
    
    .your_module_settings = { \
        .timeout_ms = 5000, \
        .enable_feature = true, \
        .threshold_value = 1000 \
    }, \
    
    // ... existing runtime data ...
    
    .your_runtime_data = 0, \
}
```

#### Step 3: Access Configuration
```c
// In your module code
extern terminal_info_t terminal_info;

uint32_t timeout = terminal_info.runtime.your_module_settings.timeout_ms;
bool enabled = terminal_info.runtime.your_module_settings.enable_feature;
```

### Configuration Migration (Breaking Changes)

If you change the `device_config_storage_t` structure:

**Option 1: Version Field** (Recommended for production)
```c
typedef struct __attribute__((packed)) {
    uint8_t config_version;  // NEW: Version field
    // ... rest of structure ...
} device_config_storage_t;
```

**Option 2: Clear Storage**
```c
// In storage_load_device_config()
if (detect_old_format()) {
    storage_delete(STORAGE_KEY_BASE_DEVICE_CONFIG);
    // Load defaults instead
}
```

### Best Practices

1. **Group Related Settings**: Use nested structures for logical grouping
2. **Document Defaults**: Always provide meaningful default values
3. **Validate Input**: Validate new configuration values in command handlers
4. **Save Explicitly**: Call `storage_save_device_config()` after changes
5. **Test Migration**: Test configuration migration if structure changes
6. **Alignment**: Place larger types first for better alignment (if not packed)
7. **Size Monitoring**: Monitor total structure size (storage has limited space)

---

## Storage System

### Storage Architecture

- **Backend**: Zephyr NVS (Non-Volatile Storage)
- **Partition**: `settings_storage` (8 KB from `pm_static.yml`)
- **Format**: Key-value pairs with binary data
- **Retry Logic**: 3 retries with verification

### Storage API

**Write Configuration:**
```c
int storage_save_device_config(const struct device_config_storage *config);
```

**Read Configuration:**
```c
int storage_load_device_config(struct device_config_storage *config);
```

**Generic Storage (for advanced use):**
```c
storage_result_t storage_write(storage_key_t key, const void *data, size_t size, bool verify);
storage_result_t storage_read(storage_key_t key, void *data, size_t size, size_t *bytes_read);
```

### Storage Keys

```c
#define STORAGE_KEY_BASE_DEVICE_CONFIG 2  // Device configuration
#define KEY_ID_TERMINAL_INFO 1            // Legacy (backward compat)
```

### Storage Statistics

The storage module tracks:
- Read/write success counts
- Error counts
- Total operations

---

## Development Guidelines

### Code Style

1. **Logging**: Use `LOG_INF`, `LOG_WRN`, `LOG_ERR` for all messages
2. **Error Handling**: Always check return values
3. **Validation**: Validate all inputs before processing
4. **Documentation**: Document public functions and structures

### Module Initialization Pattern

```c
int your_module_init(void)
{
    if (module_initialized) {
        LOG_WRN("Module: Already initialized");
        return 0;
    }
    
    // Initialize hardware/resources
    int err = hardware_init();
    if (err) {
        LOG_ERR("Module: Hardware init failed (%d)", err);
        return err;
    }
    
    // Load configuration
    module_config = terminal_info.runtime.your_module_settings;
    
    module_initialized = true;
    LOG_INF("Module: Initialized");
    return 0;
}
```

### Command Handler Pattern

```c
uint8_t *handle_your_command(int value, uint8_t *rsp_len)
{
    if (!rsp_len) {
        LOG_ERR("CMD: NULL response length");
        return NULL;
    }
    
    // Validate value
    if (value < MIN_VALUE || value > MAX_VALUE) {
        LOG_ERR("CMD: Invalid value %d", value);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_ERROR, rsp_len);
    }
    
    // Update configuration
    terminal_info.config.your_settings.setting = value;
    
    // Save to storage
    int err = storage_save_device_config(
        (const struct device_config_storage *)&terminal_info.config
    );
    if (err) {
        LOG_ERR("CMD: Save failed (%d)", err);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_ERROR, rsp_len);
    }
    
    LOG_INF("CMD: Setting updated to %d", value);
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_ID_SUCCESS, rsp_len);
}
```

### Testing Checklist

When adding new configuration:

- [ ] Structure size verified (storage config must be packed)
- [ ] Default values tested
- [ ] Command handler validates input
- [ ] Configuration saves to storage
- [ ] Configuration loads from storage
- [ ] Configuration persists across reboot
- [ ] Alignment checked (if using uint32_t)
- [ ] Backward compatibility considered (if modifying structure)

---

## Summary

This firmware follows a modular architecture with:
- **Centralized configuration** via `terminal_info` global
- **Persistent storage** for critical settings
- **Event-driven** automatic responses
- **Command-based** remote control
- **BLE communication** for gateway interaction

When extending the firmware:
1. Understand the initialization order
2. Use the configuration system properly
3. Follow the command handler pattern
4. Test storage persistence
5. Consider backward compatibility

For questions or issues, refer to the source code comments and this documentation.

