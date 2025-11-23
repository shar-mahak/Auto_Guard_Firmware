from enum import Enum

class AG_MODE(Enum):
    MANUAL = 0
    AUTO = 1
    SERVICE = 2
    UNDEFINED = 3

    def __str__(self) -> str:
        return self.name

class AG_STATE(Enum):
    OFF = 0
    ON = 1
    
    def __str__(self) -> str:
        return self.name

class AG_CLASS():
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

    def ag_state_check(self, mode: AG_MODE|None = None, relay: AG_STATE|None = None, siren: AG_STATE|None = None) -> tuple[bool, dict]:
        """
        Verifies if the state of the AG matches the given parameters.

        Args:
            mode: Desired mode to check. Default None
            relay: Desired relay state to check. Default None
            siren: Desired siren state to check. Default None

        Returns:
            - overall_match (bool): True if all states(Those are given as parameter) match, False otherwise.
                                    If no parameter provided then default return is False.
                                    If any Parameter is None, it is not included in calculating overall_match.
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

        matches = [m for m in (mode, relay, siren) if m is not None]
        overall_match = all(matches)
        if len(matches) == 0:
            overall_match = False

        status = {
            'mode': mode_match,
            'relay': relay_match,
            'siren': siron_match
        }

        return overall_match, status

AG = AG_CLASS()

if __name__ == "__main__":
    ag_obj_new = AG_CLASS()
    a = ag_obj_new.ag_state_check(AG_MODE.AUTO, None, None)
    print(a)