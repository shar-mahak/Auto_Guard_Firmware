## FUNCTIONALITY TEST SEQUENCE
- AG Default mode Test.
- AG Mode transition Test with Legacy commands.
- AG Mode transition Test with new commands.
- AG Relay, Siren operation commands in all three modes.

- AUTO MODE
    - Theft Detection Tests
        - Verify Relay, Siren is being triggered.
        - Verify Trigger reason is being passed.
    - Verify user sent commands are executed perfectly.

- MANUAL MODE
    - Verify user sent commands are executed perfectly.
    - Verify no automatic theft detection.

- SERVICE MODE
    - Confirm no other command except mode change command is being executed.
    - Confirm that attempts to send command results in appropriate error and no action.

- Test Rapid toggling of Modes and commands to check system robustness


## GENERAL STRUCTURE OF A PACKET
```
                    ┌── Length calculated: PAYLOAD (10) + CRC (2) = 0x0C
                    |
┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│ (2 byte)│(1 B) │ (1 B)  │     (10 bytes)    │(2 B) │(2 B)  │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                                                 │
                    CRC calculated over: ────────┘
                    LENGTH (1) + PAYLOAD (10)


START: 0x78 0x78
TYPE: {0x01, 0x02, 0x03, 0x04}
STOP: 0x0D 0x0A

TYPE 0x01: CHARGEON/HEALTHON Packet Type
TYPE 0x02: CHARGEON Response Packet Type
TYPE 0x03: COMMAND Packet Type (e.g., RELAYON, SRNON, etc...)
TYPE 0x04: COMMAND Packet response Type
```

### HEALTH/CHARGEON PACKET STRUCTURE
```
┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│ (2 byte)│ (1 B)│  (1 B) │     (10 bytes)    │ (2 B)│ (2 B) │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                                    │
                                    ▼
                        ┌──────┬────────┬───────┐
                        │ IMEI │ STATUS │ SPEED │
                        │ (8 B)│ (1 B)  │ (1 B) │
                        └──────┴────────┴───────┘

STATUS Byte:
Bit:  7   6   5   4   3   2        1        0
     [─] [─] [─] [─] [─] [TAMPER] [CHARGE] [ACC]
                          │        │        │
                          │        │        └─ 0=Low, 1=High
                          │        └────────── 0=Off, 1=On
                          └─────────────────── 0=Normal, 1=Triggered
                          
SPEED Byte: Speed of vehicle in km/h

Example packet:
7878 01 0C 1122334455667788 00 11 4321 0D0A
│    │  │  │                │  │  │    │
│    │  │  │                │  │  │    └─ STOP
│    │  │  │                │  │  └────── CRC
│    │  │  │                │  └───────── SPEED = 0x11
│    │  │  │                └──────────── STATUS = 0x00 (all flags off)
│    │  │  └───────────────────────────── IMEI = 0x1122334455667788
│    │  └──────────────────────────────── LENGTH = 12 bytes
│    └─────────────────────────────────── TYPE = CHARGEON
└──────────────────────────────────────── START marker
```

### HEALTH/CHARGEON RESPONSE PACKET STRUCTURE
```

NEED TO VERIFY THIS PACKET SOMETHINGS WRONG HERE

┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│ (2 byte)│(1 B) │ (1 B)  │     (18 bytes)    │(2 B) │(2 B)  │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                                    │
                                    ▼
┌───────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┐
│  MAC  │ DATA_0 │ DATA_1 │ DATA_2 | DATA_3 | DATA_4 | DATA_5 | DATA_6 | DATA_7 |
│ (6 B) │  (1 B) │  (1 B) │  (1 B) |  (2 B) |  (2 B) |  (2 B) |  (2 B) |  (1 B) |
└───────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┘

DATA_0 | SENSOR_STATUS (1 Byte):
Bit:  7   6   5   4     3      2       1       0
     [─] [─] [─] [─] [SIRON] [RELAY] [SERVICE] [IGN]
                       │       │       │         │
                       │       │       │         └─ Ignition: 0=Off, 1=On
                       │       │       └─────────── Service: 0=Normal, 1=Active
                       │       └─────────────────── Relay: 0=Off, 1=On
                       └─────────────────────────── Siren: 0=Off, 1=On

DATA_1 | CHARGE_INFO (1 Byte):
CHARGE_SENSE + CHARGE_OFF_COUNT

# DESCRIBE HOW CHARGE_INFO BYTES PROTOCOL HERE

DATA_2 | RSSI (1 Byte):

DATA_3  | INTERNAL BATTERY VOLTAGE (2 Byte):
in little endian

DATA_4 | AG CONNECTION COUNT, AG DISCONNECTION COUNT(2 Byte):

DATA_5 | HARDWARE_VERSION (2 Byte):

DATA_6 | FIRMWARE_VERSION (2 Byte):

DATA_7 | PROTECT_ON (1 Byte):

Example packet:
7878 02 18 AABBCCDDEEFF 0F 2A 55 0000 0000 0102 0304 01 XXXX 0D0A
│    │  │  │            │  │  │  │    │    │    │    │   │    │
│    │  │  │            │  │  │  │    │    │    │    │   │    └─ STOP
│    │  │  │            │  │  │  │    │    │    │    │   └────── CRC
│    │  │  │            │  │  │  │    │    │    │    └───────── PROTECT_ON=0x01
│    │  │  │            │  │  │  │    │    │    └────────────── FW_VER=3.4
│    │  │  │            │  │  │  │    │    └─────────────────── HW_VER=1.2
│    │  │  │            │  │  │  │    └──────────────────────── Reserved / ()
│    │  │  │            │  │  │  └───────────────────────────── Reserved / ()
│    │  │  │            │  │  └──────────────────────────────── RSSI=85
│    │  │  │            │  └─────────────────────────────────── CHARGE_INFO = CHARGE_SENSE + CHARGE_OFF_COUNT
│    │  │  │            └────────────────────────────────────── SENSOR_STATUS
│    │  │  └─────────────────────────────────────────────────── MAC Address
│    │  └────────────────────────────────────────────────────── LENGTH=24
│    └───────────────────────────────────────────────────────── TYPE=0x02
└────────────────────────────────────────────────────────────── START
```

### COMMAND REQUEST PACKET STRUCTURE
```
┌─────────┬──────┬────────┬───────────────────┬──────┬───────┐
│  START  │ TYPE │ LENGTH │      PAYLOAD      │ CRC  │ STOP  │
│ (2 byte)│(1 B) │ (1 B)  │   (8 + X bytes)   │(2 B) │(2 B)  │
└─────────┴──────┴────────┴───────────────────┴──────┴───────┘
                                    │
                                    ▼
            ┌──────────┬──────────────────────────────┐
            │   IMEI   │      COMMAND STRING (ASCII)  │
            │ (8 byte) │             (X byte)         │
            └──────────┴──────────────────────────────┘

Example packet:
RELAYON command packet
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
                                    │
                                    ▼
                        ┌───────┬──────────────────┐
                        │  MAC  │ CMD RESPONSE STR │
                        │ (6 B) │     (1 B)        │
                        └───────┴──────────────────┘

Example packet:
```

### GETINFO COMMAND PACKET STRUCTURE
```
┌─────────┬──────┬────────┬─────────────────────────────┬──────┬────────┐
│ HEADER  │ TYPE │ LENGTH │         PAYLOAD             │ CRC  │  STOP  │
│ 0x7878  │ 0x04 │ 0x1E   │      (30 bytes)             │(2 B) │ 0x0D0A │
│ (2 byte)│(1 B) │ (1 B)  │                             │      │ (2 B)  │
└─────────┴──────┴────────┴─────────────────────────────┴──────┴────────┘
                                        │
                                        ▼
┌────────┬────────────────────────────────────────────────────┬─────────┐
│  MAC   │           COMMAND FIELDS (23 bytes)                │   CRC   │
│(6 byte)│                                                    │ (2 byte)│
└────────┴────────────────────────────────────────────────────┴─────────┘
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
│    │  │       │         │   │    │    │    │    │         │          │      │    └─────── STOP
│    │  │       │         │   │    │    │    │    │         │          │      └──────────── CRC checksum
│    │  │       │         │   │    │    │    │    │         │          └─────────────────── Firmware: 'V' + '201' (version 2.01)
│    │  │       │         │   │    │    │    │    │         └────────────────────────────── Uptime: 'U' + '33329' (33329 seconds)
│    │  │       │         │   │    │    │    │    └──────────────────────────────────────── Speed: 'S' + 'P' + '5' (speed = 5)
│    │  │       │         │   │    │    │    └───────────────────────────────────────────── Voltage: 'P' + '1'
│    │  │       │         │   │    │    └────────────────────────────────────────────────── Ignition: 'I' + '0' (off)
│    │  │       │         │   │    └─────────────────────────────────────────────────────── Siren: 'S' + '0' (off)
│    │  │       │         │   └──────────────────────────────────────────────────────────── Relay: 'R' + '1' (on)
│    │  │       │         └──────────────────────────────────────────────────────────────── Mode: 'M' + '0'
│    │  │       └────────────────────────────────────────────────────────────────────────── MAC Address
│    │  └────────────────────────────────────────────────────────────────────────────────── LENGTH (30 bytes payload)
│    └───────────────────────────────────────────────────────────────────────────────────── TYPE=0x04
└────────────────────────────────────────────────────────────────────────────────────────── START
```