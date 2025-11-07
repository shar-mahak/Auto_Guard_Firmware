# BLE Command Test Script

This directory contains a Python test script for testing all BLE commands supported by the Auto-Guard firmware.

## Quick Start

```bash
# 1. Install dependencies
cd test
pip install -r requirements_test.txt

# 2. Run the interactive script
python test_ble_commands.py
```

The script will guide you through:
1. Scanning for devices (filtered by name prefix)
2. Selecting a device to connect
3. Choosing a test mode (Auto, Manual, or Report)

## Prerequisites

1. **Python 3.7 or higher** - The script requires Python 3.7+
2. **BLE adapter** - A Bluetooth Low Energy adapter (built-in or USB dongle)
3. **Python packages** - Install the required dependencies:

```bash
pip install -r requirements_test.txt
```

Or install directly:
```bash
pip install bleak>=0.21.0 reportlab>=4.0.0
```

## Files

- `test_ble_commands.py` - Main interactive test script
- `requirements_test.txt` - Python package dependencies
- `report/` - Directory where PDF test reports are saved (auto-created)
- `README.md` - This file

## Usage

### Interactive Mode (Recommended)

Simply run the script without arguments:

```bash
python test_ble_commands.py
```

The script will:
1. **Prompt for device name prefix** (default: "WEWARE_AG3.0")
2. **Scan for devices** matching the prefix
3. **Display numbered list** of found devices
4. **Ask you to select** a device by number
5. **Connect to the device**
6. **Show test mode menu**:
   - `[1] Auto` - Run all commands automatically
   - `[2] Manual` - Select and send commands interactively
   - `[3] Report` - Run all tests and generate PDF report
   - `[0] Exit` - Disconnect and exit

After completing Auto, Manual, or Report mode, you'll return to the mode selection menu to choose another mode or exit.

### Test Modes

#### 1. Auto Mode
- Automatically runs all commands sequentially
- Displays results for each command
- Shows a summary at the end with pass/fail counts
- Returns to mode selection menu when complete

#### 2. Manual Mode
- Displays a numbered list of all available commands
- You select a command by number
- Shows the command packet (hex) being sent
- Displays the response received (hex) and parsed content
- Press Enter to continue and return to command list
- Enter `0` to exit manual mode and return to mode selection

#### 3. Report Mode
- Runs all commands automatically (like Auto mode)
- Generates a comprehensive PDF report
- Report includes:
  - Test information (date, device name, address, RSSI, firmware/hardware versions)
  - Test summary (total tests, passed, failed, pass rate)
  - Detailed results table
  - Command/response details for each test (hex packets)
- Reports are saved in `test/report/` directory
- Filename format: `test_report_<device_name>_<timestamp>.pdf`
- Returns to mode selection menu when complete

## Example Output

### Device Selection
```
Step 1: Device Name Filter
Enter device name prefix to scan for [WEWARE_AG3.0]: 

Step 2: Scanning for devices...
Scanning for devices starting with 'WEWARE_AG3.0' (timeout: 10.0s)...
  [1] WEWARE_AG3.0 (E1:5E:1E:A4:93:B0) - RSSI: -45 dBm

============================================================
Found Devices:
------------------------------------------------------------
  [1] WEWARE_AG3.0
      Address: E1:5E:1E:A4:93:B0
      RSSI: -45 dBm

Select device number (1-1): 1
```

### Test Mode Selection
```
============================================================
Select Test Mode
------------------------------------------------------------
  [1] Auto   - Run all commands automatically
  [2] Manual - Select and send commands interactively
  [3] Report - Run all tests and generate PDF report
  [0] Exit   - Disconnect and exit

Select mode (0, 1, 2, or 3): 1
```

### Auto Mode Output
```
============================================================
AUTO TEST MODE - Running all commands...
============================================================

[1/25] Testing: GW_HEALTH
============================================================
  ← Sent: 18 bytes
     Packet: 7878010C12345678901234560500A1B20D0A
  → Response received: 25 bytes
  ✓ Health response received: 17 bytes
     Device MAC: E1:5E:1E:A4:93:B0

[2/25] Testing: CHARGEON
============================================================
  ← Sent: 20 bytes
     Packet: 78780310...
  → Response received: 23 bytes
  ✓ Response validated: 'CHARGE_ON!!'

... (continues for all commands)

============================================================
Test Summary
------------------------------------------------------------
  ✓ PASS - GW_HEALTH: OK
  ✓ PASS - CHARGEON: OK
  ✓ PASS - CHARGEOFF: OK
  ...

  Total: 24/25 passed
============================================================
```

### Report Mode Output
```
============================================================
REPORT MODE - Running tests and generating PDF report...
============================================================
... (runs all tests) ...

============================================================
Generating PDF Report...
============================================================
✓ PDF report generated successfully!
  Report saved to: D:\firmware_fork\auto-guard-firmware\test\report\test_report_weware_ag3.0_93B0_20251107_154155.pdf
  File: test_report_weware_ag3.0_93B0_20251107_154155.pdf
============================================================
```

## Features

### Interactive Device Selection
- Scans for BLE devices matching a name prefix
- Filters devices (e.g., only shows "WEWARE_AG3.0" devices)
- Displays device list with RSSI values
- Numbered selection for easy device choice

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
| Configuration | SETMAC, GETMAC, SETBLEPASSKEY, SETBLESEC (enable/disable), SETRELAY3X (enable/disable), SETRELAYBLE (enable/disable), SETRELAYSIM (enable/disable) |
| System | GETINFO, FACTORYRESET |

**Note**: Configuration commands now include both enable (`,1`) and disable (`,0`) variants.

### Special Command Handling

#### FACTORYRESET Command
- Device will disconnect after receiving the command (this indicates success)
- Script waits for disconnection
- Waits 5 seconds for device to complete factory reset
- Automatically attempts to reconnect
- Reconnection success/failure is reported

#### GETMAC Command
- Extracts and displays the stored MAC address from response
- Shows MAC in hex format (e.g., `12:34:56:78:9A:BC`)

#### GETINFO Command
- Validates status string format
- Displays parsed status information
- Format: `M=mode, R=relay, S=siren, I=ignition, P=voltage, SP=speed, U=uptime`

### PDF Report Generation

Reports include:
- **Test Information**: Date/time, device name, address, RSSI, firmware version, hardware version
- **Test Summary**: Total tests, passed, failed, pass rate
- **Detailed Results Table**: Command name, status, message for each test
- **Command/Response Details**: 
  - Hex representation of command packet sent
  - Hex representation of response packet received
  - Packet lengths
  - Status (PASS/FAIL) and message

Reports are automatically saved in `test/report/` directory with unique filenames.

### Protocol Details

- **IMEI in Requests**: Command packets use 8-byte IMEI (Gateway IMEI) instead of 6-byte MAC
- **Device MAC in Responses**: Response packets include 6-byte device MAC address
- **CRC-16 Modbus**: Full lookup table implementation
- **Packet structure**: Follows the protocol specification exactly
- **Byte ordering**: Handles endianness correctly

For detailed protocol information, see:
- `../Doc/COMMAND_PACKET_REFERENCE.md` - Complete command reference with hex bytes

## Troubleshooting

### Connection Issues

**Error: "Connection failed"**
- Ensure the device is powered on and advertising
- Check that Bluetooth is enabled on your computer
- Verify the device address is correct
- Try scanning again to find the device

**Error: "No response received"**
- Ensure the device is connected and authenticated
- Check that notifications are enabled (the script does this automatically)
- Some commands may take longer to process - the timeout is 5 seconds per command
- Verify the device is not in sleep mode

**Error: "No devices found"**
- Check that the device name prefix is correct (default: "WEWARE_AG3.0")
- Ensure the device is powered on and advertising
- Try increasing the scan timeout
- Verify Bluetooth is enabled

### RSSI Not Available

If RSSI shows as "N/A" during scanning, this is normal on some platforms (especially Windows). The script will still work for connecting and testing.

### PDF Report Generation

**Error: "reportlab not available"**
- Install reportlab: `pip install reportlab>=4.0.0`
- Or install all dependencies: `pip install -r requirements_test.txt`

**Reports not saving**
- Check that you have write permissions in the `test/` directory
- The `test/report/` folder will be created automatically if it doesn't exist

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

## Advanced Usage

### Custom Device Name Prefix

When prompted, you can enter any device name prefix to filter scan results. For example:
- `WEWARE_AG3.0` - Only shows devices starting with this name
- `WEWARE` - Shows all WeWare devices
- Leave empty and press Enter to use the default

### Custom IMEI

By default, the script uses a sample IMEI (`12:34:56:78:90:12:34:56`) in command packets. To modify this, edit the `build_command_packet()` function in `test_ble_commands.py`.

### Custom Timeout

The default timeout for receiving responses is 5 seconds. To change this, modify the `timeout` parameter in the `send_command()` call within `test_command()`.

### Report Location

PDF reports are automatically saved in `test/report/` directory. The directory is created automatically if it doesn't exist. Reports are named with format:
```
test_report_<device_name>_<timestamp>.pdf
```

Example: `test_report_weware_ag3.0_93B0_20251107_154155.pdf`

## Exit Codes

- `0` - Script completed successfully
- `1` - Error during execution (connection failed, invalid arguments, etc.)
- Keyboard interrupt (Ctrl+C) - Gracefully exits

## License

This test script is provided as-is for testing the Auto-Guard firmware. Modify as needed for your testing requirements.
