"""
Description:
Module for Generation Command and also its right resposne using ASCII command string

This module contains only two import functions, rest all are supporting functions
1. generate_command_packet()
2. generate_response_packet()
"""

import logging
# Logger configuration
logging.basicConfig(level=logging.NOTSET, format='%(asctime)s - %(name)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)

import random
random.seed(a=None, version=2)

import crc
import uuid
import ag_info
import cmd_list


START_BYTE = bytes([0x78, 0x78])
STOP_BYTE = bytes([0x0D, 0x0A])

DEVICE_IMEI = "1122334455667788"
DEVICE_MAC = "" # forward declaration for DEVICE_MAC

mac_num = uuid.getnode()  # returns MAC as 48-bit integer
DEVICE_MAC = ':'.join(format((mac_num >> i) & 0xFF, '02X') for i in range(40, -1, -8))


def generate_status(random_on: bool = True, acc_high: bool = True, charge_on: bool = True, Tamper: bool = False) -> int:
    """
    bit0: acc_high: True | acc_low: False
    bit1: charge_on: True | False
    bit2: Tamper: False (Normal) | True (Triggered)
    """
    acc_bit = 0
    charge_on_bit = 1
    Tamper_bit = 2

    status = 0

    if random_on == True:
        acc_high = bool(random.randrange(99) % 2)
        charge_on = bool(random.randrange(99) % 2)
        Tamper = bool(random.randrange(99) % 2)

    status = status | (acc_high << acc_bit) | (charge_on << charge_on_bit) | (Tamper << Tamper_bit)
    logger.debug("status: %x", status)

    return status


def generate_speed(random_on: bool = False, speed: int = 5) -> int:
    if random_on:
        return random.randrange(80)

    return speed


def get_packet_len(cmd_str: str, packet_type: int) -> int:
    """
    cmd_str : command e.g., CHARGEON, RELAYON, RELAYOFF ...
    """
    packet_len = 0
    if packet_type == 0x01:
        # 2 + 1 + 1 + 8 + 1 + 1 + 2 + 2
        packet_len = 18
    
    elif packet_type == 0x03:
        # 2 + 1 + 1 + 8 + len(command) + 2 + 2
        packet_len = 16 + len(cmd_str)

    else:
        raise NotImplementedError()
    
    return packet_len


def get_command_type(cmd_str: str) -> int:
    if cmd_str == "CHARGEON":
        packet_type = 0x01 # "01" -> status packet
    else:
        packet_type = 0x03 # "03" -> command packet
    
    return packet_type


def generate_command_packet(cmd_str: str) -> bytes:
    """
    """
    cmd_str = cmd_str.upper()
    packet_type: int = get_command_type(cmd_str)
    declared_packet_len: int = get_packet_len(cmd_str, packet_type) - 6 # substracting 6 = START_BITS(2 bytes) + PACKET_TYPE(1 byte) + PACKET_LEN(1 byte) + STOP_BITS(2 bytes)

    payload = bytearray()

    if packet_type == 0x01:
        # Generate health on packet
        status: int = generate_status(random_on=False)
        speed: int = generate_speed(random_on=False, speed=5)
        payload += declared_packet_len.to_bytes(length=1, byteorder="big", signed=False)
        payload += bytes.fromhex(DEVICE_IMEI)
        payload += status.to_bytes(length=1, byteorder="big", signed=False)
        payload += speed.to_bytes(length=1, byteorder="big", signed=False)

    elif packet_type == 0x03:
        # Generate command packet
        # mac = DEVICE_MAC.split(':')
        # mac = ''.join(mac)

        # "gx" is added to cmd_str here so that it can occupy the extra bytes taken by IMEI
        # command = "gx" + cmd_str
        # command = cmd_str
        payload += declared_packet_len.to_bytes(length=1, byteorder="big", signed=False)
        payload += bytes.fromhex(DEVICE_IMEI)
        payload += cmd_str.encode('ascii')

    else:
        raise ValueError(f"Unsupported packet_type: {packet_type:#04x}")

    crc_bytes = crc.generate_crc(payload)
    crc_bytes = crc_bytes.to_bytes(length=2, byteorder="big", signed=False)
    logger.debug("crc bytes: %s", crc_bytes)
    # Assemble final packet
    command_packet = bytearray()
    command_packet += START_BYTE
    command_packet += packet_type.to_bytes(length=1, byteorder="big", signed=False)
    command_packet += payload
    command_packet += crc_bytes
    command_packet += STOP_BYTE

    logger.debug("command packet: %s", command_packet.hex())

    if len(command_packet) - 6 != command_packet[3]: # PACKET_LENGTH_OFFSET = 3
        raise ValueError("Invalid length command packet")

    return command_packet


def generate_helth_response_packet_body() -> bytes:
    response_packet = bytearray()

    target_device_mac = bytes.fromhex(ag_info.AG_OBJ.ag_mac)

    response_packet += bytearray(target_device_mac) # 6 bytes space for MAC
    response_packet += bytearray(1) # sensor status: IGN, SERVICE_ON, RELAY, SIRON etc.
    response_packet += bytearray(1) # Charge sense + charge off count
    response_packet += bytearray(1) # RSSI value
    response_packet += bytearray(2) # 
    response_packet += bytearray(2) #
    response_packet += bytearray(2) # hw version 2 bytes
    response_packet += bytearray(2) # fw version 2 bytes
    response_packet += bytearray(1) # 1 byte sensor

    return bytes(response_packet)


def get_cmd_rsp_str(cmd_str: str, curr_mode: ag_info.AG_MODE) -> str:
    response: str = str()

    mode: int = 3
    if curr_mode == ag_info.AG_MODE.AUTO:
        mode = 1
    elif curr_mode == ag_info.AG_MODE.MANUAL:
        mode = 0
    elif curr_mode == ag_info.AG_MODE.SERVICE:
        mode = 2
    else:
        mode = 3

    try:
        response = cmd_list.command_response_list[cmd_str][mode]
    except Exception as e:
        raise ValueError(f"command {cmd_str} does not exist")

    return response


def generate_command_response_body(cmd_str: str, curr_mode: ag_info.AG_MODE) -> bytes:
    response_packet: bytearray = bytearray()

    target_device_mac = bytes.fromhex(ag_info.AG_OBJ.ag_mac)
    cmd_rsp_str: str = get_cmd_rsp_str(cmd_str, curr_mode)

    response_packet += target_device_mac
    response_packet += cmd_rsp_str.encode('ascii')

    return bytes(response_packet)


def generate_response_packet(cmd_str: str, curr_mode: ag_info.AG_MODE) -> bytes:
    """
    Response is generated based on cmd_str
    """
    response_packet = b''

    if get_command_type(cmd_str) == 0x01:
        rsp_packet_type = 0x02
    elif get_command_type(cmd_str) == 0x03:
        rsp_packet_type = 0x04
    else:
        raise ValueError("Unknown packet type")
    
    response_packet_body: bytes = b''
    if rsp_packet_type == 0x02:
        # Generate Health response packet
        response_packet_body = generate_helth_response_packet_body()
    elif rsp_packet_type == 0x04:
        # Generate command response packet body/info content
        response_packet_body = generate_command_response_body(cmd_str, curr_mode)
    else:
        raise ValueError(f"Unsupported packet_type: {rsp_packet_type:#04x}")

    packet_len = len(response_packet_body) + 2 # packet_len = len(Info_content) + error(2 bytes)
    packet_len = packet_len.to_bytes(length=1, byteorder='big', signed=False)

    crc_bytes = crc.generate_crc(bytes(bytearray(packet_len) + bytearray(response_packet_body)))
    crc_bytes = crc_bytes.to_bytes(length=2, byteorder='big', signed=False)

    response_packet += START_BYTE
    response_packet += rsp_packet_type.to_bytes(length=1, byteorder='big', signed=False)
    response_packet += packet_len
    response_packet += response_packet_body
    response_packet += crc_bytes
    response_packet += STOP_BYTE

    return response_packet


def parse_info_response(rsp: bytes) -> ag_info.AG:
    """Parses the response received after GETINFO command"""

    """
    NOTE: Add debug info on the firmware end such as Auto triggering mode reason, etc...
    """
    mode_index = rsp.find('M'.encode('ascii'))
    relay_status_index = rsp.find('R'.encode('ascii'))
    siron_status_index = rsp.find('S'.encode('ascii'))
    ignition_index = rsp.find('I'.encode('ascii'))
    voltage_index = rsp.find('P'.encode('ascii'))
    speed_index = rsp.find('SP'.encode('ascii'))
    uptime_index = rsp.find('U'.encode('ascii'))
    fw_ver_index = rsp.find('V'.encode('ascii'))
    stop_bits = rsp.find(bytes.fromhex('0D0A'))

    mode = rsp[mode_index+1:relay_status_index]
    relay_status = rsp[relay_status_index+1: siron_status_index]
    siron_status = rsp[siron_status_index+1: ignition_index]
    ignition_status = rsp[ignition_index+1: voltage_index]

    if mode == b'0':
        mode = ag_info.AG_MODE.MANUAL
    elif mode == b'1':
        mode = ag_info.AG_MODE.AUTO
    elif mode == b'2':
        mode = ag_info.AG_MODE.SERVICE
    else:
        print(rsp)
        raise ValueError("Invalid byte in mode: byte:", mode)
    
    if relay_status == b'0':
        relay = ag_info.AG_STATE.OFF
    elif relay_status == b'1':
        relay = ag_info.AG_STATE.ON
    else:
        raise ValueError("Invalid byte in relay_status")
    
    if siron_status == b'0':
        siren = ag_info.AG_STATE.OFF
    elif siron_status == b'1':
        siren = ag_info.AG_STATE.ON
    else:
        raise ValueError("Invalid byte in siron_status")
    
    if ignition_status == b'0':
        ignition = ag_info.AG_STATE.OFF
    elif ignition_status == b'1':
        ignition = ag_info.AG_STATE.ON
    else:
        raise ValueError("Invalid byte in ignition")

    agTemp = ag_info.AG(mode, relay, siren, ignition)
    return agTemp


if __name__ == "__main__":
    # def test_packet_generator():
    #     print(f"DEVICE_MAC:{DEVICE_MAC}\n")

    #     for command in command_list:
    #         command_packet = generate_command_packet(command)
    #         print(f"command:{command} packet:{command_packet}")
    #         for mode in range(3):
    #             response_packet = generate_response_packet(command, mode)
    #             print(f"\tmode:{mode} response:{response_list[cmd_lib[mode][command_list.index(command)]]} rspPacket:{response_packet}")


    command_packet = generate_command_packet("CHARGEOFF")
    resonse_packet = generate_response_packet("RELAYON", ag_info.AG_MODE.AUTO)
    print("response packet: %s", resonse_packet.hex().upper())