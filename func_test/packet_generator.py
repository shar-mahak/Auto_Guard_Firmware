import re
from typing import Tuple
from dataclasses import dataclass
from typing import ClassVar
from enum import IntFlag
import struct
import uuid
import logging
logger = logging.getLogger(__name__)
import random
random.seed(a=None, version=2)

import crc
import ag_info
import cmd_list

# =====================================================================================================
# Centralized Packets configuration class
# =====================================================================================================

@dataclass
class PacketConfig:
    """Centralized packet configuration"""
    START_BYTE: ClassVar[bytes] = bytes([0x78, 0x78])
    STOP_BYTE: ClassVar[bytes] = bytes([0x0D, 0x0A])
    
    # Packet types
    PACKET_TYPE_STATUS: ClassVar[int] = 0x01
    PACKET_TYPE_STATUS_RSP_0: ClassVar[int] = 0x02 # Currently being used Chargeon Response
    # Chargeon respose packet new protocol 0x06
    PACKET_TYPE_STATUS_RSP_1: ClassVar[int] = 0x06 # Actual value need to be decided instead of 0x06
    PACKET_TYPE_COMMAND: ClassVar[int] = 0x03
    PACKET_TYPE_COMMAND_RSP: ClassVar[int] = 0x04
    
    # Offsets
    PACKET_LENGTH_OFFSET: ClassVar[int] = 3
    OVERHEAD_BYTES_LENGTH: ClassVar[int] = 6  # START(2) + TYPE(1) + LEN(1) + STOP(2)
    
    # Device info
    DEVICE_IMEI: str = "1122334455667788"
    DEVICE_MAC: str = ""
    
    def __post_init__(self):
        if not self.DEVICE_MAC:
            self.DEVICE_MAC = self._generate_mac()
    
    @staticmethod
    def _generate_mac() -> str:
        mac_num = uuid.getnode()
        return ':'.join(format((mac_num >> i) & 0xFF, '02X') 
                       for i in range(40, -1, -8))

config = PacketConfig()

# Generate Chargeon/Healthon packet
def generate_healthon(
        speed_random_on: bool = False,
        speed: int = 5,
        status_random_on: bool = False, 
        status_acc_high: bool = True,
        status_charge_on: bool = True,
        status_tamper: bool = False,
    ) -> bytes:
    """
    Generate healthon packet

    Args:
        speed_random_on: bool = False,
        speed: int = 5,
        status_random_on: bool = False, 
        status_acc_high: bool = True,
        status_charge_on: bool = True,
        status_tamper: bool = False,

    Returns:
        pass
    
    Raises:
        pass
        
    Packet Structure:
        pass
    """
    packet_type = 0x01
    
    status = _generate_status(
        status_random_on,
        status_acc_high,
        status_charge_on,
        status_tamper
        )
    
    speed = _generate_speed(speed_random_on, speed)

    # generate payload based on status and speed for healthon
    payload = _generate_status_payload(status, speed)

    # assemple the packet
    packet = _assemble_packet(packet_type, payload)

    # validate packet integrity
    _validate_packet(packet)

    logger.debug(f"Generated CHARGEON/HEALTHON packet: {packet.hex().upper()}")

    return packet

class StatusBits(IntFlag):
    """Status bit definitions"""
    ACC_HIGH = 1 << 0      # bit 0
    CHARGE_ON = 1 << 1     # bit 1
    TAMPER = 1 << 2        # bit 2

# Generate status byte, will be used to generate Healthon backet
def _generate_status(
    random_on: bool = False,
    acc_high: bool = True,
    charge_on: bool = True,
    tamper: bool = False
) -> int:
    """
    Generate device status byte with configurable flags.
    
    Args:
        random_on: If True, randomize all status bits
        acc_high: ACC sensor state (True=high, False=low)
        charge_on: Charging state (True=charging, False=not charging)
        tamper: Tamper detection (True=triggered, False=normal)
    
    Returns:
        8-bit status value with flags set
    """
    if random_on:
        acc_high = bool(random.getrandbits(1))
        charge_on = bool(random.getrandbits(1))
        tamper = bool(random.getrandbits(1))
    
    status = 0
    if acc_high:
        status |= StatusBits.ACC_HIGH
    if charge_on:
        status |= StatusBits.CHARGE_ON
    if tamper:
        status |= StatusBits.TAMPER
    
    logger.debug(f"Generated status: 0x{status:02X} "
                f"(acc={acc_high}, charge={charge_on}, tamper={tamper})")
    
    return status

# Generate speed, to be used in Healthon packet
def _generate_speed(random_on: bool = False, speed: int = 5) -> int:
    """
    Generate speed value for packet.
    
    Args:
        random_on: If True, generate random speed (0-80 km/h)
        speed: Fixed speed value when random_on=False
    
    Returns:
        Speed value in km/h (0-100)
    
    Raises:
        ValueError: If speed is out of valid range
    """
    if random_on:
        return random.randint(0, 80)
    
    if not 0 <= speed <= 100:
        raise ValueError(f"Speed must be 0-100, got {speed}")
    
    logger.debug(f"Generated speed: {speed} km/h")
    return speed

def _generate_status_payload(status: int, speed: int) -> bytes:
    """
    Generate status packet payload using struct
    PAYLOAD: IMEI + STATUS + SPEED
    """
    
    # Pack: IMEI(8) + STATUS(1) + SPEED(1)
    imei_bytes = bytes.fromhex(config.DEVICE_IMEI)
    
    payload = struct.pack(
        '>8sBB',  # big-endian: IMEI, status, speed
        imei_bytes,
        status,
        speed
    )
    
    return payload

# def _get_packet_len(packet_type: int, cmd_str: str) -> int:
#     """
#     Calculate declared packet length for packet types 0x01, 0x02, 0x03, 0x04.
    
#     Args:
#         cmd_str: Command string (e.g., 'CHARGEON', 'RELAYON')
#         packet_type: Packet type identifier (0x01, 0x03, etc.)
    
#     Returns:
#         Total declared packet length in bytes
    
#     Raises:
#         NotImplementedError: If packet_type is not supported
#     """
#     if packet_type == PacketConfig.PACKET_TYPE_STATUS:
#         # IMEI(8) + status(1) + speed(1) + CRC(2)
#         declared_packet_length = struct.calcsize('>8sBBH')
        
#     elif packet_type == PacketConfig.PACKET_TYPE_COMMAND:
#         # IMEI(8) + command(N) + CRC(2)
#         declared_packet_length = struct.calcsize('>8s') + len(cmd_str.encode('ascii')) + struct.calcsize('>H')
    
#     elif packet_type == PacketConfig.PACKET_TYPE_STATUS_RSP_0:
#         # MAC(6) + sensor_status(1) + charge_info(1) + rssi(1) + data_3(2) + data_4(2) + hw_ver(2) + fw_ver(2) + protect_on(1)
#         declared_packet_length = struct.calcsize('>6sBBBHHHHB')

#     elif packet_type == PacketConfig.PACKET_TYPE_COMMAND_RSP:
#         # MAC(6) + commmand_response(x) + CRC(2)
#         declared_packet_length = struct.calcsize('>6s') + len(cmd_str.encode('ascii')) + struct.calcsize('>H')

#     else:
#         raise NotImplementedError(
#             f"Unsupported packet_type: 0x{packet_type:02X}. "
#         )
    
#     logger.debug(f"Declared Packet length for type 0x{packet_type:02X}: {declared_packet_length} bytes")
    
#     return declared_packet_length


COMMAND_TYPE_MAP = {
    'CHARGEON': PacketConfig.PACKET_TYPE_STATUS,
    'CHARGEOFF': PacketConfig.PACKET_TYPE_STATUS_RSP_0,
}

def _get_command_type(cmd_str: str) -> int:
    """
    Determine packet type for given command.
    
    Args:
        cmd_str: Command string (case-insensitive)
    
    Returns:
        Packet type identifier (0x01 for status, 0x03 for command)
    """
    cmd_str = cmd_str.upper()
    
    # Default to command packet type for all commands except status updates
    packet_type = COMMAND_TYPE_MAP.get(
        cmd_str, 
        PacketConfig.PACKET_TYPE_COMMAND
    )
    
    logger.debug(f"Command '{cmd_str}' -> packet type 0x{packet_type:02X}")
    
    return packet_type

# Function for generating all command packets other than Chargeon
def generate_command_packet(cmd_str: str) -> bytes:
    """
    Generate binary command packet for device communication.
    
    Args:
        cmd_str: Command string (e.g., 'RELAYON', 'SRNON')
    
    Returns:
        Complete binary packet with headers, payload, CRC, and footers
    
    Raises:
        ValueError: if cmd_str == 'CHARGEON'
        ValueError: If packet validation fails or unsupported command
    """
    cmd_str = cmd_str.upper()

    if cmd_str=='CHARGEON':
        raise ValueError("use generate_healthon instaed of generate_command_packet for CHARGEON/HEALTHON packet")
    
    # packet_type = _get_command_type(cmd_str)
    packet_type = 0x03
    
    # Generate payload based on packet type
    payload = _generate_command_payload(cmd_str)
    
    # Assemble complete packet
    packet = _assemble_packet(packet_type, payload)
    
    # Validate packet integrity
    _validate_packet(packet)
    
    logger.debug(f"Generated packet for '{cmd_str}': {packet.hex().upper()}")
    
    return packet


def _generate_command_payload(cmd_str: str) -> bytes:
    """Generate command packet payload"""
    imei_bytes = bytes.fromhex(config.DEVICE_IMEI)
    cmd_bytes = cmd_str.encode('ascii')
    
    # Pack: IMEI(8) + COMMAND(N)
    payload = struct.pack(
        f'>8s{len(cmd_bytes)}s',
        imei_bytes,
        cmd_bytes
    )
    
    return payload


def _assemble_packet(packet_type: int, payload: bytes) -> bytes:
    """Assemble complete packet with headers and CRC"""
    # Calculate CRC on payload
    crc_value = crc.generate_crc(payload)
    crc_bytes = struct.pack('>H', crc_value)  # big-endian 16-bit
    
    # declared packet length = payload length + 2 bytes(crc)
    declared_packet_length = len(payload) + 2
    # Assemble: START + TYPE + PAYLOAD + CRC + STOP
    packet = (
        PacketConfig.START_BYTE +
        struct.pack('>B', packet_type) +
        struct.pack('>B', declared_packet_length) +
        payload +
        crc_bytes +
        PacketConfig.STOP_BYTE
    )
    
    return packet


def _validate_packet(packet: bytes) -> None:
    """Validate packet structure and length"""
    if len(packet) < (PacketConfig.OVERHEAD_BYTES_LENGTH):
        raise ValueError(
            f"Packet too short: {len(packet)} bytes "
            f"(minimum: {PacketConfig.OVERHEAD_BYTES_LENGTH})"
        )
    
    # Verify declared length matches actual length
    declared_len = packet[PacketConfig.PACKET_LENGTH_OFFSET]
    actual_payload_len = len(packet) - PacketConfig.OVERHEAD_BYTES_LENGTH
    
    if declared_len != actual_payload_len:
        raise ValueError(
            f"Length mismatch: declared={declared_len}, "
            f"actual={actual_payload_len}"
        )
    
    logger.debug(f"Packet validated: {len(packet)} bytes")


# @dataclass
# class HealthResponseData:
#     """Health response packet data structure"""
#     mac_address: bytes
#     sensor_status: int
#     charge_info: int
#     rssi: int
#     reserved1: int
#     reserved2: int
#     hw_version: int
#     fw_version: int
#     sensor_extra: int

# def generate_health_response_packet_body(
#     ag_state: ag_info.AG_CLASS,
#     rssi: int = -70,
#     hw_version: int = 0x0100,
#     fw_version: int = 0x0302
# ) -> bytes:
#     """
#     Generate health response packet body with current device state.
    
#     Args:
#         ag_state: Current AG state (mode, relay, siren, ignition)
#         rssi: Signal strength in dBm (default: -70)
#         hw_version: Hardware version as 16-bit int (default: 1.0)
#         fw_version: Firmware version as 16-bit int (default: 3.2)
    
#     Returns:
#         Packed binary response body
    
#     Packet Structure (20 bytes):
#         MAC(6) | SENSOR_STATUS(1) | CHARGE_INFO(1) | RSSI(1) | 
#         RESERVED(4) | HW_VER(2) | FW_VER(2) | SENSOR_EXTRA(1)
#     """
#     mac_bytes = bytes.fromhex(ag_info.AG.ag_mac)
    
#     # Build sensor status byte from AG state
#     sensor_status = _build_sensor_status(ag_state)
    
#     # Charge info (placeholder - could include charge_off_count)
#     charge_info = 0x00
    
#     # Convert RSSI to unsigned byte (0-255 range)
#     rssi_byte = max(0, min(255, rssi + 128))  # Convert dBm to 0-255
    
#     # Pack using struct for type safety
#     response_body = struct.pack(
#         '>6s B B B HH HH B',  # big-endian format
#         mac_bytes,           # 6 bytes MAC
#         sensor_status,       # 1 byte sensor status
#         charge_info,         # 1 byte charge info
#         rssi_byte,           # 1 byte RSSI
#         0,                   # 2 bytes reserved
#         0,                   # 2 bytes reserved
#         hw_version,          # 2 bytes HW version
#         fw_version,          # 2 bytes FW version
#         0                    # 1 byte sensor extra
#     )
    
#     logger.debug(f"Generated health response: {len(response_body)} bytes")
    
#     return response_body


# def _build_sensor_status(ag_state: ag_info.AG_CLASS) -> int:
#     """Build sensor status byte from AG state"""
#     class SensorStatusBits(IntFlag):
#         IGNITION = 1 << 0
#         SERVICE_MODE = 1 << 1
#         RELAY_ON = 1 << 2
#         SIREN_ON = 1 << 3
#         AUTO_MODE = 1 << 4
    
#     status = 0
    
#     if ag_state.ignition == ag_info.AG_STATE.ON:
#         status |= SensorStatusBits.IGNITION
#     if ag_state.mode == ag_info.AG_MODE.SERVICE:
#         status |= SensorStatusBits.SERVICE_MODE
#     if ag_state.relay == ag_info.AG_STATE.ON:
#         status |= SensorStatusBits.RELAY_ON
#     if ag_state.siren == ag_info.AG_STATE.ON:
#         status |= SensorStatusBits.SIREN_ON
#     if ag_state.mode == ag_info.AG_MODE.AUTO:
#         status |= SensorStatusBits.AUTO_MODE
    
#     return status


# def get_cmd_rsp_str(cmd_str: str, curr_mode: ag_info.AG_MODE) -> str:
#     response: str = str()

#     mode: int = 3
#     if curr_mode == ag_info.AG_MODE.AUTO:
#         mode = 1
#     elif curr_mode == ag_info.AG_MODE.MANUAL:
#         mode = 0
#     elif curr_mode == ag_info.AG_MODE.SERVICE:
#         mode = 2
#     else:
#         mode = 3

#     try:
#         response = cmd_list.DeviceCommands.get_response(cmd_str, mode)
#     except Exception as e:
#         raise ValueError(f"command {cmd_str} does not exist")

#     return response


# def generate_command_response_body(cmd_str: str, curr_mode: ag_info.AG_MODE) -> bytes:
#     response_packet: bytearray = bytearray()

#     target_device_mac = bytes.fromhex(ag_info.AG.ag_mac)
#     cmd_rsp_str: str = get_cmd_rsp_str(cmd_str, curr_mode)

#     response_packet += target_device_mac
#     response_packet += cmd_rsp_str.encode('ascii')

#     return bytes(response_packet)


# def generate_response_packet(cmd_str: str, curr_mode: ag_info.AG_MODE) -> bytes:
#     """
#     Response is generated based on cmd_str
#     """
#     response_packet = b''

#     if _get_command_type(cmd_str) == 0x01:
#         rsp_packet_type = 0x02
#     elif _get_command_type(cmd_str) == 0x03:
#         rsp_packet_type = 0x04
#     else:
#         raise ValueError("Unknown packet type")
    
#     response_packet_body: bytes = b''
#     if rsp_packet_type == 0x02:
#         # Generate Health response packet
#         response_packet_body = generate_helth_response_packet_body()
#     elif rsp_packet_type == 0x04:
#         # Generate command response packet body/info content
#         response_packet_body = generate_command_response_body(cmd_str, curr_mode)
#     else:
#         raise ValueError(f"Unsupported packet_type: {rsp_packet_type:#04x}")

#     packet_len = len(response_packet_body) + 2 # packet_len = len(Info_content) + error(2 bytes)
#     packet_len = packet_len.to_bytes(length=1, byteorder='big', signed=False)

#     crc_bytes = crc.generate_crc(bytes(bytearray(packet_len) + bytearray(response_packet_body)))
#     crc_bytes = crc_bytes.to_bytes(length=2, byteorder='big', signed=False)

#     response_packet += config.START_BYTE
#     response_packet += rsp_packet_type.to_bytes(length=1, byteorder='big', signed=False)
#     response_packet += packet_len
#     response_packet += response_packet_body
#     response_packet += crc_bytes
#     response_packet += config.STOP_BYTE

#     return response_packet


# class ResponseParser:
#     """Parser for AG device responses"""
    
#     # Response format: M<mode>R<relay>S<siren>I<ignition>P<voltage>SP<speed>U<uptime>V<fwVersion>...
#     RESPONSE_PATTERN = re.compile(
#         rb'M(\d)R(\d)S(\d)I(\d)P(\d)SP()*',
#         re.DOTALL
#     )
    
#     @staticmethod
#     def parse(response: bytes) -> ag_info.AG_CLASS:
#         """
#         Parse GETINFO response into AG object.
        
#         Args:
#             response: Raw response bytes from device
        
#         Returns:
#             AG object with parsed state
        
#         Raises:
#             ValueError: If response format is invalid
            
#         Response Format:
#             M<0-2>R<0-1>S<0-1>I<0-1>P<voltage>SP<speed>U<uptime>V<fw_ver>
            
#         Example:
#             b'...M1R0S0I1P12.5SP0U1234V3.02...'
#         """
#         if not response:
#             raise ValueError("Empty response received")
        
#         # Try regex parsing first (faster)
#         match = ResponseParser.RESPONSE_PATTERN.search(response)
#         if match:
#             mode_byte, relay_byte, siren_byte, ignition_byte = match.groups()
#             return ResponseParser._build_ag_state(
#                 mode_byte, relay_byte, siren_byte, ignition_byte
#             )
        
#         # Fallback to manual parsing
#         return ResponseParser._manual_parse(response)
    
#     @staticmethod
#     def _manual_parse(response: bytes) -> ag_info.AG_CLASS:
#         """Manual parsing fallback for non-standard responses"""
#         try:
#             # Find field markers
#             indices = ResponseParser._find_field_indices(response)
            
#             # Extract values
#             mode_byte = response[indices['mode']+1:indices['relay']]
#             relay_byte = response[indices['relay']+1:indices['siren']]
#             siren_byte = response[indices['siren']+1:indices['ignition']]
#             ignition_byte = response[indices['ignition']+1:indices['voltage']]
            
#             return ResponseParser._build_ag_state(
#                 mode_byte, relay_byte, siren_byte, ignition_byte
#             )
            
#         except (KeyError, IndexError) as e:
#             logger.error(f"Parse error: {e}, response: {response.hex()}")
#             raise ValueError(
#                 f"Invalid response format. "
#                 f"Expected M<digit>R<digit>S<digit>I<digit>..., "
#                 f"got: {response[:50]}"  # Show first 50 bytes
#             ) from e
    
#     @staticmethod
#     def _find_field_indices(response: bytes) -> dict:
#         """Find byte indices of response fields"""
#         fields = {
#             'mode': response.find(b'M'),
#             'relay': response.find(b'R'),
#             'siren': response.find(b'S'),
#             'ignition': response.find(b'I'),
#             'voltage': response.find(b'P'),
#             'speed': response.find(b'SP'),
#             'uptime': response.find(b'U'),
#             'fw_version': response.find(b'V'),
#         }
        
#         # Validate all required fields found
#         required = ['mode', 'relay', 'siren', 'ignition']
#         for field in required:
#             if fields[field] == -1:
#                 raise ValueError(f"Required field '{field}' not found in response")
        
#         return fields
    
#     @staticmethod
#     def _build_ag_state(
#         mode_byte: bytes,
#         relay_byte: bytes,
#         siren_byte: bytes,
#         ignition_byte: bytes
#     ) -> ag_info.AG_CLASS:
#         """Build AG object from parsed bytes"""
#         # Mapping tables
#         MODE_MAP = {
#             b'0': ag_info.AG_MODE.MANUAL,
#             b'1': ag_info.AG_MODE.AUTO,
#             b'2': ag_info.AG_MODE.SERVICE,
#         }
        
#         STATE_MAP = {
#             b'0': ag_info.AG_STATE.OFF,
#             b'1': ag_info.AG_STATE.ON,
#         }
        
#         # Parse mode
#         try:
#             mode = MODE_MAP[mode_byte]
#         except KeyError:
#             raise ValueError(
#                 f"Invalid mode byte: {mode_byte}. "
#                 f"Expected: {list(MODE_MAP.keys())}"
#             )
        
#         # Parse relay
#         try:
#             relay = STATE_MAP[relay_byte]
#         except KeyError:
#             raise ValueError(f"Invalid relay byte: {relay_byte}")
        
#         # Parse siren
#         try:
#             siren = STATE_MAP[siren_byte]
#         except KeyError:
#             raise ValueError(f"Invalid siren byte: {siren_byte}")
        
#         # Parse ignition
#         try:
#             ignition = STATE_MAP[ignition_byte]
#         except KeyError:
#             raise ValueError(f"Invalid ignition byte: {ignition_byte}")
        
#         ag_state = ag_info.AG_CLASS(mode, relay, siren, ignition)
        
#         logger.debug(
#             f"Parsed AG state: mode={mode}, relay={relay}, "
#             f"siren={siren}, ignition={ignition}"
#         )
        
#         return ag_state


# # Convenience function
# def parse_info_response(response: bytes) -> ag_info.AG_CLASS:
#     """Parse GETINFO response (convenience wrapper)"""
#     return ResponseParser.parse(response)


if __name__ == "__main__":
    """Unit tests for packet generator"""
    
    def test_status_generation():
        """Test status byte generation"""
        status = _generate_status(False, True, False, False)
        assert status == StatusBits.ACC_HIGH
        logger.info("Status generation test passed")
    
    def test_packet_roundtrip():
        """Test packet generation and parsing"""
        # Generate command
        cmd_packet = generate_command_packet("RELAYON")
        assert len(cmd_packet) > 0
        
        # Generate response
        rsp_packet = generate_response_packet("GETINFO", ag_info.AG_MODE.AUTO)
        assert len(rsp_packet) > 0
        
        logger.info("Packet roundtrip test passed")
    
    def test_parser():
        """Test response parser"""
        test_response = b'...M1R0S0I1P12.5...'
        ag_state = parse_info_response(test_response)
        assert ag_state.mode == ag_info.AG_MODE.AUTO
        logger.info("Parser test passed")
    
    # Run tests
    logging.basicConfig(level=logging.DEBUG)
    try:
        test_status_generation()
        test_packet_roundtrip()
        test_parser()
        logger.info("All tests passed!")
    except Exception as e:
        logger.error(f"Test failed: {e}")
        raise

    # test_packet_roundtrip()