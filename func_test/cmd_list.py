import logging
from typing import List

logger = logging.getLogger(__name__)


class DeviceCommands:
    """
    Simple dictionary-based command-response mapping.
    Fast, readable, and easy to maintain for embedded testing.
    """
    
    # Mode indices
    MANUAL = 0
    AUTOMATIC = 1
    SERVICE = 2
    UNDEFINED = 3
    
    # Command-Response mapping
    # Structure: {command: [MANUAL_response, AUTO_response, SERVICE_response, UNDEFINED_response]}
    COMMAND_MAP = {
        # Device Control Commands
        "CHARGEON": {
            "responses": ["CHARGE_ON!!", "CHARGE_ON!!", "CNA:MAIN_ON", "UNDEFINED"],
            "type": "control",
            "description": "Enable charging detection",
            "valueAsParameter": False,
        },
        "CHARGEOFF": {
            "responses": ["CHARGE_OFF!", "CHARGE_OFF!", "CNA:MAIN_ON", "UNDEFINED"],
            "type": "control",
            "description": "Disable charging detection",
            "valueAsParameter": False,
        },
        "RELAYON": {
            "responses": ["IGN OFF OK", "IGN OFF OK", "CNA:MAIN_ON", "CNA:RELAYON"],
            "type": "control",
            "description": "Turn relay ON",
            "valueAsParameter": False,
        },
        "RELAYOFF": {
            "responses": ["IGN OFF OK", "IGN OFF OK", "CNA:MAIN_ON", "CNA:BATTOFF"],
            "type": "control",
            "description": "Turn relay OFF",
            "valueAsParameter": False,
        },
        "SRNON": {
            "responses": ["SRN ON OK", "SRN ON OK", "CNA:MAIN_ON", "CNA:MAIN_ON"],
            "type": "control",
            "description": "Turn siren ON",
            "valueAsParameter": False,
        },
        "SRNOFF": {
            "responses": ["SRN OFF OK", "SRN OFF OK", "CNA:MAIN_ON", "CNA:MAIN_ON"],
            "type": "control",
            "description": "Turn siren OFF",
            "valueAsParameter": False,
        },
        
        # Legacy Mode Change Commands
        "MAINTENANCEON": {
            "responses": ["BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK"],
            "type": "mode_change_legacy",
            "description": "Enter maintenance mode (legacy)",
            "valueAsParameter": False,
        },
        "MAINTENANCEOFF": {
            "responses": ["MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET"],
            "type": "mode_change_legacy",
            "description": "Exit maintenance mode (legacy)",
            "valueAsParameter": False,
        },
        "PROTECTON": {
            "responses": ["MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET"],
            "type": "mode_change_legacy",
            "description": "Enable protection (legacy)",
            "valueAsParameter": False,
        },
        "PROTECTOFF": {
            "responses": ["MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET"],
            "type": "mode_change_legacy",
            "description": "Disable protection (legacy)",
            "valueAsParameter": False,
        },
        
        # New Mode Change Commands
        "SETMODEMANUAL": {
            "responses": ["MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET"],
            "type": "mode_change_new",
            "description": "Set device to MANUAL mode",
            "valueAsParameter": False,
        },
        "SETMODEAUTOMATIC": {
            "responses": ["MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET"],
            "type": "mode_change_new",
            "description": "Set device to AUTOMATIC mode",
            "valueAsParameter": False,
        },
        "SETMODESERVICE": {
            "responses": ["BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK"],
            "type": "mode_change_new",
            "description": "Set device to SERVICE mode",
            "valueAsParameter": False,
        },
        
        # MAC Address Commands
        "SETMAC": {
            "responses": ["MAC OK", "MAC OK", "MAC OK", "MAC OK"],
            "type": "mac",
            "description": "Set device MAC address",
            "valueAsParameter": False,
        },
        "GETMAC": {
            "responses": ["MAC OK", "MAC OK", "MAC OK", "MAC OK"],
            "type": "mac",
            "description": "Get device MAC address",
            "valueAsParameter": False,
        },
        
        # BLE Security Commands
        "SETBLEPASSKEY": {
            "responses": ["BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK"],
            "type": "ble_security",
            "description": "Set BLE passkey",
            "valueAsParameter": False,
        },
        "SETBLESEC": {
            "responses": ["BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK"],
            "type": "ble_security",
            "description": "Configure BLE security",
            "valueAsParameter": False,
        },
        
        # Auto Relay Configuration
        "SETRELAY3X": {
            "responses": ["AUTO RELAY OK", "AUTO RELAY OK", "AUTO RELAY OK", "AUTO RELAY OK"],
            "type": "auto_relay",
            "description": "Configure 3x CHARGEOFF relay trigger",
            "valueAsParameter": True,
        },
        "SETRELAYBLE": {
            "responses": ["AUTO RELAY OK", "AUTO RELAY OK", "AUTO RELAY OK", "AUTO RELAY OK"],
            "type": "auto_relay",
            "description": "Configure BLE disconnect relay trigger",
            "valueAsParameter": True,
        },
        "SETRELAYSIM": {
            "responses": ["AUTO RELAY OK", "AUTO RELAY OK", "AUTO RELAY OK", "AUTO RELAY OK"],
            "type": "auto_relay",
            "description": "Configure SIM removal relay trigger",
            "valueAsParameter": True,
        },
        
        # Info Commands
        "GETINFO": {
            "responses": ["CONFIG OK", "CONFIG OK", "CONFIG OK", "CONFIG OK"],
            "type": "info",
            "description": "Get device information",
            "valueAsParameter": False,
        },

        "DEBUGDATA": {
            "responses": ["CONFIG OK", "CONFIG OK", "CONFIG OK", "CONFIG OK"],
            "type": "info",
            "description": "Adds extra data to chargeon response packet for debug",
            "valueAsParameter": True,
        },

        "SMP": {
            "responses": ["CONFIG OK", "CONFIG OK", "CONFIG OK", "CONFIG OK"],
            "type": "system",
            "description": "Enable or disable the SMP GATT service",
            "valueAsParameter": True,
        }
    }
    
    @classmethod
    def get_response(cls, command: str, mode: int) -> str:
        """
        Get response for command in given mode.
        
        Args:
            command: Command string (case-insensitive)
            mode: Mode index (0=MANUAL, 1=AUTOMATIC, 2=SERVICE, 3=UNDEFINED)
            
        Returns:
            Response string
            
        Raises:
            KeyError: If command not found
            IndexError: If mode index invalid
        """
        cmd = command.upper()
        
        if cmd not in cls.COMMAND_MAP:
            raise KeyError(
                f"Unknown command: '{command}'. "
                f"Available: {list(cls.COMMAND_MAP.keys())}"
            )
        
        responses = cls.COMMAND_MAP[cmd]["responses"]
        
        if not 0 <= mode <= 3:
            raise IndexError(f"Invalid mode index: {mode}. Must be 0-3")
        
        response = responses[mode]
        logger.debug(f"Command '{cmd}' in mode {mode} -> '{response}'")
        
        return response
    
    @classmethod
    def is_blocked(cls, command: str, mode: int) -> bool:
        """Check if command is blocked (returns CNA response) in mode"""
        response = cls.get_response(command, mode)
        return response.startswith("CNA:")
    
    @classmethod
    def get_commands_by_type(cls, cmd_type: str) -> List[str]:
        """Get all commands of a specific type"""
        cmd_types = ["control", "mode_change_legacy", "mode_change_new", "mac", "ble_security", "auto_relay", "info"]
        if cmd_type not in cmd_type:
            logger.error("No such command type present")
            logger.error("Available command types are:", ", ".join(cmd_types))
        return [
            cmd for cmd, info in cls.COMMAND_MAP.items()
            if info["type"] == cmd_type
        ]
    
    @classmethod
    def validate_command(cls, command: str) -> bool:
        """Check if command exists"""
        return command.upper() in cls.COMMAND_MAP
    
    @classmethod
    def takes_value_as_parameter(cls, command: str) -> bool:
        """Check if command takes any value as parameter"""
        result = DeviceCommands.COMMAND_MAP[command]["valueAsParameter"]
        return result


# ============================================================================
# USAGE EXAMPLES
# ============================================================================

def example_simple_usage():
    """Simple and fast usage examples"""
    
    print("=== Simple Dictionary Approach ===\n")
    
    # Example 1: Get response
    response = DeviceCommands.get_response("RELAYON", DeviceCommands.MANUAL)
    print(f"RELAYON in MANUAL: {response}")
    
    response = DeviceCommands.get_response("RELAYON", DeviceCommands.SERVICE)
    print(f"RELAYON in SERVICE: {response}")
    
    # Example 2: Check if blocked
    blocked = DeviceCommands.is_blocked("RELAYON", DeviceCommands.SERVICE)
    print(f"\nRELAYON blocked in SERVICE: {blocked}")
    
    # Example 3: Get commands by type
    control_cmds = DeviceCommands.get_commands_by_type("control")
    print(f"\nControl commands: {control_cmds}")
    
    # Example 4: Validate command
    print(f"\nIs 'RELAYON' valid? {DeviceCommands.validate_command('RELAYON')}")
    print(f"Is 'INVALID' valid? {DeviceCommands.validate_command('INVALID')}")

    # Example 5: Check if the command accespts any value as parameter
    result = DeviceCommands.takes_value_as_parameter("DEBUGDATA")
    print("result:", result)

if __name__ == "__main__":
    logging.basicConfig(level=logging.DEBUG)
    example_simple_usage()
