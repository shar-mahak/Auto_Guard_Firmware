# BLE Command Test Script

This directory contains a Python test script for testing all BLE commands supported by the Auto-Guard firmware.

## Quick Start

```bash
# 1. Install dependencies
cd test
pip install -r requirements_test.txt

# 2. Scan for devices
python test_ble_commands.py scan

# 3. Test all commands on your device
python test_ble_commands.py <DEVICE_ADDRESS>
```

## Prerequisites

1. **Python 3.7 or higher** - The script requires Python 3.7+
2. **BLE adapter** - A Bluetooth Low Energy adapter (built-in or USB dongle)
3. **BLE library** - Install the required Python package:

```bash
pip install -r requirements_test.txt
```

Or install directly:
```bash
pip install bleak>=0.21.0
```

## Files

- `test_ble_commands.py` - Main test script that connects via BLE and tests all commands
- `requirements_test.txt` - Python package dependencies
- `README.md` - This file

## Usage

**Note:** Run all commands from the `test` directory, or provide the full path to the script.

### 1. Install Dependencies

First, install the required Python packages:

```bash
cd test
pip install -r requirements_test.txt
```

### 2. Scan for BLE Devices

Scan for available BLE devices to find your Auto-Guard device:

```bash
python test_ble_commands.py scan
```

Or from the project root:
```bash
python test/test_ble_commands.py scan
```

This will scan for 10 seconds and display all discovered BLE devices with their addresses and RSSI values.

**Example output:**
```
Scanning for BLE devices (timeout: 10.0s)...
  Found: Auto-Guard-AG3.0 (E1:5E:1E:A4:93:B0) - RSSI: -45 dBm
  Found: MyDevice (AA:BB:CC:DD:EE:FF) - RSSI: -67 dBm

Found 2 device(s)

Usage example:
  python test_ble_commands.py E1:5E:1E:A4:93:B0
```

### 3. Test All Commands

Once you have the device address, run the test script:

```bash
python test_ble_commands.py <DEVICE_ADDRESS>
```

Or from the project root:
```bash
python test/test_ble_commands.py <DEVICE_ADDRESS>
```

**Example:**
```bash
python test_ble_commands.py E1:5E:1E:A4:93:B0
```

The script will:
1. Connect to the device via BLE
2. Enable notifications for receiving responses
3. Test all 21 commands one by one:
   - GW_HEALTH packet (Type 0x01)
   - CHARGEON/CHARGEOFF
   - RELAYON/RELAYOFF
   - SRNON/SRNOFF
   - Mode commands (MAINTENANCEON/OFF, PROTECTON/OFF, SETMODEMANUAL/AUTOMATIC/SERVICE)
   - Configuration commands (SETMAC, GETMAC, SETBLEPASSKEY, SETBLESEC, SETRELAY3X/BLE/SIM)
   - System commands (GETINFO, FACTORYRESET) - tested at the end
4. Validate each response (header, CRC, content)
5. Display a test summary

## Example Output

```
Auto-Guard Firmware BLE Command Test Script
============================================================
✓ Connected to E1:5E:1E:A4:93:B0
✓ Notifications enabled

============================================================
Testing: GW_HEALTH
============================================================
  ← Sent: 18 bytes
     Packet: 7878010C12345678901234560500A1B20D0A
  → Response received: 25 bytes
  ✓ Health response received: 17 bytes
     Device MAC: E1:5E:1E:A4:93:B0

============================================================
Testing: CHARGEON
============================================================
  ← Sent: 20 bytes
     Packet: 78780310AABBCCDDEEFF4348415247454F4EXXXX0D0A
  → Response received: 23 bytes
  ✓ Response validated: 'CHARGE_ON!!'

... (continues for all commands)

============================================================
Test Summary
============================================================
✓ PASS - GW_HEALTH: OK
✓ PASS - CHARGEON: OK
✓ PASS - CHARGEOFF: OK
✓ PASS - RELAYON: OK
✗ FAIL - RELAYOFF: Unexpected response: 'CNA:RELAYON' (expected 'IGN OFF OK')
✓ PASS - SRNON: OK
...

Total: 20/21 passed
```

## Features

### Packet Validation

The script validates:
- ✅ Packet header (0x78 0x78)
- ✅ Packet type (0x02 for health, 0x04 for command)
- ✅ Payload length
- ✅ CRC-16 Modbus checksum
- ✅ Stop bytes (0x0D 0x0A)
- ✅ Response content (for command responses)

### Supported Commands

All commands from the protocol documentation are tested:

| Category | Commands |
|----------|----------|
| Health | GW_HEALTH |
| Charge | CHARGEON, CHARGEOFF |
| Relay | RELAYON, RELAYOFF |
| Siren | SRNON, SRNOFF |
| Mode | MAINTENANCEON, MAINTENANCEOFF, PROTECTON, PROTECTOFF, SETMODEMANUAL, SETMODEAUTOMATIC, SETMODESERVICE |
| Configuration | SETMAC, GETMAC, SETBLEPASSKEY, SETBLESEC, SETRELAY3X, SETRELAYBLE, SETRELAYSIM |
| System | GETINFO, FACTORYRESET |

### Response Validation

- **Command responses**: Validates expected ASCII response strings
- **Health responses**: Validates binary structure and extracts device MAC
- **GETMAC responses**: Extracts and displays the stored MAC address
- **Multiple valid responses**: Handles commands that can return different responses (e.g., RELAYON can return success or error)

## Troubleshooting

### Connection Issues

**Error: "Connection failed"**
- Ensure the device is powered on and advertising
- Check that Bluetooth is enabled on your computer
- Verify the device address is correct
- Try running `python test_ble_commands.py scan` again to find the device

**Error: "No response received"**
- Ensure the device is connected and authenticated
- Check that notifications are enabled (the script does this automatically)
- Some commands may take longer to process - the timeout is 5 seconds per command
- Verify the device is not in sleep mode

### RSSI Not Available

If RSSI shows as "N/A" during scanning, this is normal on some platforms (especially Windows). The script will still work for connecting and testing.

### Windows-Specific Notes

On Windows, you may need to:
- Install the latest Bluetooth drivers
- Ensure Windows Bluetooth services are running
- Some older Bluetooth adapters may not support BLE - use a USB BLE dongle if needed

### Linux-Specific Notes

On Linux, you may need:
- BlueZ installed: `sudo apt-get install bluez`
- Proper permissions: Add your user to the `bluetooth` group: `sudo usermod -aG bluetooth $USER`
- May need to restart after adding to bluetooth group

## Protocol Details

The script implements the complete packet protocol:
- **CRC-16 Modbus**: Full lookup table implementation
- **Packet structure**: Follows the protocol specification exactly
- **Byte ordering**: Handles endianness correctly
- **Command format**: Builds packets according to `COMMAND_PACKET_REFERENCE.md`

For detailed protocol information, see:
- `../Doc/COMMAND_PACKET_REFERENCE.md` - Complete command reference with hex bytes

## Exit Codes

- `0` - All tests passed
- `1` - Error during execution (connection failed, invalid arguments, etc.)
- Keyboard interrupt (Ctrl+C) - Gracefully exits

## Advanced Usage

### Custom MAC Address

By default, the script uses `AA:BB:CC:DD:EE:FF` as the connected device MAC in command packets. To modify this, edit the `build_command_packet()` function in `test_ble_commands.py`.

### Custom Timeout

The default timeout for receiving responses is 5 seconds. To change this, modify the `timeout` parameter in the `send_command()` call within `test_command()`.

### Testing Single Command

To test a single command, you can modify the `COMMANDS` list in the script to include only the command you want to test, or add command-line argument parsing for selecting specific commands.

## License

This test script is provided as-is for testing the Auto-Guard firmware. Modify as needed for your testing requirements.

