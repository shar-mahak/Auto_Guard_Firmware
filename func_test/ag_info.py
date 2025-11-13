from enum import Enum

class AG_MODE(Enum):
    MANUAL = 0
    AUTO = 1
    SERVICE = 2

class AG_STATE(Enum):
    OFF = 0
    ON = 1

class AG():
    def __init__(self):
        self.ag_mac: str = str()
        self.whitelisted_mac: str = str()
        self.mode: AG_MODE = AG_MODE.MANUAL
        self.relay = AG_STATE.OFF
        self.siron = AG_STATE.OFF
        self.ignition = AG_STATE.OFF

    def get_mode(self):
        return self.mode

    def set_mode(self, mode:AG_MODE ):
        if mode == AG_MODE.MANUAL or mode == AG_MODE.SERVICE:
            raise ValueError("Invalid value passed")
        self.mode = mode

    def get_relay_state(self):
        return self.relay_on

    def set_relay_state(self, state):
        self.relay_on = state

    def get_siron_state(self):
        return self.siron_on

    def set_siron_state(self, state):
        self.siron_on = state

    def get_ag_mac(self) -> str:
        # return AG mac id without semi-colon
        mac: str = self.ag_mac
        mac_list: list = mac.split(":", maxsplit=-1)
        mac: str = "".join(mac_list)
        return mac

    def set_ag_mac(self, mac_id: str) -> bool:
        # verify if mac_id is correct
        if len(mac_id) > 17 or len(mac_id) < 12:
            raise ValueError("Invaid MAC lenght")
        
        mac_id = mac_id.upper()
        if len(mac_id) == 12:
            try:
                mac_bytes: bytes = bytes.fromhex(mac_id)
            except Exception as e:
                raise ValueError("Invalid MAC")
            else:
                # separate mac_id in pair of two and join with semicolon in b/w
                mac_bytes_list = [hex(b).upper() for b in mac_bytes]
                mac_id = ":".join(mac_bytes_list)
        elif len(mac_id) == 17:
            mac_bytes_list = mac_id.split(sep=":", maxsplit=-1)
            mac_str = "".join(mac_bytes_list)
            try:
                mac_bytes: bytes = bytes.fromhex(mac_str)
            except Exception as e:
                raise ValueError("Invalid MAC")
            else:
                mac_bytes_list = [hex(b).upper() for b in mac_bytes]
                mac_id = ":".join(mac_bytes_list)
                
        # set mac_id
        self.ag_mac = mac_id
        return True
    
    # def read_ag_state(self, mode, relay_state, siron_state):
    #     """
    #     Read AG state from terminal info to update the AG class
    #     """
    #     self.set_mode(mode)
    #     self.set_relay_state(relay_state)
    #     self.set_siron_state(siron_state)

    # def read_ag_state_from_buf(self, buff: bytes) -> None:
    #     """
    #     Reads the AG state from Terminfo buffer recieved after INFOLOG
    #     command and writes it into the object of Ag class
    #     """
    #     mode_status = buff[5]
    #     siron_status = buff[8]
    #     relay_status = buff[9]
    #     print(f"mode_status:{mode_status}, siron_status:{siron_status}, relay_status:{relay_status}")


AG_OBJ = AG()

def ag_state_diff(ag_a:AG, ag_b:AG, option: str) -> bool:
    """
    option: "relay", "siron", "mode", "ignition"
    """
    option = option.lower()

    if option == "relay":
        if ag_a.relay != ag_b.relay:
            pass
