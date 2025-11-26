# FUNCTIONALITY TEST SEQUENCE
1. AG Default mode Test.
2. AG Mode transition Test with Legacy commands.
3. AG Mode transition Test with new commands.
4. AG Relay, Siren operation commands in all three modes.

5. AUTO MODE
    1. Theft Detection Tests
        1. Verify Relay, Siren is being triggered.
        2. Verify Trigger reason is being passed.
    2. Verify user sent commands are executed perfectly.

6. MANUAL MODE
    1. Verify user sent commands are executed perfectly.
    2. Verify no automatic theft detection.

7. SERVICE MODE
    1. Confirm no other command except mode change command is being executed.
    2. Confirm that attempts to send command results in appropriate error and no action.

8. Test Rapid toggling of Modes and commands to check system robustness


# PACKET STRUCURE REFERENCE DOCUMENTATION

## GENERAL STRUCTURE OF A PACKET
```
                      ┌── Length calculated: PAYLOAD (X) + CRC (2) = (2 + X) Bytes
                      |
                 |--------|
┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│ (2 byte)│(1 B) │ (1 B)  │     (xx bytes)    │(2 B) │(2 B)  │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                                              |------|
                                                  │
                    CRC calculated over: ─────────┘
                    LENGTH (1) + PAYLOAD (xx)


- START: Start Bytes (0x78 0x78)

- TYPE: Type of Packets being used {0x01, 0x02, 0x03, 0x04}
    - 0x01: Healthon / Chargeon
    - 0x02: Healthon / Chargeon Response packet
    - 0x03: Command Packet
    - 0x04: Command response packet

- LENGTH: Declared Packet length, counted as number of bytes in PAYLOAD + number of bytes in CRC.

- PAYLOAD: Actual Data being transmitted

- CRC: Checksum calculated for LENGTH + PAYLOAD Bytes, Checksum is calculated using CRC-16 Modbus.

- STOP: Stop Bytes (0x0D 0x0A)

NOTE
-----
Healthon and Chargeon refer to same packet type, and these names are used interchangebly in AG.
```

### HEALTH/CHARGEON PACKET STRUCTURE
```
┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│ (2 byte)│ (1 B)│  (1 B) │     (10 bytes)    │ (2 B)│ (2 B) │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                          |-------------------|
                                    │
                                    ▼
                        ┌──────┬────────┬───────┐
                        │ IMEI │ STATUS │ SPEED │
                        │ (8 B)│ (1 B)  │ (1 B) │
                        └──────┴────────┴───────┘

TYPE Byte: (0x01)
-----------------

STATUS Byte:
--------------
Bit:  7   6   5   4   3   2        1        0
     [─] [─] [─] [─] [─] [TAMPER] [CHARGE] [ACC]
                          │        │        │
                          │        │        └─ 0=Low, 1=High
                          │        └────────── 0=Off, 1=On
                          └─────────────────── 0=Normal, 1=Triggered

STATUS Byte Flags
------------------
- BIT 0: ACC :- 
- BIT 1: CHARGE :- Weather power is connected to GW device
- BIT 2: TAMPER :- 


SPEED Byte:
-----------
- Speed of vehicle in km/h

Example packet:
7878 01 0C 1122334455667788 00 11 581E 0D0A
│    │  │  │                │  │  │    │
│    │  │  │                │  │  │    └─ STOP Marker
│    │  │  │                │  │  └────── CRC = 0x581E
│    │  │  │                │  └───────── SPEED = 17 km/h
│    │  │  │                └──────────── STATUS = 0x00 (all flags off)
│    │  │  └───────────────────────────── IMEI = 0x1122334455667788
│    │  └──────────────────────────────── LENGTH = 12 bytes
│    └─────────────────────────────────── TYPE = Healthon
└──────────────────────────────────────── START Marker
```

### HEALTH/CHARGEON RESPONSE PACKET STRUCTURE
```
FRAME FORMAT
--------------
┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│(2 byte) │(1 B) │ (1 B)  │     (20 bytes)    │(2 B) │(2 B)  │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                          |-------------------|
                                    │
                                    ▼
┌───────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┐
│  MAC  │ DATA_0 │ DATA_1 │ DATA_2 │ DATA_3 │ DATA_4 │ DATA_5 │ DATA_6 │ DATA_7 │ DATA_8 │
│ (6 B) │  (1 B) │  (1 B) │  (1 B) │  (2 B) │  (2 B) │  (2 B) │  (2 B) │  (2 B) │  (1 B) │
└───────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┘

TYPE Byte: (0x02)
------------------

DATA_0 | SENSOR_STATUS (1 Byte)
--------------------------------

Bit numbering (LSB = bit 0):

Bit:   7    6        5                4               3                 2                  1        0
      [─]  [─]  [IGN_OUT_VOLTAGE] [IGN_IN_VOLTAGE] [MODE_SERVICE] [POWER_IN_VOLTAGE]    [RELAY]  [SIREN]
                   │                │               │               │                    │        │
                   │                │               │               │                    │        └─ Bit 0: SIREN (0 = Off, 1 = On)
                   │                │               │               │                    └────────── Bit 1: RELAY (0 = Off, 1 = On)
                   │                │               │               └─────────────────────────────── Bit 2: POWER_IN_VOLTAGE (0 = Undetected, 1 = Detected)
                   │                │               └─────────────────────────────────────────────── Bit 3: MODE_SERVICE (0 = False, 1 = True)
                   │                └─────────────────────────────────────────────────────────────── Bit 4: IGN_IN_VOLTAGE (0 = Undetected, 1 = Detected)
                   └──────────────────────────────────────────────────────────────────────────────── Bit 5: IGN_OUT_VOLTAGE (0 = Undetected, 1 = Detected)

Bits 6–7: Reserved (must be written as 0 and ignored on receive).


DATA_1 | CHARGE_INFO (1 Byte)
-----------------------------

- If power_in_voltage > 1000 (same units as used for POWER_IN_VOLTAGE), then CHARGE_SENSE = 0x01.  
- `charge_off_count`: number of charge‑off packets detected (max value 15).

Bit allocation:

- Bits 4–7: `CHARGE_SENSE`  
- Bits 0–3: `CHARGE_OFF_COUNT`  


DATA_2 | RSSI (1 Byte)
----------------------

- Contains the RSSI value (signed or unsigned as defined elsewhere in the spec).  


DATA_3 | INTERNAL BATTERY VOLTAGE (2 Bytes)
-------------------------------------------

- Internal battery voltage in big‑endian order (MSB first, then LSB).  


DATA_4 | AG CONNECTION COUNT / DISCONNECTION COUNT (2 Bytes)
------------------------------------------------------------

- Higher 8 bits (MSB): AG connection count.  
- Lower 8 bits (LSB): AG disconnection count.  


DATA_5 | RESET VALUE / RESET COUNT (2 Bytes)
--------------------------------------------

- Higher 8 bits (MSB): `reset_value_num`.  
- Lower 8 bits (LSB): `reset_count`.  


DATA_6 | HARDWARE_VERSION (2 Bytes)
-----------------------------------

- Higher 8 bits (MSB): hardware version raw value.  
- Lower 8 bits (LSB): fixed 0x00.  
- On the server, the MSB is converted to decimal, divided by 100, and reported as the HW version.  


DATA_7 | FIRMWARE_VERSION (2 Bytes)
-----------------------------------

- Higher 8 bits (MSB): firmware version raw value.  
- Lower 8 bits (LSB): fixed 0x00.  
- On the server, the MSB is converted to decimal, divided by 100, and reported as the FW version.  


DATA_8 | PROTECT_OFF (1 Byte)
-----------------------------

- `PROTECT_OFF` = 0x01 if mode is MANUAL.  
- `PROTECT_OFF` = 0x00 otherwise.  


Example packet:
----------------
7878021600000000000000005800000000000001000302007F320D0A

|--|  |--| |--||------------| |--| |--| |--| |----| |----| |----| |----|  |--|  |--| |----| |----|
7878   02   16  000000000000   00   00   58   0000   0000   0000   0100   0300   02   7F32   0D0A
  │     │    │        │         │   │    │     │      │      │      │      │      │    │      │
  │     │    │        │         │   │    │     │      │      │      │      │      │    │      │
START  TYPE  LEN     MAC     SENSOR CHG  RSSI RES1  RES2    RES3  HWVER  FWVER  PROT  CRC    STOP
(2B)   (1B)  (1B)   (6B)      (1B) (1B)  (1B) (2B)  (2B)   (2B)   (2B)   (2B)  (1B)   (2B)    (2B)


Field Mapping:
- START:         7878         (2 bytes)    -- Start marker
- TYPE:          02           (1 byte)     -- Packet type
- LENGTH:        16           (1 byte)     -- User/data length (typically payload+CRC)
- MAC ADDRESS:   000000000000 (6 bytes)    -- Device MAC address
- SENSOR STATUS: 00           (1 byte)     -- Sensor flags
- CHARGE INFO:   00           (1 byte)     -- Charge sense + charge off count
- RSSI:          58           (1 byte)     -- RSSI (signal strength, decimal 88)
- RESERVED 1:    0000         (2 bytes)    -- Reserved (data_3)
- RESERVED 2:    0000         (2 bytes)    -- Reserved (data_4)
- RESERVED 3:    0000         (2 bytes)    -- Reserved (data_5)
- HW VERSION:    0100         (2 bytes)    -- Hardware version
- FW VERSION:    0300         (2 bytes)    -- Firmware version
- PROTECT OFF:   02           (1 byte)     -- Protection status flag
- CRC:           7F32         (2 bytes)    -- CRC checksum
- STOP:          0D0A         (2 bytes)    -- Packet end marker (\r\n)
```

### COMMAND REQUEST PACKET STRUCTURE
```
┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│ (2 byte)│(1 B) │ (1 B)  │   (8 + X bytes)   │(2 B) │(2 B)  │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                          |-------------------|
                                    │
                                    ▼
            ┌──────────┬──────────────────────────────┐
            │   IMEI   │      COMMAND STRING (ASCII)  │
            │ (8 byte) │             (X byte)         │
            └──────────┴──────────────────────────────┘

TYPE Byte: (0x03)
-----------------

Example packet:
----------------
- RELAYON command packet:
7878 03 xx 1122334455667788  4321 0D0A
│    │  │  │                │  │  │    │
│    │  │  │                │  │  │    └─ STOP
│    │  │  │                │  │  └────── CRC
│    │  │  │                │  └───────── 
│    │  │  │                └──────────── 
│    │  │  └───────────────────────────── IMEI = 0x1122334455667788
│    │  └──────────────────────────────── LENGTH = xx bytes
│    └─────────────────────────────────── TYPE = CHARGEON
└──────────────────────────────────────── START marker
```

### COMMAND RESPONSE PACKET STRUCTURE
```
┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│ (2 byte)│(1 B) │ (1 B)  │     (XX bytes)    │(2 B) │(2 B)  │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                          |-------------------|
                                    │
                                    ▼
                        ┌───────┬──────────────────┐
                        │  MAC  │ CMD RESPONSE STR │
                        │ (6 B) │     (x B)        │
                        └───────┴──────────────────┘

Example packet:
7878031200000000000049474E204F4646204F4BF3380D0A

7878  03  12 00000000000049474E204F4646204F4B F338  0D0A
|--| |-| |-| |------------------------------| |---||----|
  │   │   │                   │                 │     │
START TYPE LEN              
```

### GETINFO COMMAND PACKET STRUCTURE
```
┌─────────┬──────┬────────┬─────────────────────────────┬──────┬────────┐
│ HEADER  │ TYPE │ LENGTH │         PAYLOAD             │ CRC  │  STOP  │
│ 0x7878  │ 0x04 │ 0x1E   │      (30 bytes)             │(2 B) │ 0x0D0A │
│ (2 byte)│(1 B) │ (1 B)  │                             │      │ (2 B)  │
└─────────┴──────┴────────┴─────────────────────────────┴──────┴────────┘
                          |-----------------------------|
                                        │
                                        ▼
┌────────┬────────────────────────────────────────────────────┬─────────┐
│  MAC   │           COMMAND FIELDS (23 bytes)                │   CRC   │
│(6 byte)│                                                    │ (2 byte)│
└────────┴────────────────────────────────────────────────────┴─────────┘
         |----------------------------------------------------|
                                        │
                                        ▼
┌────────────┬──────────────┬──────────────┬──────────────┬──────────────┬──────────────┬──────────────┬──────────────┐
│ Mode (M)   │ Relay (R)    │ Siren (S)    │ Ignition (I) │ Voltage (P)  │ Speed (SP)   │ Uptime (U)   │ Firmware (V) │
│ 2 bytes    │ 2 bytes      │ 2 bytes      │ 2 bytes      │ 2 bytes      │ 3 bytes      │ 5 bytes      │ 4 bytes      │
├────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┤──────────────┼──────────────┤
│ 0x4D [val] │ 0x52 [val]   │ 0x53 [val]   │ 0x49 [val]   │ 0x50 [val]   │ 0x53 0x50... │ 0x55 [val]   │ 0x56 [val]   │
└────────────┴──────────────┴──────────────┴──────────────┴──────────────┴──────────────┴──────────────┴──────────────┘

Example packet:
7878 04 1E BE85D98F04C8 4D30 5231 5330 4930 5031 535035 5533333239 56323031 0CD5 0D0A
│    │  │       │         │   │    │    │    │    │         │          │      │    │
│    │  │       │         │   │    │    │    │    │         │          │      │    └──── STOP
│    │  │       │         │   │    │    │    │    │         │          │      └───────── CRC checksum
│    │  │       │         │   │    │    │    │    │         │          └──────────────── Firmware: 'V' + '201' (version 2.01)
│    │  │       │         │   │    │    │    │    │         └─────────────────────────── Uptime: 'U' + '33329' (33329 seconds)
│    │  │       │         │   │    │    │    │    └───────────────────────────────────── Speed: 'S' + 'P' + '5' (speed = 5)
│    │  │       │         │   │    │    │    └────────────────────────────────────────── Voltage: 'P' + '1'
│    │  │       │         │   │    │    └─────────────────────────────────────────────── Ignition: 'I' + '0' (off)
│    │  │       │         │   │    └──────────────────────────────────────────────────── Siren: 'S' + '0' (off)
│    │  │       │         │   └───────────────────────────────────────────────────────── Relay: 'R' + '1' (on)
│    │  │       │         └───────────────────────────────────────────────────────────── Mode: 'M' + '0'
│    │  │       └─────────────────────────────────────────────────────────────────────── MAC Address
│    │  └─────────────────────────────────────────────────────────────────────────────── LENGTH (30 bytes payload)
│    └────────────────────────────────────────────────────────────────────────────────── TYPE=0x04
└─────────────────────────────────────────────────────────────────────────────────────── START
```