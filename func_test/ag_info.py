from enum import Enum

class AG_MODE(Enum):
    MANUAL = 0
    AUTO = 1
    SERVICE = 2

class AG_STATE(Enum):
    OFF = 0
    ON = 1

class AG():
    def __init__(self,
                mode: AG_MODE = AG_MODE.AUTO, 
                relay: AG_STATE = AG_STATE.OFF,
                siren: AG_STATE = AG_STATE.OFF,
                ignition: AG_STATE = AG_STATE.OFF,
                ag_mac: str = "00:00:00:00:00:00",
                whitelisted_mac: str = "00:00:00:00:00:00",
                ):
        self.ag_mac = ag_mac
        self.whitelisted_mac = whitelisted_mac
        self.mode = mode
        self.relay = relay
        self.siren = siren
        self.ignition = ignition

    @property
    def ag_mac(self) -> str:
        return self._ag_mac

    @ag_mac.setter
    def ag_mac(self, mac_id: str):
        mac_norm = self._normalize_mac(mac_id)
        self._ag_mac = mac_norm

    @property
    def whitelisted_mac(self) -> str:
        return self._whitelisted_mac
    
    @whitelisted_mac.setter
    def whitelisted_mac(self, mac_id: str):
        mac_norm = self._normalize_mac(mac_id)
        self._whitelisted_mac = mac_norm

    def _normalize_mac(self, mac_id: str) -> str:
        mac_id = mac_id.upper()
        # Remove separators if present
        mac_stripped = mac_id.replace(":", "").replace("-", "").replace(".", "")

        if len(mac_stripped) != 12 or not all(c in "0123456789ABCDEF" for c in mac_stripped):
            raise ValueError("Invalid MAC address format or length")
        
        # Format as colon seperated uppercase hex pairs
        return ":".join(mac_stripped[i:i+2] for i in range(0, 12, 2))

    @property
    def mode(self) -> AG_MODE:
        return self._mode

    @mode.setter
    def mode(self, value: AG_MODE):
        if not isinstance(value, AG_MODE):
            raise TypeError("mode must be an instance of AG_MODE Enum")
        self._mode = value

    @property
    def relay(self) -> AG_STATE:
        return self._relay

    @relay.setter
    def relay(self, state: AG_STATE):
        if not isinstance(state, AG_STATE):
            raise TypeError("relay state must be AG_STATE Enum")
        self._relay = state

    @property
    def siren(self) -> AG_STATE:
        return self._siron

    @siren.setter
    def siren(self, state: AG_STATE):
        if not isinstance(state, AG_STATE):
            raise TypeError("siren state must be AG_STATE Enum")
        self._siron = state

    def ag_state_check(self, mode: AG_MODE, relay: AG_STATE, siren: AG_STATE) -> tuple[bool, dict]:
        """
        Verifies if the state of the AG matches the given parameters.

        Args:
            mode: Desired mode to check.
            relay: Desired relay state to check.
            siren: Desired siren state to check.

        Returns:
            - overall_match (bool): True if all states match, False otherwise.
            - status_dict (dict): Dictionary indicating match status for each attribute:
                {
                    'mode': bool,
                    'relay': bool,
                    'siren': bool
                }

        Raises:
            None
        """
        mode_match = (self.mode == mode)
        relay_match = (self.relay == relay)
        siron_match = (self.siren == siren)

        overall_match = mode_match and relay_match and siron_match

        status = {
            'mode': mode_match,
            'relay': relay_match,
            'siren': siron_match
        }

        return overall_match, status


AG_OBJ = AG()


if __name__ == "__main__":
    ag_obj_new = AG()
    a = ag_obj_new.ag_state_check(AG_MODE.MANUAL, AG_STATE.OFF, AG_STATE.OFF)
    print(a)