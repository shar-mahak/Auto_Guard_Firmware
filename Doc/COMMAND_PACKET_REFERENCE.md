# Command Packet Reference Documentation

## Packet Format Overview

### Request Packet Structure
```
[Header: 0x78 0x78] [Type: 0x03] [Payload Len: N] [IMEI: 8 bytes] [Command: N bytes] [CRC: 2 bytes] [Stop: 0x0D 0x0A]
```

**Payload Length = IMEI(8) + Command String Length + CRC(2)**

### Response Packet Structure
```
[Header: 0x78 0x78] [Type: 0x04] [Payload Len: M] [Device MAC: 6 bytes] [Response: M bytes] [CRC: 2 bytes] [Stop: 0x0D 0x0A]
```

**Payload Length = Device MAC(6) + Response String Length + CRC(2)**

**CRC Calculation:** CRC-16 Modbus over bytes from offset 2 (packet type) to end of content, then byte-swapped.

---

## Command Packet Reference Table

| # | Command | Request Packet (Hex Bytes) | Response String | Response Packet (Hex Bytes) |
|---|---------|---------------------------|-----------------|----------------------------|
| 0 | **GW_HEALTH**<br>(Type 0x01) | `78 78 01 0C 12 34 56 78 90 12 34 56 05 00 XX XX 0D 0A` | Health status (17 bytes binary) | `78 78 02 13 E1 5E 1E A4 93 B0 [sensor_status] [data_0] [data_1] [data_2_h] [data_2_l] [data_3_h] [data_3_l] [data_4_h] [data_4_l] [hw] [fw] [ext] XX XX 0D 0A` |
| 1 | **CHARGEON** | `78 78 03 12 12 34 56 78 90 12 34 56 43 48 41 52 47 45 4F 4E XX XX 0D 0A` | `CHARGE_ON!!` | `78 78 04 13 E1 5E 1E A4 93 B0 43 48 41 52 47 45 5F 4F 4E 21 21 XX XX 0D 0A` |
| 2 | **CHARGEOFF** | `78 78 03 13 12 34 56 78 90 12 34 56 43 48 41 52 47 45 4F 46 46 XX XX 0D 0A` | `CHARGE_OFF!` | `78 78 04 12 E1 5E 1E A4 93 B0 43 48 41 52 47 45 5F 4F 46 46 21 XX XX 0D 0A` |
| 3 | **RELAYON** | `78 78 03 11 12 34 56 78 90 12 34 56 52 45 4C 41 59 4F 4E XX XX 0D 0A` | `IGN OFF OK` (success)<br>`CNA:RELAYON` (error) | Success: `78 78 04 11 E1 5E 1E A4 93 B0 49 47 4E 20 4F 46 46 20 4F 4B XX XX 0D 0A`<br>Error: `78 78 04 12 E1 5E 1E A4 93 B0 43 4E 41 3A 52 45 4C 41 59 4F 4E XX XX 0D 0A` |
| 4 | **RELAYOFF** | `78 78 03 12 12 34 56 78 90 12 34 56 52 45 4C 41 59 4F 46 46 XX XX 0D 0A` | `IGN OFF OK` | `78 78 04 11 E1 5E 1E A4 93 B0 49 47 4E 20 4F 46 46 20 4F 4B XX XX 0D 0A` |
| 5 | **SRNON** | `78 78 03 0F 12 34 56 78 90 12 34 56 53 52 4E 4F 4E XX XX 0D 0A` | `SRN ON OK` (success)<br>`CNA:MAIN_ON` (error) | Success: `78 78 04 10 E1 5E 1E A4 93 B0 53 52 4E 20 4F 4E 20 4F 4B XX XX 0D 0A`<br>Error: `78 78 04 11 E1 5E 1E A4 93 B0 43 4E 41 3A 4D 41 49 4E 5F 4F 4E XX XX 0D 0A` |
| 6 | **SRNOFF** | `78 78 03 10 12 34 56 78 90 12 34 56 53 52 4E 4F 46 46 XX XX 0D 0A` | `SRN OFF OK` | `78 78 04 11 E1 5E 1E A4 93 B0 53 52 4E 20 4F 46 46 20 4F 4B XX XX 0D 0A` |
| 7 | **MAINTENANCEON** | `78 78 03 17 12 34 56 78 90 12 34 56 4D 41 49 4E 54 45 4E 41 4E 43 45 4F 4E XX XX 0D 0A` | `MODE_SERVICE SET` | `78 78 04 17 E1 5E 1E A4 93 B0 4D 4F 44 45 5F 53 45 52 56 49 43 45 20 53 45 54 XX XX 0D 0A` |
| 8 | **MAINTENANCEOFF** | `78 78 03 18 12 34 56 78 90 12 34 56 4D 41 49 4E 54 45 4E 41 4E 43 45 4F 46 46 XX XX 0D 0A` | `MODE_MANUAL SET` | `78 78 04 17 E1 5E 1E A4 93 B0 4D 4F 44 45 5F 4D 41 4E 55 41 4C 20 53 45 54 XX XX 0D 0A` |
| 9 | **PROTECTON** | `78 78 03 12 12 34 56 78 90 12 34 56 50 52 4F 54 45 43 54 4F 4E XX XX 0D 0A` | `MODE_AUTOMATIC SET` | `78 78 04 19 E1 5E 1E A4 93 B0 4D 4F 44 45 5F 41 55 54 4F 4D 41 54 49 43 20 53 45 54 XX XX 0D 0A` |
| 10 | **PROTECTOFF** | `78 78 03 13 12 34 56 78 90 12 34 56 50 52 4F 54 45 43 54 4F 46 46 XX XX 0D 0A` | `MODE_MANUAL SET` | `78 78 04 17 E1 5E 1E A4 93 B0 4D 4F 44 45 5F 4D 41 4E 55 41 4C 20 53 45 54 XX XX 0D 0A` |
| 11 | **SETMAC**<br>(12 hex chars) | `78 78 03 1D 12 34 56 78 90 12 34 56 53 45 54 4D 41 43 2C 31 32 33 34 35 36 37 38 39 41 42 43 XX XX 0D 0A` | `MAC OK`<br>`MAC ERR` | Success: `78 78 04 0E E1 5E 1E A4 93 B0 4D 41 43 20 4F 4B XX XX 0D 0A`<br>Error: `78 78 04 0F E1 5E 1E A4 93 B0 4D 41 43 20 45 52 52 XX XX 0D 0A` |        
| 12 | **GETMAC** | `78 78 03 10 12 34 56 78 90 12 34 56 47 45 54 4D 41 43 XX XX 0D 0A` | MAC bytes (6 bytes, padded to 24) | `78 78 04 20 E1 5E 1E A4 93 B0 [MAC_6_BYTES] 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 XX XX 0D 0A` |       
| 13 | **SETMODEMANUAL** | `78 78 03 17 12 34 56 78 90 12 34 56 53 45 54 4D 4F 44 45 4D 41 4E 55 41 4C XX XX 0D 0A` | `MODE_MANUAL SET` | `78 78 04 17 E1 5E 1E A4 93 B0 4D 4F 44 45 5F 4D 41 4E 55 41 4C 20 53 45 54 XX XX 0D 0A` |
| 14 | **SETMODEAUTOMATIC** | `78 78 03 19 12 34 56 78 90 12 34 56 53 45 54 4D 4F 44 45 41 55 54 4F 4D 41 54 49 43 XX XX 0D 0A` | `MODE_AUTOMATIC SET` | `78 78 04 19 E1 5E 1E A4 93 B0 4D 4F 44 45 5F 41 55 54 4F 4D 41 54 49 43 20 53 45 54 XX XX 0D 0A` |
| 15 | **SETMODESERVICE** | `78 78 03 17 12 34 56 78 90 12 34 56 53 45 54 4D 4F 44 45 53 45 52 56 49 43 45 XX XX 0D 0A` | `MODE_SERVICE SET` | `78 78 04 17 E1 5E 1E A4 93 B0 4D 4F 44 45 5F 53 45 52 56 49 43 45 20 53 45 54 XX XX 0D 0A` |
| 16 | **SETBLEPASSKEY**<br>(value 123456) | `78 78 03 1D 12 34 56 78 90 12 34 56 53 45 54 42 4C 45 50 41 53 53 4B 45 59 2C 31 32 33 34 35 36 XX XX 0D 0A` | `BLE CONFIG OK`<br>`BLE CONFIG ERR` | Success: `78 78 04 15 E1 5E 1E A4 93 B0 42 4C 45 20 43 4F 4E 46 49 47 20 4F 4B XX XX 0D 0A`<br>Error: `78 78 04 16 E1 5E 1E A4 93 B0 42 4C 45 20 43 4F 4E 46 49 47 20 45 52 52 XX XX 0D 0A` |
| 17 | **SETBLESEC**<br>(0 or 1) | `78 78 03 15 12 34 56 78 90 12 34 56 53 45 54 42 4C 45 53 45 43 2C 31 XX XX 0D 0A`<br>`78 78 03 15 12 34 56 78 90 12 34 56 53 45 54 42 4C 45 53 45 43 2C 30 XX XX 0D 0A` | `BLE CONFIG OK`<br>`BLE CONFIG ERR` | Same as SETBLEPASSKEY |
| 18 | **SETRELAY3X**<br>(0 or 1) | `78 78 03 15 12 34 56 78 90 12 34 56 53 45 54 52 45 4C 41 59 33 58 2C 31 XX XX 0D 0A`<br>`78 78 03 15 12 34 56 78 90 12 34 56 53 45 54 52 45 4C 41 59 33 58 2C 30 XX XX 0D 0A` | `AUTO RELAY OK`<br>`AUTO RELAY ERR` | Success: `78 78 04 15 E1 5E 1E A4 93 B0 41 55 54 4F 20 52 45 4C 41 59 20 4F 4B XX XX 0D 0A`<br>Error: `78 78 04 16 E1 5E 1E A4 93 B0 41 55 54 4F 20 52 45 4C 41 59 20 45 52 52 XX XX 0D 0A` |
| 19 | **SETRELAYBLE**<br>(0 or 1) | `78 78 03 16 12 34 56 78 90 12 34 56 53 45 54 52 45 4C 41 59 42 4C 45 2C 31 XX XX 0D 0A`<br>`78 78 03 16 12 34 56 78 90 12 34 56 53 45 54 52 45 4C 41 59 42 4C 45 2C 30 XX XX 0D 0A` | `AUTO RELAY OK`<br>`AUTO RELAY ERR` | Same as SETRELAY3X |
| 20 | **SETRELAYSIM**<br>(0 or 1) | `78 78 03 16 12 34 56 78 90 12 34 56 53 45 54 52 45 4C 41 59 53 49 4D 2C 31 XX XX 0D 0A`<br>`78 78 03 16 12 34 56 78 90 12 34 56 53 45 54 52 45 4C 41 59 53 49 4D 2C 30 XX XX 0D 0A` | `AUTO RELAY OK`<br>`AUTO RELAY ERR` | Same as SETRELAY3X |

---

## Packet Byte Breakdown Examples

### Example 0: GW_HEALTH Packet (Type 0x01)

**Request Packet Breakdown:**
```
78 78        - Header (fixed)
01           - Packet type (GW Health)
0C           - Payload length: 12 bytes (IMEI 8 + Status 1 + Speed 1 + CRC 2)
12 34 56 78 90 12 34 56 - IMEI (8 bytes, example)
05           - Status byte: Bit 2=Tamper, Bit 1=Charge, Bit 0=ACC
              (0x05 = 00000101b = Tamper Normal, Charge ON, ACC HIGH)
00           - Speed (1 byte, km/h)
XX XX        - CRC-16 (calculate from offset 2 to end of speed)
0D 0A        - Stop bytes (fixed)
```

**Example Request (Hex):**
```
78 78 01 0C 12 34 56 78 90 12 34 56 05 00 XX XX 0D 0A
```
*Total Length: 18 bytes*

**Status Byte Decoding:**
- `0x00` = Tamper Normal, Charge OFF, ACC LOW (00000000b)
- `0x01` = Tamper Normal, Charge OFF, ACC HIGH (00000001b)
- `0x02` = Tamper Normal, Charge ON, ACC LOW (00000010b)
- `0x03` = Tamper Normal, Charge ON, ACC HIGH (00000011b)
- `0x04` = Tamper Triggered, Charge OFF, ACC LOW (00000100b)
- `0x05` = Tamper Normal, Charge ON, ACC HIGH (00000101b) - example above
- `0x06` = Tamper Triggered, Charge ON, ACC LOW (00000110b)
- `0x07` = Tamper Triggered, Charge ON, ACC HIGH (00000111b)

**Response Packet Breakdown:**
```
78 78        - Header (fixed)
02           - Response packet type (GW Health Response)
13           - Payload length: 19 bytes (Content 17 + CRC 2)
E1 5E 1E A4 93 B0 - Device's own MAC address (6 bytes)
[sensor_status: 1 byte] - Bits: 0=IGN_OUT, 1=IGN_IN, 2=Service, 3=POWER_IN, 4=Relay, 5=Siren
[data_0: 1 byte] - charge_sense(high 4 bits) + charge_off_count(low 4 bits)
[data_1: 1 byte] - RSSI value (signed, -128 to 127)
[data_2: 2 bytes] - 16-bit value (currently 0x0000, placeholder)
[data_3: 2 bytes] - connection_count(high byte) + disconnection_count(low byte)
[data_4: 2 bytes] - reset_value(high byte) + reset_count(low byte)
[hwversion: 1 byte] - Hardware version (currently 0x01)
[fwversion: 1 byte] - Firmware version (currently 0x01)
[sensor_status_ext: 1 byte] - Extended sensor status (currently 0x00)
XX XX        - CRC-16 (calculate from offset 2 to end of content)
0D 0A        - Stop bytes (fixed)
```

**Example Response (Hex):**
```
78 78 02 13 E1 5E 1E A4 93 B0 00 00 00 00 00 00 00 00 00 00 01 01 00 XX XX 0D 0A
```
*Total Length: 25 bytes*

**Response Content Details:**
- **sensor_status** byte (bits):
  - Bit 0: `ADC_IGN_OUT > 0` (Ignition out voltage detected)
  - Bit 1: `ADC_IGN_IN > 0` (Ignition in voltage detected)
  - Bit 2: Service mode active
  - Bit 3: `ADC_POWER_IN > 0` (Power in voltage detected)
  - Bit 4: Relay status (ON=1, OFF=0)
  - Bit 5: Siren status (ON=1, OFF=0)
  
- **data_0** byte:
  - High 4 bits (0xF0): `charge_sense` = (power_in_voltage * 15) / 3300, clamped to 0-15
  - Low 4 bits (0x0F): `charge_off_count` = charge off trigger count, clamped to 0-15
  
- **data_1** byte:
  - RSSI value (-128 to 127, signed byte)
  
- **data_2** (16-bit):
  - Currently unused (0x0000)
  
- **data_3** (16-bit):
  - High byte: Connection count
  - Low byte: Disconnection count
  
- **data_4** (16-bit):
  - High byte: Reset value
  - Low byte: Reset count

---

### Example 1: CHARGEON Command

**Request Packet Breakdown:**
```
78 78        - Header (fixed)
03           - Packet type (Command)
12           - Payload length: 18 bytes (IMEI 8 + CMD 8 + CRC 2)
12 34 56 78 90 12 34 56 - IMEI (8 bytes, example)
43 48 41 52 47 45 4F 4E - Command "CHARGEON" (ASCII)
XX XX        - CRC-16 (calculate from offset 2 to end of command)
0D 0A        - Stop bytes (fixed)
```

**Response Packet Breakdown:**
```
78 78        - Header (fixed)
04           - Response packet type (Command Response)
13           - Payload length: 19 bytes (Device MAC 6 + RESP 11 + CRC 2)
E1 5E 1E A4 93 B0 - Device's own MAC address
43 48 41 52 47 45 5F 4F 4E 21 21 - Response "CHARGE_ON!!" (ASCII)
XX XX        - CRC-16 (calculate from offset 2 to end of response)
0D 0A        - Stop bytes (fixed)
```

---

### Example 2: RELAYON Command (Success Case)

**Request:**
```
78 78 03 11 12 34 56 78 90 12 34 56 52 45 4C 41 59 4F 4E XX XX 0D 0A
```

**Breakdown:**
- Payload Len: `11` = 17 bytes (IMEI 8 + CMD 7 + CRC 2)
- IMEI: `12 34 56 78 90 12 34 56` (8 bytes, example)
- Command: `52 45 4C 41 59 4F 4E` = "RELAYON"

**Response:**
```
78 78 04 11 E1 5E 1E A4 93 B0 49 47 4E 20 4F 46 46 20 4F 4B XX XX 0D 0A
```

**Breakdown:**
- Payload Len: `11` = 17 bytes (Device MAC 6 + RESP 9 + CRC 2)
- Response: `49 47 4E 20 4F 46 46 20 4F 4B` = "IGN OFF OK"

---

### Example 3: SETMAC Command (with value)

**Request:**
```
78 78 03 1D 12 34 56 78 90 12 34 56 53 45 54 4D 41 43 2C 31 32 33 34 35 36 37 38 39 41 42 43 XX XX 0D 0A
```

**Breakdown:**
- Payload Len: `1D` = 29 bytes (IMEI 8 + CMD 19 + CRC 2)
- IMEI: `12 34 56 78 90 12 34 56` (8 bytes, example)
- Command: `53 45 54 4D 41 43 2C 31 32 33 34 35 36 37 38 39 41 42 43` = "SETMAC,123456789ABC"

**Response (Success):**
```
78 78 04 0E E1 5E 1E A4 93 B0 4D 41 43 20 4F 4B XX XX 0D 0A
```

**Breakdown:**
- Payload Len: `0E` = 14 bytes (Device MAC 6 + RESP 6 + CRC 2)
- Response: `4D 41 43 20 4F 4B` = "MAC OK"

---

### Example 4: GETMAC Command

**Request:**
```
78 78 03 10 12 34 56 78 90 12 34 56 47 45 54 4D 41 43 XX XX 0D 0A
```

**Breakdown:**
- Payload Len: `10` = 16 bytes (IMEI 8 + CMD 6 + CRC 2)
- IMEI: `12 34 56 78 90 12 34 56` (8 bytes, example)
- Command: `47 45 54 4D 41 43` = "GETMAC"

**Response (Example MAC: `12 34 56 78 9A BC`):**
```
78 78 04 20 E1 5E 1E A4 93 B0 12 34 56 78 9A BC 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 XX XX 0D 0A
```

**Breakdown:**
- Payload Len: `20` = 32 bytes (Device MAC 6 + MAC_DATA 6 + padding 18 + CRC 2)
- Response: Device MAC `12 34 56 78 9A BC` + 18 zero padding bytes

---

## ASCII Character Reference

| Character | Hex | Usage |
|-----------|-----|-------|
| Space | `20` | Used in response strings |
| Comma | `2C` | Separator in commands with values |
| Exclamation | `21` | Used in response strings |
| Colon | `3A` | Used in response strings |
| Underscore | `5F` | Used in response strings |

---

## CRC Calculation Notes

1. **CRC Algorithm:** CRC-16 Modbus (polynomial 0x8005)
2. **Calculation Range:** From offset 2 (packet type) to end of content
3. **Byte Order:** Result is byte-swapped before insertion (low byte first, high byte second)
4. **Initial Value:** 0xFFFF
5. **Lookup Table:** 256-entry table (defined in `utils.c`)

**All `XX XX` values in examples must be calculated using the above algorithm.**

---

## Important Notes

1. **IMEI/MAC Address Usage:**
   - **Request**: IMEI (8 bytes) - Gateway device identifier
   - **Response**: Device's own MAC address (6 bytes, from `terminal_info.runtime.macid`)

2. **Payload Length Field:**
   - **Request**: Includes IMEI(8) + Content (Command) + CRC(2)
   - **Response**: Includes Device MAC(6) + Content (Response) + CRC(2)
   - Does NOT include: Header(2) + Type(1) + Stop(2)

3. **Variable Response Conditions:**
   - **RELAYON**: Success = `IGN OFF OK`, Error = `CNA:RELAYON` (speed check failed or service mode)
   - **SRNON**: Success = `SRN ON OK`, Error = `CNA:MAIN_ON` (service mode or failure)
   - **SETMAC/SETBLEPASSKEY/etc**: Success = `XXX OK`, Error = `XXX ERR` (storage save failure)

4. **Command Value Format:**
   - Numeric: `SETBLESEC,1` or `SETBLESEC,0`
   - Hex String: `SETMAC,123456789ABC` (12 hex characters, 6 bytes)

5. **Total Packet Length:**
   - Request: 2 (header) + 1 (type) + 1 (len) + Payload Len + 2 (stop) = 6 + Payload Len
   - Response: 2 (header) + 1 (type) + 1 (len) + Payload Len + 2 (stop) = 6 + Payload Len

---

---

## Protocol Changes (v3.0)

**Important Update:** Command packets now use **IMEI (8 bytes)** instead of **MAC (6 bytes)** in the request packet structure.

- **Request packets**: Use IMEI field (8 bytes) after payload length
- **Response packets**: Still use device MAC address (6 bytes) as before
- **Payload length calculation**: Changed from `MAC(6) + Command + CRC(2)` to `IMEI(8) + Command + CRC(2)`
- **Command string offset**: Changed from offset 10 to offset 12 (due to IMEI being 2 bytes longer than MAC)

All example hex packets in this document have been updated to reflect the new IMEI-based structure.

---

*Document Version: 2.0*  
*Updated based on packet_parser.c v3.0 changes (IMEI-based command packets)*
