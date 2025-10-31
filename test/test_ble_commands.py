#!/usr/bin/env python3
"""
BLE Command Test Script for Auto-Guard Firmware
Tests all possible commands by connecting via BLE and validating responses.
"""

import asyncio
import sys
from bleak import BleakClient, BleakScanner
from typing import Optional, List, Tuple
import struct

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


def build_command_packet(command: str, mac_address: bytes = bytes([0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF])) -> bytes:
    """
    Build a command packet.
    
    Args:
        command: Command string (e.g., "RELAYON", "CHARGEON", etc.)
        mac_address: Connected device MAC address (6 bytes)
    
    Returns:
        Complete packet bytes
    """
    # Convert command to bytes
    cmd_bytes = command.encode('ascii')
    cmd_len = len(cmd_bytes)
    
    # Payload = MAC(6) + Command(N) + CRC(2)
    payload_len = 6 + cmd_len + 2
    
    # Build packet: Header(2) + Type(1) + PayloadLen(1) + Payload
    packet = bytearray()
    packet.extend(PACKET_HEADER)
    packet.append(PACKET_TYPE_COMMAND)
    packet.append(payload_len)
    packet.extend(mac_address)
    packet.extend(cmd_bytes)
    
    # Calculate CRC over: Type(1) + PayloadLen(1) + MAC(6) + Command(N)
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
    {"name": "SETBLESEC", "type": "command", "command": "SETBLESEC,1", "expected_response": ["BLE CONFIG OK", "BLE CONFIG ERR"]},
    {"name": "SETRELAY3X", "type": "command", "command": "SETRELAY3X,1", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
    {"name": "SETRELAYBLE", "type": "command", "command": "SETRELAYBLE,1", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
    {"name": "SETRELAYSIM", "type": "command", "command": "SETRELAYSIM,1", "expected_response": ["AUTO RELAY OK", "AUTO RELAY ERR"]},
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
    
    async def connect(self) -> bool:
        """Connect to the BLE device."""
        try:
            self.client = BleakClient(self.device_address)
            await self.client.connect()
            print(f"✓ Connected to {self.device_address}")
            
            # Enable notifications
            await self.client.start_notify(COMMAND_DATA_CHAR_UUID, self.notification_handler)
            print("✓ Notifications enabled")
            
            return True
        except Exception as e:
            print(f"✗ Connection failed: {e}")
            return False
    
    async def disconnect(self):
        """Disconnect from the BLE device."""
        if self.client and self.client.is_connected:
            await self.client.stop_notify(COMMAND_DATA_CHAR_UUID)
            await self.client.disconnect()
            print("✓ Disconnected")
    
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
    
    async def test_command(self, cmd_def: dict) -> Tuple[bool, str]:
        """Test a single command."""
        print(f"\n{'='*60}")
        print(f"Testing: {cmd_def['name']}")
        print(f"{'='*60}")
        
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
            return False, "No response received"
        
        # Validate response
        is_valid, message, content = validate_response_packet(response, expected_type)
        
        if not is_valid:
            return False, message
        
        # Check expected response string (for command responses)
        if cmd_def['type'] == 'command' and cmd_def.get('expected_response'):
            if content and len(content) >= 6:
                # Extract response string (skip device MAC at start)
                response_str = content[6:].decode('ascii', errors='ignore').rstrip('\x00')
                
                expected = cmd_def['expected_response']
                if isinstance(expected, list):
                    if response_str not in expected:
                        return False, f"Unexpected response: '{response_str}' (expected one of {expected})"
                else:
                    if response_str != expected:
                        return False, f"Unexpected response: '{response_str}' (expected '{expected}')"
                
                print(f"  ✓ Response validated: '{response_str}'")
            else:
                return False, "Response content too short or invalid"
        elif cmd_def['name'] == 'GETMAC':
            if content and len(content) >= 6:
                mac_bytes = content[6:12]  # Skip device MAC, get stored MAC
                print(f"  ✓ MAC retrieved: {mac_bytes.hex(':').upper()}")
            else:
                return False, "Invalid MAC response"
        elif cmd_def['name'] == 'GETINFO':
            if content and len(content) >= 6:
                # Extract status string (skip device MAC at start)
                status_str = content[6:].decode('ascii', errors='ignore').rstrip('\x00')
                print(f"  ✓ Status info received: '{status_str}'")
                # Validate format: should contain mode, relay, siren, etc.
                if 'M' in status_str and 'R' in status_str and 'S' in status_str:
                    print(f"     Format: M=mode, R=relay, S=siren, I=ignition, P=voltage, SP=speed, U=uptime")
                else:
                    return False, f"Invalid status format: '{status_str}'"
            else:
                return False, "Invalid status response"
        elif cmd_def['type'] == 'health':
            print(f"  ✓ Health response received: {len(content)} bytes")
            if content and len(content) >= 6:
                device_mac = content[0:6]
                print(f"     Device MAC: {device_mac.hex(':').upper()}")
        
        return True, message


async def scan_for_devices(timeout: float = 10.0) -> List[dict]:
    """Scan for BLE devices."""
    print(f"Scanning for BLE devices (timeout: {timeout}s)...")
    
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
            
            device_info = {
                "address": device.address,
                "name": device_name,
                "rssi": rssi
            }
            devices.append(device_info)
            
            rssi_str = f"{rssi} dBm" if rssi is not None else "N/A"
            print(f"  Found: {device_name} ({device.address}) - RSSI: {rssi_str}")
    
    scanner = BleakScanner(detection_callback=detection_callback)
    await scanner.start()
    await asyncio.sleep(timeout)
    await scanner.stop()
    
    return devices


async def main():
    """Main test function."""
    print("Auto-Guard Firmware BLE Command Test Script")
    print("=" * 60)
    
    # Parse arguments
    if len(sys.argv) < 2:
        print("Usage: python test_ble_commands.py <device_address>")
        print("\nTo find devices, run: python test_ble_commands.py scan")
        sys.exit(1)
    
    if sys.argv[1].lower() == "scan":
        devices = await scan_for_devices()
        if devices:
            print(f"\nFound {len(devices)} device(s)")
            print("\nUsage example:")
            print(f"  python test_ble_commands.py {devices[0]['address']}")
        else:
            print("\nNo devices found")
        return
    
    device_address = sys.argv[1]
    
    # Create test client
    client = BLETestClient(device_address)
    
    try:
        # Connect
        if not await client.connect():
            print("Failed to connect")
            return
        
        # Test all commands (except system commands which are tested at the end)
        results = []
        system_commands = []
        
        for cmd_def in COMMANDS:
            # Separate system commands to test at the end
            if cmd_def['name'] in ['GETINFO', 'FACTORYRESET']:
                system_commands.append(cmd_def)
                continue
            
            success, message = await client.test_command(cmd_def)
            results.append({
                "command": cmd_def['name'],
                "success": success,
                "message": message
            })
            
            # Small delay between commands
            await asyncio.sleep(0.5)
        
        # Test system commands at the end (after all other commands are validated)
        if system_commands:
            print(f"\n{'='*60}")
            print("Testing System Commands (after validating all other commands)")
            print(f"{'='*60}")
            
            for cmd_def in system_commands:
                success, message = await client.test_command(cmd_def)
                results.append({
                    "command": cmd_def['name'],
                    "success": success,
                    "message": message
                })
                
                # Small delay between commands
                await asyncio.sleep(0.5)
                
                # Note: After FACTORYRESET, device state is reset to defaults
                if cmd_def['name'] == 'FACTORYRESET':
                    print("\n  ⚠ Warning: Factory reset completed - all device configuration has been reset to defaults")
        
        # Print summary
        print(f"\n{'='*60}")
        print("Test Summary")
        print(f"{'='*60}")
        
        passed = sum(1 for r in results if r['success'])
        total = len(results)
        
        for result in results:
            status = "✓ PASS" if result['success'] else "✗ FAIL"
            print(f"{status} - {result['command']}: {result['message']}")
        
        print(f"\nTotal: {passed}/{total} passed")
        
    except KeyboardInterrupt:
        print("\n\nTest interrupted by user")
    except Exception as e:
        print(f"\n✗ Error: {e}")
        import traceback
        traceback.print_exc()
    finally:
        await client.disconnect()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n\nExiting...")

