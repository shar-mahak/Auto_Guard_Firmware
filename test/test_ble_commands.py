#!/usr/bin/env python3
"""
BLE Command Test Script for Auto-Guard Firmware
Tests all possible commands by connecting via BLE and validating responses.
"""

import asyncio
import sys
import re
from bleak import BleakClient, BleakScanner
from typing import Optional, List, Tuple
import struct
from datetime import datetime
import os

# PDF generation - try to import reportlab, fallback to basic text if not available
try:
    from reportlab.lib.pagesizes import letter, A4
    from reportlab.lib import colors
    from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
    from reportlab.lib.units import inch
    from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, PageBreak
    from reportlab.lib.enums import TA_CENTER, TA_LEFT
    REPORTLAB_AVAILABLE = True
except ImportError:
    REPORTLAB_AVAILABLE = False
    print("Warning: reportlab not available. PDF reports will not be generated.")
    print("Install with: pip install reportlab")

# BLE Service and Characteristic UUIDs
COMMAND_SERVICE_UUID = "0000ff00-0000-1000-8000-00805f9b34fb"  # 0x00FF
COMMAND_DATA_CHAR_UUID = "0000ff01-0000-1000-8000-00805f9b34fb"  # 0xFF01

# Protocol Constants
PACKET_HEADER = bytes([0x78, 0x78])
PACKET_STOP = bytes([0x0D, 0x0A])
PACKET_TYPE_GW_HEALTH = 0x01
PACKET_TYPE_COMMAND = 0x03
PACKET_TYPE_GW_HEALTH_RESPONSE = 0x02
PACKET_TYPE_COMMAND_RESPONSE = 0x04

# CRC-16 Modbus lookup table
CRC16_MODBUS_TABLE = [
    0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301, 0x03C0, 0x0280, 0xC241,
    0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1, 0xC481, 0x0440,
    0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81, 0x0E40,
    0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
    0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40,
    0x1E00, 0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41,
    0x1400, 0xD4C1, 0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641,
    0xD201, 0x12C0, 0x1380, 0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040,
    0xF001, 0x30C0, 0x3180, 0xF141, 0x3300, 0xF3C1, 0xF281, 0x3240,
    0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501, 0x35C0, 0x3480, 0xF441,
    0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0, 0x3E80, 0xFE41,
    0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881, 0x3840,
    0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41,
    0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40,
    0xE401, 0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640,
    0x2200, 0xE2C1, 0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041,
    0xA001, 0x60C0, 0x6180, 0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240,
    0x6600, 0xA6C1, 0xA781, 0x6740, 0xA501, 0x65C0, 0x6480, 0xA441,
    0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01, 0x6FC0, 0x6E80, 0xAE41,
    0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1, 0xA881, 0x6840,
    0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80, 0xBA41,
    0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
    0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640,
    0x7200, 0xB2C1, 0xB381, 0x7340, 0xB101, 0x71C0, 0x7080, 0xB041,
    0x5000, 0x90C1, 0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241,
    0x9601, 0x56C0, 0x5780, 0x9741, 0x5500, 0x95C1, 0x9481, 0x5440,
    0x9C01, 0x5CC0, 0x5D80, 0x9D41, 0x5F00, 0x9FC1, 0x9E81, 0x5E40,
    0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901, 0x59C0, 0x5880, 0x9841,
    0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1, 0x8A81, 0x4A40,
    0x4E00, 0x8EC1, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80, 0x8C41,
    0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641,
    0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040
]


def crc16_modbus(data: bytes) -> int:
    """Calculate CRC-16 Modbus for given data."""
    crc = 0xFFFF
    for byte in data:
        table_index = (crc ^ byte) & 0xFF
        crc = (crc >> 8) ^ CRC16_MODBUS_TABLE[table_index]
    return crc


def swap_uint16_endian(value: int) -> int:
    """Swap bytes of a 16-bit value (little-endian to big-endian or vice versa)."""
    return ((value & 0xFF) << 8) | ((value >> 8) & 0xFF)


def build_command_packet(command: str, imei: bytes = bytes([0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56])) -> bytes:
    """
    Build a command packet.
    
    Args:
        command: Command string (e.g., "RELAYON", "CHARGEON", etc.)
        imei: Gateway device IMEI (8 bytes)
    
    Returns:
        Complete packet bytes
    """
    # Convert command to bytes
    cmd_bytes = command.encode('ascii')
    cmd_len = len(cmd_bytes)
    
    # Payload = IMEI(8) + Command(N) + CRC(2)
    payload_len = 8 + cmd_len + 2
    
    # Build packet: Header(2) + Type(1) + PayloadLen(1) + Payload
    packet = bytearray()
    packet.extend(PACKET_HEADER)
    packet.append(PACKET_TYPE_COMMAND)
    packet.append(payload_len)
    packet.extend(imei)
    packet.extend(cmd_bytes)
    
    # Calculate CRC over: Type(1) + PayloadLen(1) + IMEI(8) + Command(N)
    crc_data = packet[2:]  # From packet type to end of command
    crc = crc16_modbus(crc_data)
    crc_swapped = swap_uint16_endian(crc)
    
    # Add CRC (low byte first, high byte second after swap)
    packet.append((crc_swapped >> 8) & 0xFF)
    packet.append(crc_swapped & 0xFF)
    
    # Add stop bytes
    packet.extend(PACKET_STOP)
    
    return bytes(packet)


def build_health_packet(imei: bytes = bytes([0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56]),
                       status: int = 0x05, speed: int = 0x00) -> bytes:
    """
    Build a GW Health packet.
    
    Args:
        imei: IMEI (8 bytes)
        status: Status byte (bit 2=Tamper, bit 1=Charge, bit 0=ACC)
        speed: Speed in km/h (1 byte)
    
    Returns:
        Complete packet bytes
    """
    # Payload = IMEI(8) + Status(1) + Speed(1) + CRC(2) = 12 bytes
    payload_len = 12
    
    # Build packet
    packet = bytearray()
    packet.extend(PACKET_HEADER)
    packet.append(PACKET_TYPE_GW_HEALTH)
    packet.append(payload_len)
    packet.extend(imei)
    packet.append(status)
    packet.append(speed)
    
    # Calculate CRC
    crc_data = packet[2:]  # From packet type to end of speed
    crc = crc16_modbus(crc_data)
    crc_swapped = swap_uint16_endian(crc)
    
    # Add CRC
    packet.append((crc_swapped >> 8) & 0xFF)
    packet.append(crc_swapped & 0xFF)
    
    # Add stop bytes
    packet.extend(PACKET_STOP)
    
    return bytes(packet)


def validate_response_packet(packet: bytes, expected_type: int) -> Tuple[bool, str, Optional[bytes]]:
    """
    Validate a response packet.
    
    Args:
        packet: Response packet bytes
        expected_type: Expected packet type (0x02 for health, 0x04 for command)
    
    Returns:
        Tuple of (is_valid, message, response_content)
    """
    if len(packet) < 6:
        return False, f"Packet too short: {len(packet)} bytes", None
    
    # Check header
    if packet[0:2] != PACKET_HEADER:
        return False, f"Invalid header: {packet[0:2].hex()}", None
    
    # Check packet type
    packet_type = packet[2]
    if packet_type != expected_type:
        return False, f"Invalid packet type: 0x{packet_type:02X} (expected 0x{expected_type:02X})", None
    
    # Get payload length
    payload_len = packet[3]
    
    # Extract content (skip header, type, length)
    content_end = 4 + payload_len - 2  # Exclude CRC
    if len(packet) < content_end + 2:
        return False, f"Packet incomplete: need {content_end + 2} bytes, got {len(packet)}", None
    
    content = packet[4:content_end]
    
    # Verify CRC
    crc_data = packet[2:content_end]  # From type to end of content
    expected_crc = crc16_modbus(crc_data)
    expected_crc_swapped = swap_uint16_endian(expected_crc)
    
    received_crc = (packet[content_end] << 8) | packet[content_end + 1]
    
    if received_crc != expected_crc_swapped:
        return False, f"CRC mismatch: expected 0x{expected_crc_swapped:04X}, got 0x{received_crc:04X}", content
    
    # Check stop bytes
    if packet[content_end + 2:content_end + 4] != PACKET_STOP:
        return False, f"Invalid stop bytes: {packet[content_end + 2:content_end + 4].hex()}", content
    
    return True, "OK", content


# Command definitions with expected responses
COMMANDS = [
    {"name": "GW_HEALTH", "type": "health", "command": None, "args": {}},
    {"name": "CHARGEON", "type": "command", "command": "CHARGEON", "expected_response": "CHARGE_ON!!"},
    {"name": "CHARGEOFF", "type": "command", "command": "CHARGEOFF", "expected_response": "CHARGE_OFF!"},
    {"name": "RELAYON", "type": "command", "command": "RELAYON", "expected_response": ["IGN OFF OK", "CNA:RELAYON"]},
    {"name": "RELAYOFF", "type": "command", "command": "RELAYOFF", "expected_response": "IGN ON OK"},
    {"name": "SRNON", "type": "command", "command": "SRNON", "expected_response": ["SRN ON OK", "CNA:MAIN_ON"]},
    {"name": "SRNOFF", "type": "command", "command": "SRNOFF", "expected_response": "SRN OFF OK"},
    {"name": "MAINTENANCEON", "type": "command", "command": "MAINTENANCEON", "expected_response": "MODE_SERVICE SET"},
    {"name": "MAINTENANCEOFF", "type": "command", "command": "MAINTENANCEOFF", "expected_response": "MODE_MANUAL SET"},
    {"name": "PROTECTON", "type": "command", "command": "PROTECTON", "expected_response": "MODE_AUTOMATIC SET"},
    {"name": "PROTECTOFF", "type": "command", "command": "PROTECTOFF", "expected_response": "MODE_MANUAL SET"},
    {"name": "SETMODEMANUAL", "type": "command", "command": "SETMODEMANUAL", "expected_response": "MODE_MANUAL SET"},
    {"name": "SETMODEAUTOMATIC", "type": "command", "command": "SETMODEAUTOMATIC", "expected_response": "MODE_AUTOMATIC SET"},
    {"name": "SETMODESERVICE", "type": "command", "command": "SETMODESERVICE", "expected_response": "MODE_SERVICE SET"},
    {"name": "SETMAC", "type": "command", "command": "SETMAC,123456789ABC", "expected_response": ["MAC OK", "MAC ERR"]},
    {"name": "GETMAC", "type": "command", "command": "GETMAC", "expected_response": None},  # Binary response
    {"name": "SETBLEPASSKEY", "type": "command", "command": "SETBLEPASSKEY,123456", "expected_response": ["BLE CONFIG OK", "BLE CONFIG ERR"]},
    {"name": "SETBLESEC_ENABLE", "type": "command", "command": "SETBLESEC,1", "expected_response": ["BLE CONFIG OK", "BLE CONFIG ERR"]},
    {"name": "SETBLESEC_DISABLE", "type": "command", "command": "SETBLESEC,0", "expected_response": ["BLE CONFIG OK", "BLE CONFIG ERR"]},
    {"name": "SETRELAY3X_ENABLE", "type": "command", "command": "SETRELAY3X,1", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
    {"name": "SETRELAY3X_DISABLE", "type": "command", "command": "SETRELAY3X,0", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
    {"name": "SETRELAYBLE_ENABLE", "type": "command", "command": "SETRELAYBLE,1", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
    {"name": "SETRELAYBLE_DISABLE", "type": "command", "command": "SETRELAYBLE,0", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
    {"name": "SETRELAYSIM_ENABLE", "type": "command", "command": "SETRELAYSIM,1", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
    {"name": "SETRELAYSIM_DISABLE", "type": "command", "command": "SETRELAYSIM,0", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
    # System commands (tested at the end, after all other commands)
    {"name": "GETINFO", "type": "command", "command": "GETINFO", "expected_response": None},  # Custom validation for status string
    {"name": "FACTORYRESET", "type": "command", "command": "FACTORYRESET", "expected_response": "FACTORY RESET OK"},
]


class BLETestClient:
    """BLE client for testing commands."""
    
    def __init__(self, device_address: str):
        self.device_address = device_address
        self.client: Optional[BleakClient] = None
        self.response_received = asyncio.Event()
        self.last_response: Optional[bytes] = None
        self.disconnected = asyncio.Event()
        self.connection_lost = False
    
    async def connect(self) -> bool:
        """Connect to the BLE device."""
        try:
            self.client = BleakClient(self.device_address)
            await self.client.connect()
            print(f"✓ Connected to {self.device_address}")
            
            # Set disconnection callback (if supported by this version of bleak)
            try:
                self.client.set_disconnected_callback(self.disconnection_handler)
            except AttributeError:
                # Some versions of bleak may not support this
                pass
            self.connection_lost = False
            self.disconnected.clear()
            
            # Enable notifications
            await self.client.start_notify(COMMAND_DATA_CHAR_UUID, self.notification_handler)
            print("✓ Notifications enabled")
            
            return True
        except Exception as e:
            print(f"✗ Connection failed: {e}")
            return False
    
    def disconnection_handler(self, client, future):
        """Handle BLE disconnection."""
        self.connection_lost = True
        self.disconnected.set()
        print(f"  → Device disconnected")
    
    async def disconnect(self):
        """Disconnect from the BLE device."""
        if self.client:
            try:
                if self.client.is_connected:
                    await self.client.stop_notify(COMMAND_DATA_CHAR_UUID)
                    await self.client.disconnect()
                    print("✓ Disconnected")
            except Exception as e:
                # Ignore errors if already disconnected
                pass
    
    def notification_handler(self, sender, data: bytearray):
        """Handle notification data."""
        self.last_response = bytes(data)
        self.response_received.set()
        print(f"  → Response received: {len(data)} bytes")
    
    async def send_command(self, packet: bytes, timeout: float = 5.0) -> Optional[bytes]:
        """Send a command packet and wait for response."""
        if not self.client or not self.client.is_connected:
            return None
        
        self.response_received.clear()
        self.last_response = None
        
        try:
            # Send command
            await self.client.write_gatt_char(COMMAND_DATA_CHAR_UUID, packet)
            print(f"  ← Sent: {len(packet)} bytes")
            print(f"     Packet: {packet.hex().upper()}")
            
            # Wait for response
            try:
                await asyncio.wait_for(self.response_received.wait(), timeout=timeout)
                return self.last_response
            except asyncio.TimeoutError:
                print(f"  ✗ Timeout waiting for response")
                return None
        except Exception as e:
            print(f"  ✗ Send failed: {e}")
            return None
    
    async def test_command(self, cmd_def: dict) -> Tuple[bool, str, Optional[bytes], Optional[bytes]]:
        """Test a single command.
        
        Returns:
            Tuple of (success, message, command_packet, response_packet)
        """
        print(f"\n{'='*60}")
        print(f"Testing: {cmd_def['name']}")
        print(f"{'='*60}")
        
        # Special handling for FACTORYRESET command
        if cmd_def['name'] == 'FACTORYRESET':
            success, message = await self.test_factory_reset(cmd_def)
            # For factory reset, we don't get a response packet
            packet = build_command_packet(cmd_def['command'])
            return success, message, packet, None
        
        # Build packet
        if cmd_def['type'] == 'health':
            packet = build_health_packet()
            expected_type = PACKET_TYPE_GW_HEALTH_RESPONSE
        else:
            packet = build_command_packet(cmd_def['command'])
            expected_type = PACKET_TYPE_COMMAND_RESPONSE
        
        # Send and receive
        response = await self.send_command(packet)
        
        if response is None:
            return False, "No response received", packet, None
        
        # Validate response
        is_valid, message, content = validate_response_packet(response, expected_type)
        
        if not is_valid:
            return False, message, packet, response
        
        # Check expected response string (for command responses)
        if cmd_def['type'] == 'command' and cmd_def.get('expected_response'):
            if content and len(content) >= 6:
                # Extract response string (skip device MAC at start)
                response_str = content[6:].decode('ascii', errors='ignore').rstrip('\x00')
                
                expected = cmd_def['expected_response']
                if isinstance(expected, list):
                    if response_str not in expected:
                        return False, f"Unexpected response: '{response_str}' (expected one of {expected})", packet, response
                else:
                    if response_str != expected:
                        return False, f"Unexpected response: '{response_str}' (expected '{expected}')", packet, response
                
                print(f"  ✓ Response validated: '{response_str}'")
            else:
                return False, "Response content too short or invalid", packet, response
        elif cmd_def['name'] == 'GETMAC':
            if content and len(content) >= 6:
                mac_bytes = content[6:12]  # Skip device MAC, get stored MAC
                print(f"  ✓ MAC retrieved: {mac_bytes.hex(':').upper()}")
            else:
                return False, "Invalid MAC response", packet, response
        elif cmd_def['name'] == 'GETINFO':
            if content and len(content) >= 6:
                # Extract status string (skip device MAC at start)
                status_str = content[6:].decode('ascii', errors='ignore').rstrip('\x00')
                print(f"  ✓ Status info received: '{status_str}'")
                # Validate format: should contain mode, relay, siren, etc.
                if 'M' in status_str and 'R' in status_str and 'S' in status_str:
                    print(f"     Format: M=mode, R=relay, S=siren, I=ignition, P=voltage, SP=speed, U=uptime")
                else:
                    return False, f"Invalid status format: '{status_str}'", packet, response
            else:
                return False, "Invalid status response", packet, response
        elif cmd_def['type'] == 'health':
            print(f"  ✓ Health response received: {len(content)} bytes")
            if content and len(content) >= 6:
                device_mac = content[0:6]
                print(f"     Device MAC: {device_mac.hex(':').upper()}")
        
        return True, message, packet, response
    
    async def test_factory_reset(self, cmd_def: dict) -> Tuple[bool, str]:
        """Special handler for FACTORYRESET command - expects disconnection."""
        print("  ⚠ Factory reset command - device will disconnect")
        print("  Waiting for disconnection (this indicates success)...")
        
        # Build packet
        packet = build_command_packet(cmd_def['command'])
        
        # Clear disconnection event
        self.disconnected.clear()
        self.connection_lost = False
        
        try:
            # Send command
            if not self.client or not self.client.is_connected:
                return False, "Not connected to device"
            
            await self.client.write_gatt_char(COMMAND_DATA_CHAR_UUID, packet)
            print(f"  ← Sent: {len(packet)} bytes")
            print(f"     Packet: {packet.hex().upper()}")
            
            # Wait for disconnection (device will disconnect after factory reset)
            try:
                # Wait up to 10 seconds for disconnection
                # Poll connection status as fallback in case callback doesn't fire
                disconnected = False
                for _ in range(100):  # Check 100 times over 10 seconds
                    if self.disconnected.is_set() or not (self.client and self.client.is_connected):
                        disconnected = True
                        break
                    await asyncio.sleep(0.1)
                
                if disconnected:
                    print("  ✓ Device disconnected (factory reset successful)")
                else:
                    # Check one more time
                    if not (self.client and self.client.is_connected):
                        print("  ✓ Device disconnected (factory reset successful)")
                    else:
                        raise asyncio.TimeoutError("Device did not disconnect")
                
                # Wait a few seconds for device to complete factory reset
                print("  Waiting 5 seconds for device to complete factory reset...")
                await asyncio.sleep(5)
                
                # Try to reconnect - create new client instance
                print("  Attempting to reconnect...")
                try:
                    await self.disconnect()
                except:
                    pass  # Ignore disconnect errors
                await asyncio.sleep(2)  # Brief delay before reconnecting
                
                # Create a new client instance for clean reconnection
                self.client = None
                reconnect_success = await self.connect()
                if reconnect_success:
                    print("  ✓ Reconnected successfully after factory reset")
                    return True, "Factory reset completed - device disconnected and reconnected"
                else:
                    print("  ⚠ Factory reset completed but reconnection failed")
                    return True, "Factory reset completed (disconnection confirmed, reconnection failed)"
                    
            except asyncio.TimeoutError:
                # If no disconnection after 10 seconds, check if still connected
                if self.client and self.client.is_connected:
                    return False, "Factory reset failed - device did not disconnect"
                else:
                    # Connection was lost (disconnected outside our event)
                    print("  ✓ Device disconnected (factory reset successful)")
                    await asyncio.sleep(5)
                    try:
                        await self.disconnect()
                    except:
                        pass
                    await asyncio.sleep(2)
                    self.client = None
                    reconnect_success = await self.connect()
                    if reconnect_success:
                        return True, "Factory reset completed - device disconnected and reconnected"
                    else:
                        return True, "Factory reset completed (disconnection confirmed, reconnection failed)"
        except Exception as e:
            print(f"  ✗ Factory reset test failed: {e}")
            # Check if disconnection happened
            if self.connection_lost or (self.client and not self.client.is_connected):
                print("  ✓ Device disconnected (factory reset may have succeeded)")
                await asyncio.sleep(5)
                try:
                    await self.disconnect()
                except:
                    pass
                await asyncio.sleep(2)
                self.client = None
                reconnect_success = await self.connect()
                if reconnect_success:
                    return True, "Factory reset completed - device disconnected and reconnected"
            return False, f"Factory reset test error: {e}"


async def scan_for_devices(name_prefix: str = "WEWARE_AG3.0", timeout: float = 10.0) -> List[dict]:
    """Scan for BLE devices, filtering by name prefix."""
    print(f"\nScanning for devices starting with '{name_prefix}' (timeout: {timeout}s)...")
    
    devices = []
    discovered_devices = set()
    
    def detection_callback(device, advertisement_data):
        if device.address not in discovered_devices:
            discovered_devices.add(device.address)
            # Try to get RSSI from advertisement data
            rssi = None
            if hasattr(device, 'rssi'):
                rssi = device.rssi
            elif advertisement_data and hasattr(advertisement_data, 'rssi'):
                rssi = advertisement_data.rssi
            
            # Try to get device name from multiple sources
            device_name = "Unknown"
            if device.name:
                device_name = device.name
            elif advertisement_data:
                if hasattr(advertisement_data, 'local_name') and advertisement_data.local_name:
                    device_name = advertisement_data.local_name
                elif hasattr(advertisement_data, 'manufacturer_data'):
                    device_name = f"Device_{device.address.replace(':', '')[:6]}"
            
            # Filter: Only include devices whose name starts with the prefix (case-insensitive)
            if name_prefix and device_name.upper().startswith(name_prefix.upper()):
                device_info = {
                    "address": device.address,
                    "name": device_name,
                    "rssi": rssi
                }
                devices.append(device_info)
                
                rssi_str = f"{rssi} dBm" if rssi is not None else "N/A"
                print(f"  [{len(devices)}] {device_name} ({device.address}) - RSSI: {rssi_str}")
    
    scanner = BleakScanner(detection_callback=detection_callback)
    await scanner.start()
    await asyncio.sleep(timeout)
    await scanner.stop()
    
    return devices


def get_user_input(prompt: str, default: str = None) -> str:
    """Get user input with optional default value."""
    if default:
        full_prompt = f"{prompt} [{default}]: "
    else:
        full_prompt = f"{prompt}: "
    user_input = input(full_prompt).strip()
    return user_input if user_input else default if default else ""


def print_separator(char: str = "=", length: int = 60):
    """Print a separator line."""
    print(char * length)


def show_device_list(devices: List[dict]):
    """Display list of found devices."""
    print_separator()
    print("Found Devices:")
    print_separator("-")
    if not devices:
        print("  No devices found")
        return
    
    for idx, device in enumerate(devices, 1):
        rssi_str = f"{device['rssi']} dBm" if device['rssi'] is not None else "N/A"
        print(f"  [{idx}] {device['name']}")
        print(f"      Address: {device['address']}")
        print(f"      RSSI: {rssi_str}")
        print()


def show_command_list():
    """Display list of available commands."""
    print_separator()
    print("Available Commands:")
    print_separator("-")
    for idx, cmd in enumerate(COMMANDS, 1):
        cmd_type = cmd.get('type', 'command')
        cmd_name = cmd['name']
        cmd_str = cmd.get('command', 'N/A')
        print(f"  [{idx:2d}] {cmd_name:20s} ({cmd_type:7s}) - {cmd_str}")
    print()


async def run_auto_test(client: BLETestClient, collect_results: bool = False) -> List[dict]:
    """Run automatic test mode - execute all commands."""
    print_separator()
    print("AUTO TEST MODE - Running all commands...")
    print_separator()
    
    results = []
    system_commands = []
    
    # Separate system commands
    regular_commands = [cmd for cmd in COMMANDS if cmd['name'] not in ['GETINFO', 'FACTORYRESET']]
    system_commands = [cmd for cmd in COMMANDS if cmd['name'] in ['GETINFO', 'FACTORYRESET']]
    
    # Test regular commands
    for cmd_def in regular_commands:
        print(f"\n[{regular_commands.index(cmd_def) + 1}/{len(regular_commands)}] Testing: {cmd_def['name']}")
        success, message, cmd_packet, resp_packet = await client.test_command(cmd_def)
        results.append({
            "command": cmd_def['name'],
            "success": success,
            "message": message,
            "command_packet": cmd_packet,
            "response_packet": resp_packet
        })
        await asyncio.sleep(0.5)
    
    # Test system commands
    if system_commands:
        print(f"\n{'='*60}")
        print("Testing System Commands")
        print(f"{'='*60}")
        for cmd_def in system_commands:
            print(f"\nTesting: {cmd_def['name']}")
            success, message, cmd_packet, resp_packet = await client.test_command(cmd_def)
            results.append({
                "command": cmd_def['name'],
                "success": success,
                "message": message,
                "command_packet": cmd_packet,
                "response_packet": resp_packet
            })
            await asyncio.sleep(0.5)
            
            if cmd_def['name'] == 'FACTORYRESET':
                print("\n  ⚠ Warning: Factory reset completed - device configuration reset to defaults")
    
    # Print summary
    print_separator()
    print("Test Summary")
    print_separator("-")
    passed = sum(1 for r in results if r['success'])
    total = len(results)
    
    for result in results:
        status = "✓ PASS" if result['success'] else "✗ FAIL"
        print(f"  {status} - {result['command']}: {result['message']}")
    
    print(f"\n  Total: {passed}/{total} passed")
    print_separator()
    
    return results


async def run_manual_test(client: BLETestClient):
    """Run manual test mode - user selects commands interactively."""
    print_separator()
    print("MANUAL TEST MODE")
    print_separator()
    
    while True:
        show_command_list()
        print("  [0] Exit manual mode")
        print()
        
        try:
            choice = input("Select command number (0 to exit): ").strip()
            
            if choice == "0":
                print("\nExiting manual mode...")
                break
            
            cmd_index = int(choice) - 1
            if 0 <= cmd_index < len(COMMANDS):
                cmd_def = COMMANDS[cmd_index]
                print_separator()
                print(f"Sending command: {cmd_def['name']}")
                print_separator("-")
                
                # Special handling for FACTORYRESET
                if cmd_def['name'] == 'FACTORYRESET':
                    success, message = await client.test_factory_reset(cmd_def)
                    if success:
                        print(f"  ✓ {message}")
                    else:
                        print(f"  ✗ {message}")
                else:
                    # Send command
                    if cmd_def['type'] == 'health':
                        packet = build_health_packet()
                        expected_type = PACKET_TYPE_GW_HEALTH_RESPONSE
                    else:
                        packet = build_command_packet(cmd_def['command'])
                        expected_type = PACKET_TYPE_COMMAND_RESPONSE
                    
                    print(f"  Command: {cmd_def.get('command', 'GW_HEALTH')}")
                    print(f"  Packet (hex): {packet.hex().upper()}")
                    print()
                    
                    response = await client.send_command(packet)
                    
                    if response:
                        print(f"  Response received: {len(response)} bytes")
                        print(f"  Response (hex): {response.hex().upper()}")
                        print()
                        
                        # Validate response
                        is_valid, message, content = validate_response_packet(response, expected_type)
                        if is_valid:
                            print(f"  ✓ Packet valid: {message}")
                            if content:
                                if cmd_def['name'] == 'GETMAC' and len(content) >= 6:
                                    mac_bytes = content[6:12]
                                    print(f"  MAC: {mac_bytes.hex(':').upper()}")
                                elif cmd_def['name'] == 'GETINFO' and len(content) >= 6:
                                    status_str = content[6:].decode('ascii', errors='ignore').rstrip('\x00')
                                    print(f"  Status: {status_str}")
                                elif cmd_def['type'] == 'command' and len(content) >= 6:
                                    response_str = content[6:].decode('ascii', errors='ignore').rstrip('\x00')
                                    print(f"  Response: {response_str}")
                                elif cmd_def['type'] == 'health' and len(content) >= 6:
                                    device_mac = content[0:6]
                                    print(f"  Device MAC: {device_mac.hex(':').upper()}")
                                    print(f"  Health data: {len(content)} bytes")
                        else:
                            print(f"  ✗ Packet invalid: {message}")
                    else:
                        print("  ✗ No response received")
                
                print_separator()
                input("Press Enter to continue...")
                print()
            else:
                print(f"  ✗ Invalid selection. Please choose 0-{len(COMMANDS)}")
        except ValueError:
            print("  ✗ Invalid input. Please enter a number.")
        except KeyboardInterrupt:
            print("\n\nExiting manual mode...")
            break


def get_version_info() -> Tuple[str, str]:
    """Read firmware and hardware version from version.h file.
    
    Returns:
        Tuple of (firmware_version, hardware_version)
    """
    fw_version = "NA"
    hw_version = "NA"
    
    # Try to find version.h file
    version_file_path = os.path.join(os.path.dirname(os.path.dirname(__file__)), "firmware", "version.h")
    
    if os.path.exists(version_file_path):
        try:
            with open(version_file_path, 'r', encoding='utf-8') as f:
                content = f.read()
                
                # Extract FIRMWARE_VERSION_STRING
                fw_match = re.search(r'#define\s+FIRMWARE_VERSION_STRING\s+"([^"]+)"', content)
                if fw_match:
                    fw_version = fw_match.group(1)
                
                # Extract HARDWARE_VERSION_STRING
                hw_match = re.search(r'#define\s+HARDWARE_VERSION_STRING\s+"([^"]+)"', content)
                if hw_match:
                    hw_version = hw_match.group(1)
        except Exception as e:
            # If file exists but can't be read, keep default "NA"
            pass
    
    return fw_version, hw_version


def generate_pdf_report(results: List[dict], device_info: dict, output_path: str):
    """Generate a PDF report from test results."""
    if not REPORTLAB_AVAILABLE:
        print("✗ Cannot generate PDF: reportlab library not available")
        print("  Install with: pip install reportlab")
        return False
    
    try:
        # Create PDF document
        doc = SimpleDocTemplate(output_path, pagesize=A4)
        story = []
        styles = getSampleStyleSheet()
        
        # Custom styles
        title_style = ParagraphStyle(
            'CustomTitle',
            parent=styles['Heading1'],
            fontSize=24,
            textColor=colors.HexColor('#1a1a1a'),
            spaceAfter=30,
            alignment=TA_CENTER
        )
        
        heading_style = ParagraphStyle(
            'CustomHeading',
            parent=styles['Heading2'],
            fontSize=16,
            textColor=colors.HexColor('#2c3e50'),
            spaceAfter=12,
            spaceBefore=12
        )
        
        # Title
        story.append(Paragraph("Auto-Guard Firmware BLE Test Report", title_style))
        story.append(Spacer(1, 0.2*inch))
        
        # Test Information
        story.append(Paragraph("Test Information", heading_style))
        
        # Get version information
        fw_version, hw_version = get_version_info()
        
        test_time = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        info_data = [
            ['Test Date/Time:', test_time],
            ['Device Name:', device_info.get('name', 'N/A')],
            ['Device Address:', device_info.get('address', 'N/A')],
            ['RSSI:', f"{device_info.get('rssi', 'N/A')} dBm" if device_info.get('rssi') is not None else 'N/A'],
            ['Firmware Version:', fw_version],
            ['Hardware Version:', hw_version],
        ]
        
        info_table = Table(info_data, colWidths=[2*inch, 4*inch])
        info_table.setStyle(TableStyle([
            ('BACKGROUND', (0, 0), (0, -1), colors.HexColor('#ecf0f1')),
            ('TEXTCOLOR', (0, 0), (-1, -1), colors.black),
            ('ALIGN', (0, 0), (-1, -1), 'LEFT'),
            ('FONTNAME', (0, 0), (0, -1), 'Helvetica-Bold'),
            ('FONTNAME', (1, 0), (1, -1), 'Helvetica'),
            ('FONTSIZE', (0, 0), (-1, -1), 10),
            ('BOTTOMPADDING', (0, 0), (-1, -1), 8),
            ('TOPPADDING', (0, 0), (-1, -1), 8),
            ('GRID', (0, 0), (-1, -1), 1, colors.grey),
        ]))
        story.append(info_table)
        story.append(Spacer(1, 0.3*inch))
        
        # Test Summary
        story.append(Paragraph("Test Summary", heading_style))
        
        passed = sum(1 for r in results if r['success'])
        total = len(results)
        failed = total - passed
        pass_rate = (passed / total * 100) if total > 0 else 0
        
        summary_data = [
            ['Total Tests:', str(total)],
            ['Passed:', str(passed)],
            ['Failed:', str(failed)],
            ['Pass Rate:', f"{pass_rate:.1f}%"],
        ]
        
        summary_table = Table(summary_data, colWidths=[2*inch, 4*inch])
        summary_table.setStyle(TableStyle([
            ('BACKGROUND', (0, 0), (0, -1), colors.HexColor('#ecf0f1')),
            ('TEXTCOLOR', (0, 0), (-1, -1), colors.black),
            ('ALIGN', (0, 0), (-1, -1), 'LEFT'),
            ('FONTNAME', (0, 0), (0, -1), 'Helvetica-Bold'),
            ('FONTNAME', (1, 0), (1, -1), 'Helvetica'),
            ('FONTSIZE', (0, 0), (-1, -1), 10),
            ('BOTTOMPADDING', (0, 0), (-1, -1), 8),
            ('TOPPADDING', (0, 0), (-1, -1), 8),
            ('GRID', (0, 0), (-1, -1), 1, colors.grey),
        ]))
        story.append(summary_table)
        story.append(Spacer(1, 0.3*inch))
        
        # Detailed Results
        story.append(Paragraph("Detailed Test Results", heading_style))
        
        # Prepare table data
        table_data = [['#', 'Command', 'Status', 'Message']]
        
        for idx, result in enumerate(results, 1):
            status = "PASS" if result['success'] else "FAIL"
            message = result['message'][:60] + "..." if len(result['message']) > 60 else result['message']
            
            table_data.append([
                str(idx),
                result['command'],
                status,
                message
            ])
        
        # Create table with adjusted column widths
        results_table = Table(table_data, colWidths=[0.5*inch, 2*inch, 1*inch, 3.5*inch])
        
        # Build table style with conditional formatting
        table_style = [
            # Header row
            ('BACKGROUND', (0, 0), (-1, 0), colors.HexColor('#34495e')),
            ('TEXTCOLOR', (0, 0), (-1, 0), colors.whitesmoke),
            ('ALIGN', (0, 0), (-1, -1), 'LEFT'),
            ('FONTNAME', (0, 0), (-1, 0), 'Helvetica-Bold'),
            ('FONTSIZE', (0, 0), (-1, 0), 10),
            ('BOTTOMPADDING', (0, 0), (-1, 0), 12),
            ('TOPPADDING', (0, 0), (-1, 0), 12),
            
            # Data rows
            ('FONTNAME', (0, 1), (-1, -1), 'Helvetica'),
            ('FONTSIZE', (0, 1), (-1, -1), 9),
            ('BOTTOMPADDING', (0, 1), (-1, -1), 6),
            ('TOPPADDING', (0, 1), (-1, -1), 6),
            ('GRID', (0, 0), (-1, -1), 1, colors.grey),
            ('ROWBACKGROUNDS', (0, 1), (-1, -1), [colors.white, colors.HexColor('#f8f9fa')]),
        ]
        
        # Add status column coloring for each row
        for i in range(1, len(table_data)):
            if results[i-1]['success']:
                table_style.append(('BACKGROUND', (2, i), (2, i), colors.HexColor('#d4edda')))
            else:
                table_style.append(('BACKGROUND', (2, i), (2, i), colors.HexColor('#f8d7da')))
        
        results_table.setStyle(TableStyle(table_style))
        
        story.append(results_table)
        story.append(Spacer(1, 0.3*inch))
        
        # Add detailed command/response section for each test
        story.append(Paragraph("Command/Response Details", heading_style))
        
        for idx, result in enumerate(results, 1):
            # Command name as subheading
            cmd_name_style = ParagraphStyle(
                'CommandName',
                parent=styles['Heading3'],
                fontSize=12,
                textColor=colors.HexColor('#2c3e50'),
                spaceAfter=6,
                spaceBefore=10
            )
            story.append(Paragraph(f"{idx}. {result['command']}", cmd_name_style))
            
            # Command packet details
            cmd_packet = result.get('command_packet')
            if cmd_packet:
                cmd_hex = cmd_packet.hex().upper()
                # Format hex with spaces for readability (every 2 chars)
                cmd_hex_formatted = ' '.join(cmd_hex[i:i+2] for i in range(0, len(cmd_hex), 2))
                story.append(Paragraph(f"<b>Command Sent:</b> {cmd_hex_formatted}", styles['Normal']))
                story.append(Paragraph(f"<b>Length:</b> {len(cmd_packet)} bytes", styles['Normal']))
            else:
                story.append(Paragraph("<b>Command Sent:</b> N/A", styles['Normal']))
            
            story.append(Spacer(1, 0.1*inch))
            
            # Response packet details
            resp_packet = result.get('response_packet')
            if resp_packet:
                resp_hex = resp_packet.hex().upper()
                # Format hex with spaces for readability (every 2 chars)
                resp_hex_formatted = ' '.join(resp_hex[i:i+2] for i in range(0, len(resp_hex), 2))
                story.append(Paragraph(f"<b>Response Received:</b> {resp_hex_formatted}", styles['Normal']))
                story.append(Paragraph(f"<b>Length:</b> {len(resp_packet)} bytes", styles['Normal']))
            else:
                story.append(Paragraph("<b>Response Received:</b> N/A", styles['Normal']))
            
            story.append(Spacer(1, 0.1*inch))
            
            # Status and message
            status_text = "✓ PASS" if result['success'] else "✗ FAIL"
            status_color = colors.green if result['success'] else colors.red
            status_style = ParagraphStyle(
                'Status',
                parent=styles['Normal'],
                textColor=status_color,
                fontSize=10
            )
            story.append(Paragraph(f"<b>Status:</b> {status_text}", status_style))
            story.append(Paragraph(f"<b>Message:</b> {result['message']}", styles['Normal']))
            
            story.append(Spacer(1, 0.2*inch))
        
        # Footer
        story.append(Spacer(1, 0.2*inch))
        footer_text = f"Report generated on {test_time} by Auto-Guard Firmware Test Script"
        story.append(Paragraph(footer_text, styles['Normal']))
        
        # Build PDF
        doc.build(story)
        return True
        
    except Exception as e:
        print(f"✗ Error generating PDF: {e}")
        import traceback
        traceback.print_exc()
        return False


async def run_report_test(client: BLETestClient, device_info: dict):
    """Run automatic tests and generate PDF report."""
    print_separator()
    print("REPORT MODE - Running tests and generating PDF report...")
    print_separator()
    
    # Run auto tests and collect results
    results = await run_auto_test(client, collect_results=True)
    
    # Get the script's directory (test folder)
    script_dir = os.path.dirname(os.path.abspath(__file__))
    report_dir = os.path.join(script_dir, "report")
    
    # Create report directory if it doesn't exist
    os.makedirs(report_dir, exist_ok=True)
    
    # Generate unique report filename
    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    device_name_clean = device_info.get('name', 'device').replace(' ', '_').replace(':', '-')
    report_filename = f"test_report_{device_name_clean}_{timestamp}.pdf"
    report_path = os.path.join(report_dir, report_filename)
    
    print_separator()
    print("Generating PDF Report...")
    print_separator()
    
    if generate_pdf_report(results, device_info, report_path):
        print(f"✓ PDF report generated successfully!")
        print(f"  Report saved to: {report_path}")
        print(f"  File: {report_filename}")
    else:
        print("✗ Failed to generate PDF report")
    
    print_separator()


async def main():
    """Main interactive test function."""
    print_separator()
    print("Auto-Guard Firmware BLE Command Test Script")
    print_separator()
    
    try:
        # Step 1: Get device name prefix from user
        print("\nStep 1: Device Name Filter")
        name_prefix = get_user_input("Enter device name prefix to scan for", "WEWARE_AG3.0")
        if not name_prefix:
            print("✗ Device name prefix is required")
            return
        
        # Step 2: Scan for devices
        print(f"\nStep 2: Scanning for devices...")
        devices = await scan_for_devices(name_prefix, timeout=10.0)
        
        if not devices:
            print(f"\n✗ No devices found starting with '{name_prefix}'")
            print("  Make sure the device is powered on and advertising")
            return
        
        # Step 3: Show device list and get selection
        print_separator()
        show_device_list(devices)
        
        while True:
            try:
                choice = input(f"Select device number (1-{len(devices)}): ").strip()
                device_index = int(choice) - 1
                if 0 <= device_index < len(devices):
                    selected_device = devices[device_index]
                    break
                else:
                    print(f"✗ Invalid selection. Please choose 1-{len(devices)}")
            except ValueError:
                print("✗ Invalid input. Please enter a number.")
        
        print(f"\n✓ Selected device: {selected_device['name']} ({selected_device['address']})")
        
        # Step 4: Connect to device
        print_separator()
        print("Step 3: Connecting to device...")
        client = BLETestClient(selected_device['address'])
        
        if not await client.connect():
            print("✗ Failed to connect to device")
            return
        
        print("✓ Connected successfully")
        
        # Step 5: Test mode loop - allows user to switch between modes
        while True:
            print_separator()
            print("Select Test Mode")
            print_separator("-")
            print("  [1] Auto   - Run all commands automatically")
            print("  [2] Manual - Select and send commands interactively")
            print("  [3] Report - Run all tests and generate PDF report")
            print("  [0] Exit   - Disconnect and exit")
            print()
            
            try:
                mode_choice = input("Select mode (0, 1, 2, or 3): ").strip()
                
                if mode_choice == "0":
                    print("\nExiting...")
                    break
                elif mode_choice == "1":
                    await run_auto_test(client)
                    # Automatically return to mode selection after auto test
                    print()
                elif mode_choice == "2":
                    await run_manual_test(client)
                    # Automatically return to mode selection after manual mode exits
                    print()
                elif mode_choice == "3":
                    await run_report_test(client, selected_device)
                    # Automatically return to mode selection after report generation
                    print()
                else:
                    print("✗ Invalid selection. Please choose 0, 1, 2, or 3.")
            except KeyboardInterrupt:
                print("\n\nExiting...")
                break
        
    except KeyboardInterrupt:
        print("\n\n✗ Test interrupted by user")
    except Exception as e:
        print(f"\n✗ Error: {e}")
        import traceback
        traceback.print_exc()
    finally:
        if 'client' in locals():
            await client.disconnect()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n\nExiting...")

