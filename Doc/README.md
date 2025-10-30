# Auto-Guard Firmware v2.0

A Zephyr OS-based firmware for nRF52DK (nRF52832) with BLE connectivity, OTA DFU support, and intelligent auto mode relay control.

## Project Structure

```
auto-guard-firmware/
├── firmware/                 # All firmware source files
│   ├── src/                 # Source code (.c files)
│   ├── inc/                 # Header files (.h files)
│   ├── dts/                 # Device tree bindings
│   ├── CMakeLists.txt       # CMake configuration
│   ├── Kconfig              # Kconfig files
│   ├── prj.conf             # Project configuration
│   └── ...                  # Other firmware files
├── script_win/              # Windows build scripts
│   ├── scripts/             # Individual script files
│   └── make.bat             # Master control script
├── README.md                # This file
└── ...                      # Other project files
```

## Features

- **BLE Connectivity**: GATT services for device communication
- **OTA DFU**: Over-the-air firmware updates via MCUboot
- **Auto Mode Relay Control**: Intelligent relay triggering based on multiple scenarios
- **ADC Monitoring**: Real-time voltage monitoring of power, ignition, and boost circuits
- **Storage Management**: NVS-based persistent storage for device settings
- **Command Processing**: Comprehensive command handling system

## Auto Mode Relay Logic

The firmware implements three independent scenarios for automatic relay triggering in AUTO mode. **Each scenario operates independently and can trigger the relay regardless of other scenarios.**

### Scenario A: 3 Continuous Charge Off Packets
```
Charge Off Packet → Count (1, 2, 3) → Relay Trigger
```
- Triggers relay after receiving 3 consecutive charge off packets within 20 seconds
- Immediate relay activation on 3rd packet
- **Independent operation** - can trigger even if other scenarios are active

### Scenario B: 1 Charge Off + BLE Disconnect + 20s Timer
```
Charge Off Packet → BLE Disconnect → 20s Timer → Relay Trigger
```
- Triggers relay after 20 seconds if:
  - 1 charge off packet received
  - BLE disconnected
  - No charge on packet received
  - BLE not reconnected
- Cancelled by charge on packet or BLE reconnection
- **Independent operation** - can trigger even if other scenarios are active

### Scenario C: SIM Remove + 3 Continuous Packets
```
SIM Remove → Monitor Packets (1, 2, 3) → Relay Trigger
```
- Triggers relay after receiving 3 consecutive packets within 20 seconds when SIM is removed
- Monitors packet reception after SIM removal
- Cancelled by SIM reinsertion
- **Independent operation** - can trigger even if other scenarios are active

## Flow Chart

```mermaid
flowchart TD
    A[Charge Off Packet Received] --> B[Count Packets]
    B --> C{3 Packets?}
    C -->|Yes| D[Trigger Relay - 3 Strikes Rule]
    C -->|No| E{Other Scenario Active?}
    E -->|Yes| F[Ignore - Prevent Double Trigger]
    E -->|No| G{BLE Disconnected?}
    G -->|Yes| H[Start 20s Timer]
    G -->|No| I[Wait for BLE Disconnect]
    H --> J{Timer Expired?}
    J -->|Yes| K[Trigger Relay - BLE Timer]
    J -->|No| L{Charge On or BLE Reconnect?}
    L -->|Yes| M[Cancel Timer]
    L -->|No| J
    D --> N[Set Scenario A Active]
    K --> O[Set Scenario B Active]
    N --> P[BLE Disconnect Event]
    P --> Q{Scenario A Active?}
    Q -->|Yes| R[Ignore BLE Event - No Double Trigger]
    Q -->|No| S[Process BLE Event]
    
    T[SIM Remove Event] --> U[Start Packet Monitoring]
    U --> V[Count Packets After SIM Remove]
    V --> W{3 Packets?}
    W -->|Yes| X[Trigger Relay - SIM Rule]
    W -->|No| Y{SIM Reinserted?}
    Y -->|Yes| Z[Cancel Monitoring]
    Y -->|No| V
    
    style D fill:#ff9999
    style K fill:#ff9999
    style X fill:#ff9999
    style R fill:#90EE90
    style F fill:#90EE90
```

## Independent Operation

The system implements **independent scenario execution** where each scenario can trigger the relay regardless of other scenarios:

- **Scenario A (3-strikes)** - Operates independently
- **Scenario B (BLE disconnect)** - Operates independently  
- **Scenario C (SIM remove)** - Operates independently

**Multiple scenarios can trigger the relay simultaneously** if their conditions are met. This allows for comprehensive security coverage where different threat scenarios can all contribute to relay activation.

## State Management

The auto relay manager maintains the following states:

```c
typedef enum {
    AUTO_RELAY_SCENARIO_CHARGE_OFF_3X,     // 3 continuous charge off packets
    AUTO_RELAY_SCENARIO_CHARGE_OFF_BLE,    // 1 charge off + BLE disconnect + 20s timer
    AUTO_RELAY_SCENARIO_SIM_REMOVE_3X      // SIM remove + 3 continuous packets
} auto_relay_scenario_t;
```

## Build Instructions

### Prerequisites
- nRF Connect SDK v2.9.2
- CMake 3.20+
- Ninja build system
- nRF52DK development kit

### Quick Start (Recommended)
Use the master control script for easy building:

```cmd
# Show all available commands
.\make.bat help

# Install Nordic Connect SDK (first time only)
.\make.bat install                    # Install default version (v2.9.2)
.\make.bat install -n v2.9.2         # Install specific version
.\make.bat install -n v3.1.0         # Install latest version

# Launch proper terminal environment
.\make.bat launch                     # Launch with default version
.\make.bat launch -n v2.9.2          # Launch with specific version

# Build firmware
.\make.bat build                      # Build with default settings
.\make.bat build -n v2.9.2           # Build with specific version

# Flash to device
.\make.bat flash                      # Flash with default settings
.\make.bat flash -n v2.9.2           # Flash with specific version

# Clean build artifacts
.\make.bat clean
```

### Manual Build Commands
```bash
# Clean build
rm -rf build/

# Configure
cmake -B build -S . -GNinja -DBOARD=nrf52dk/nrf52832

# Build
cmake --build build

# Flash
nrfjprog --program build/zephyr/merged.hex --sectorerase --verify
```

## Memory Usage

- **Flash**: ~197KB (84.7% of 232KB)
- **RAM**: ~45KB (69.7% of 64KB)

## Configuration

Key configuration files:
- `prj.conf` - Main Zephyr configuration
- `pm_static.yml` - Partition manager configuration
- `app.overlay` - Device tree overlay

## API Reference

### Auto Relay Manager

```c
// Initialize the auto relay manager
int auto_relay_manager_init(void);

// Notify about charge off packet
void auto_relay_notify_charge_off(void);

// Notify about charge on packet
void auto_relay_notify_charge_on(void);

// Notify about BLE status change
void auto_relay_notify_ble_status(bool connected);

// Notify about SIM status change
void auto_relay_notify_sim_status(bool sim_present);

// Notify about packet received (for SIM monitoring)
void auto_relay_notify_packet_received(void);

// Process auto relay logic (call from main loop)
void auto_relay_process(void);

// Check for SIM status changes (call from main loop)
void auto_relay_check_sim_status(void);

// Get current active scenario
auto_relay_scenario_t auto_relay_get_active_scenario(void);

// Cancel all timers
void auto_relay_cancel_timer(void);

// Reset all state
void auto_relay_reset_state(void);
```

## Testing Scenarios

### Test Case 1: 3-Strikes Rule
1. Send 3 consecutive charge off packets
2. Verify relay triggers on 3rd packet
3. Verify no additional triggers occur

### Test Case 2: BLE Disconnect Timer
1. Send 1 charge off packet
2. Disconnect BLE
3. Wait 20 seconds
4. Verify relay triggers after timer expires

### Test Case 3: SIM Remove Monitoring
1. Remove SIM card
2. Send 3 consecutive packets
3. Verify relay triggers on 3rd packet

### Test Case 4: Independent Operation Testing
1. Send 3 charge off packets (triggers relay)
2. Disconnect BLE immediately after
3. Verify second relay trigger occurs after 20 seconds (independent operation)

## Troubleshooting

### Common Issues

1. **Multiple Relay Triggering**
   - This is expected behavior - each scenario operates independently
   - Multiple scenarios can trigger the relay if their conditions are met

2. **BLE Connection Issues**
   - Verify BLE configuration in `prj.conf`
   - Check antenna and power settings

3. **OTA DFU Failures**
   - Ensure proper partition configuration in `pm_static.yml`
   - Verify MCUboot configuration

### Debug Logging

Enable debug logging by setting log levels in `prj.conf`:
```conf
CONFIG_LOG_DEFAULT_LEVEL=4
CONFIG_AUTO_RELAY_MANAGER_LOG_LEVEL=4
```

## Contributing

1. Follow Zephyr coding standards
2. Add comprehensive logging
3. Test all scenarios thoroughly
4. Update documentation for new features

## License

This project is licensed under the Nordic Semiconductor 5-Clause License.

## Version History

- **v2.0** - Complete refactor with auto mode relay logic
- **v1.x** - Initial implementation with basic BLE functionality


How to create a key.pem file:
```
1. open the terminal
2. Navigate to --/ncs/v2.9.2/bootloader/mcuboot/scripts/ directory
3. run the command python ./imgtool.py keygen -k my_signing_key.pem -t ed25519
4. Command in step 3 will crate a private pem key with ed25519 encryption into the --/ncs/v2.9.2/bootloader/mcuboot/scripts/ directory
5. Cut/copy it from there and paste it into the root directory of project.
6. Update the SB_CONFIG_BOOT_SIGNATURE_KEY_FILE="absolute/path/of/my_signing_key.pem" in sysbuild.conf
```