import asyncio
from bleak import BleakClient, BleakScanner
from typing import Optional, List
import logging
logger = logging.getLogger(__name__)

import packet_generator


# BLE Service and Characteristic UUIDs
COMMAND_SERVICE_UUID = "0000ff00-0000-1000-8000-00805f9b34fb"  # 0x00FF
COMMAND_DATA_CHAR_UUID = "0000ff01-0000-1000-8000-00805f9b34fb"  # 0xFF01


class BLEManager:
    def __init__(self, mac_id: str) -> None:
        self.client: BleakClient = BleakClient(address_or_ble_device=mac_id, pair=False, timeout=60)

        """Hex string received as notification from the BLEClient"""
        # self.notify_buffer : bytes = b""
        self.device_address : str = mac_id # verfify mac_id befor assigning and format it if needed
        self.response_received = asyncio.Event()
        self.last_response: bytes = b'' # Data stream received through notification


    async def connect(self) -> bool:
        """Connect to the BLE device"""
        try:
            await self.client.connect()
            logger.info("Connected to %s", self.device_address)

            if self.client and self.client.is_connected:
                await self.client.start_notify(COMMAND_DATA_CHAR_UUID, self.notification_handler)
                logger.info("Notification enabled")
            return True
        
        except Exception as e:
            logger.info("Connection failed: %s", e)
            return False


    async def disconnect(self) -> None:
        """Disconnect from the BLE device"""
        if self.client and self.client.is_connected:
            await self.client.stop_notify(COMMAND_DATA_CHAR_UUID)
            await self.client.disconnect()
            logger.info("Disconnected")


    async def notification_handler(self, sender, data: bytearray):
        """Handle notification data."""
        self.last_response = bytes(data)
        self.response_received.set()
        logger.debug(f"\tResponse received: {len(self.last_response)} bytes")
        logger.debug(f"Response packet: {self.last_response}")
        logger.debug(f"Response packet: {self.last_response.hex().upper()}")


    async def send_command(self, cmd_packet: bytes ):
        """
        Send a command packet and wait for response
        """
        if not self.client or not self.client.is_connected:
            return None
        
        if not isinstance(cmd_packet, (bytes, bytearray, memoryview)):
            logger.error("cmd_packet must be bytes-like, got %s", type(cmd_packet).__name__)
            return None

        timeout: float = 5.0 # wait for timeout seconds

        self.response_received.clear()
        self.last_response = bytes()

        try:
            # clear last_response before sending command
            self.last_response = bytes()
            # Send command
            await self.client.write_gatt_char(char_specifier=COMMAND_DATA_CHAR_UUID,
                                              data=cmd_packet,
                                              response=True)
            logger.debug(f"\tSent: {len(cmd_packet)} bytes")
            logger.debug("\tPacket:%s", cmd_packet.hex().upper())

            # Wait for response
            try:
                await asyncio.wait_for(self.response_received.wait(), timeout=timeout)
                # logger.debug("received response: %s", self.last_response)
                return self.last_response
            except asyncio.TimeoutError:
                logger.info("\tTimeout waiting for response")
                return None
            
        except Exception as e:
            logger.info("\tSend failed:%s", e)
            return None


    def get_response(self) -> bytes:
        """Returns notification buffer"""
        if len(self.last_response) == 0:
            # wait till notification arrives
            pass
        
        return self.last_response


    async def scan_for_devices(self, timeout: float = 10.0) -> List[dict]:
        """Scan for BLE devices."""
        logger.info(f"Scanning for BLE devices (timeout: {timeout}s)...")
        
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
                # print(f"  Found: {device_name} ({device.address}) - RSSI: {rssi_str}")
        
        scanner = BleakScanner(detection_callback=detection_callback)
        await scanner.start()
        await asyncio.sleep(timeout)
        await scanner.stop()
        
        return devices



if __name__ == "__main__":

    logging.basicConfig(level=logging.INFO)

    CHARGEON: str = "7878010C0863492050167456020082EB0D0A"
    CHARGEOFF: str = "7878010C08634920501674560000B1580D0A"

    COMMAND = ["CHARGEOFF", "RELAYON", "RELAYOFF", "SRNON", "SRNOFF"]

    async def test_ble_manager(address: str):
        """ble_manager.py test"""
        ble_obj = BLEManager(address)

        await ble_obj.connect()

        await ble_obj.send_command(packet_generator.generate_healthon())
        await ble_obj.send_command(packet_generator.generate_command_packet("DEBUGDATA,0"))
        await ble_obj.send_command(packet_generator.generate_command_packet("RELAYOFF"))
        await ble_obj.send_command(packet_generator.generate_healthon())
        packet_generator.HealthResponse1Parser.parse(ble_obj.get_response())
        await ble_obj.send_command(packet_generator.generate_command_packet("RELAYON"))
        await ble_obj.send_command(packet_generator.generate_healthon())
        packet_generator.HealthResponse1Parser.parse(ble_obj.get_response())
        # await ble_obj.send_command(packet_generator.generate_command_packet("DEBUGDATA,1"))
        # await ble_obj.send_command(packet_generator.generate_healthon())
        # packet_generator.HealthResponse1Parser.parse(ble_obj.get_response())

        await ble_obj.disconnect()


    test_mac_id = "C8:04:8F:D9:85:BE"
    bleobj = BLEManager(test_mac_id)

    asyncio.run(test_ble_manager(test_mac_id))