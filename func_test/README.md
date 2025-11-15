
## Functionanl Test
- All Command Response & actions performed by AG
- State validity
- State Remembring after reboot
- 3 chargeoff command sent at 5 sec interval
- 1 chargeon command sent and the no commaand for 1 min
    - BLE connection maintained
    - BLE disconnected
- Tests for verifying AUTO mode


## TODO
- Implement GW simulator
    - 1. Recieve ChargeOn every 5 secs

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


## COMMAND LIST TABLE

## PACKET STRUCTUERE
### HEALTH/CHARGEON REQUEST PACKET
```
[START BITS: 0x78 0x78 (2 Bytes)] [Packet Type: 0x01 (1 Byte)] [Packet Length:(1 Byte)] [IMEI: 8 bytes] [Status: (1 Byte)] [Speed: (1 Byte)] [CRC: (2 Bytes)] [STOP BITS: 0x0D 0x0A (2 Bytes)]
```
#### Status
```
[BIT 7: 0] [BIT 6: 0] [BIT 5: 0] [BIT 4: 0] [BIT 3: 0] [BIT 2: TAMPER(NORMAL:0, TRIGGERED:1)] [BIT 1: CHARGE(OFF:0, ON:1)] [BIT 0: ACC(LOW:0, HIGH:1)]
```
```
NOTES:
Packet Length = IMEI (8 Bytes) + Status (1 Byte) + Speed (1 Byte) + CRC (2 Bytes)
Packet Length = 0x0C

CRC = Calculated from ( [Packet Length Byte] to [Speed] )
```

### HEALTH RESPONSE PACKET
```
[START BITS: 0x78 0x78 (2 Bytes)] [Packet Type: 0x02 (1 Byte)] [Packet Length:(1 Byte)] [MAC: 6 bytes] [data_0: (1 Byte)] [data_1: (1 Byte)] [data_2: (1 Byte)] [data_3: (2 Bytes)] [data_4: (2 Bytes)] [data_5: (2 Bytes)] [data_6: (2 Bytes)] [data_7: (1 Byte)] [CRC: (2 Bytes)] [STOP BITS: 0x0D 0x0A (2 Bytes)]
```
```
NOTES:
data_0 (1 Byte) : Sensor Status (IGN, SERVICE, RELAY, SIRON)
data_1 (1 Byte) : Charge sense + Charge off count
data_2 (1 Byte) : RSSI value
data_3 (2 Bytes):
data_4 (2 Bytes):
data_5 (2 Bytes): hardware version
data_6 (2 Bytes): firmware version
data_7 (1 Bytes): protect on
```

### COMMAND REQUEST PACKET

### COMMAND RESPONSE PACKET

### GETINFO command response packet structure
```
[HEADER: 0x78 0x78 (2 Bytes)] [Packet Type: 0x04 (1 Byte)] [Packet Length: (1 Byte)] [MAC: (6 Bytes)] [0x4D [mode_val (1 Byte)]] [0x52 [relay_status (1 Byte)]] [0x53 [siren_status (1 Byte)]] [0x49 [ignition_status (1 Byte)]] [0x50 voltage(2 Bytes)] []
```
e.g.,
78 78 04 1e be 85 d9 8f 04 c8 4d 30 52 31 53 30 49 30 50 31 53 50 35 55 33 33 32 39 56 32 30 31 0c d5 0d 0a

78 78
04
1e
be 85 d9 8f 04 c8
4d 30 // M mode_val
52 31 // R relay_status
53 30 // S siren_status
49 30 // I ignition_status
50 31 // P voltage
53 50 35 // SP speed
55 33 33 32 39 // U uptime
56 32 30 31 // V fw_ver_decimal
0c d5 // CRC
0d 0a