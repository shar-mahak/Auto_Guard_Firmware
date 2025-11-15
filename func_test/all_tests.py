import logging
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(name)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)
from typing import Optional
import time

import ag_info
import ble_manager
import packet_generator as pg
import cmd_list


def countdown_timer(seconds):
    """Waits for :seconds: secs and shows timer also on the screen"""
    logger.info(f"countdown for {seconds} s")
    while seconds > 0:
        mins, secs = divmod(seconds, 60)
        timer = f'{mins:02d}:{secs:02d}'
        print(timer, end='\r')  # Overwrites the same line
        time.sleep(1)
        seconds -= 1


async def test_command(ble_obj: ble_manager.BLEManager, command: str) -> ag_info.AG:
    """
    Sends `command` to the ble_obj, receive the debug from ble_obj, parse the data then
    return the current ag_state.
    """
    await ble_obj.send_command(pg.generate_command_packet(command))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state = pg.parse_info_response(response)

    return ag_state


async def ag_default_mode_test(ble_obj: ble_manager.BLEManager) -> bool:
    """AG Default mode has to be automatic, Relay OFF, Siron OFF"""

    ag_state = await test_command(ble_obj, "GETINFO")

    result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("AG Default state wrong")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False

    return True


async def mode_transition_test_legacyCommands(ble_obj: ble_manager.BLEManager) -> bool:
    """
    Mode transition tests on AG using commnds of AG 1.0
    
    Commands are: PROTECTON, PROTECTOFF, MAINTENANCEON, MAINTENANCEOFF
    NOTE: AG must be in AUTO mode before starting this test
    """
    # AUTO -> SERVICE
    ag_state = await test_command(ble_obj, "MAINTENANCEON")

    result = ag_state.ag_state_check(ag_info.AG_MODE.SERVICE, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command MAINTENANCEON (AUTO -> SERVICE)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False

    # SERVICE -> MANUAL
    ag_state = await test_command(ble_obj, "MAINTENANCEOFF")

    result = ag_state.ag_state_check(ag_info.AG_MODE.MANUAL, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command MAINTENANCEOFF (SERVICE -> MANUAL)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # MANUAL -> SERVICE
    ag_state = await test_command(ble_obj, "MAINTENANCEON")

    result = ag_state.ag_state_check(ag_info.AG_MODE.SERVICE, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command MAINTENANCEON (MANUAL -> SERVICE)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # SERVICE -> AUTO
    ag_state = await test_command(ble_obj, "PROTECTON")

    result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command PROTECTON (SERVICE -> AUTO)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # AUTO -> MANUAL
    ag_state = await test_command(ble_obj, "PROTECTOFF")

    result = ag_state.ag_state_check(ag_info.AG_MODE.MANUAL, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command PROTECTOFF (AUTO -> MANUAL)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # MANUAL -> AUTO
    ag_state = await test_command(ble_obj, "PROTECTON")

    result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command PROTECTON (MANUAL -> AUTO)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False

    return True


async def mode_transition_test_newCommands(ble_obj: ble_manager.BLEManager) -> bool:
    """
    Mode transition tests on AG using commnds of AG 3.0
    
    Commands are: SETMODEAUTOMATIC, SETMODEMANUAL, SETMODESERVICE
    """
    # AUTO -> SERVICE
    ag_state = await test_command(ble_obj, "SETMODESERVICE")

    result = ag_state.ag_state_check(ag_info.AG_MODE.SERVICE, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command SETMODESERVICE (AUTO -> SERVICE)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # SERVICE -> MANUAL
    ag_state = await test_command(ble_obj, "SETMODEMANUAL")

    result = ag_state.ag_state_check(ag_info.AG_MODE.MANUAL, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command SETMODEMANUAL (SERVICE -> MANUAL)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # MANUAL -> SERVICE
    ag_state = await test_command(ble_obj, "SETMODESERVICE")

    result = ag_state.ag_state_check(ag_info.AG_MODE.SERVICE, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command SETMODESERVICE (MANUAL -> SERVICE)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # SERVICE -> AUTO
    ag_state = await test_command(ble_obj, "SETMODEAUTOMATIC")

    result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command SETMODEAUTOMATIC (SERVICE -> AUTO)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # AUTO -> MANUAL
    ag_state = await test_command(ble_obj, "SETMODEMANUAL")

    result = ag_state.ag_state_check(ag_info.AG_MODE.MANUAL, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command SETMODEMANUAL (AUTO -> MANUAL)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    # MANUAL -> AUTO
    ag_state = await test_command(ble_obj, "SETMODEAUTOMATIC")

    result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    if result[0] != True:
        logger.info("ERROR: in command SETMODEAUTOMATIC (MANUAL -> AUTO)")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False
    
    return True


async def test_scenario_1(ble_obj: ble_manager.BLEManager) -> bool:
    """Three CHARGEOFF packet within 20 sec.
    Also waits for 2 minutes to see if SIRON turns off again.
    """
    logger.info("test_scenario_1 : 3 CHARGEOFFs")

    # ensure mode is automatic, relay off, siren off
    await set_ag_states(ble_obj)
    time.sleep(1) # 1 second sleep
    
    await ble_obj.send_command(pg.generate_command_packet("CHARGEON")) # bcz relay won't turn on with speed older than 20s
    for _ in range(3):
        await ble_obj.send_command(pg.generate_command_packet("CHARGEOFF"))
        countdown_timer(5)

    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # check if Relay and siren are on
    if ag_state_new.relay != ag_info.AG_STATE.ON or ag_state_new.siren != ag_info.AG_STATE.ON:
        logger.info("Failed Scenario A: 3 CHARGEOFFs")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
        return False
    
    logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
    
    logger.info("waiting for 2 Minutes to see if Siron turns off after 2 Minutes")
    countdown_timer(120)

    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # check if Relay and siren are on
    if ag_state_new.relay != ag_info.AG_STATE.ON or ag_state_new.siren != ag_info.AG_STATE.OFF:
        logger.info("Failed Scenario A: 3 CHARGEOFFs")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
        return False
    
    logger.info("Siron turned off")
    logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")

    return True


async def test_scenario_2(ble_obj: ble_manager.BLEManager) -> bool:
    """1 CHARGEOFF + BLE disconnect"""
    logger.info("test_scenario_2: 1 CHARGEOFF + BLE Disconnect")

    # ensure mode is automatic, relay off, siren off
    await set_ag_states(ble_obj)
    time.sleep(1) # 1 second sleep

    # Because Relay won't turn on with speed older than 20s
    await ble_obj.send_command(pg.generate_command_packet("CHARGEON"))

    await ble_obj.send_command(pg.generate_command_packet("CHARGEOFF"))
    logger.info("Sent 1 CHARGEOFF")
    time.sleep(2) # 2 seconds sleep

    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # verify Relay and siren are off
    if ag_state_new.mode != ag_info.AG_MODE.AUTO or ag_state_new.relay != ag_info.AG_STATE.OFF or ag_state_new.siren != ag_info.AG_STATE.OFF:
        logger.info("scenario_b: invalid states before disconnect")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
        return False
    
    # disconnect from ble
    logger.info("Disconnecting from AG")
    await ble_obj.disconnect()

    countdown_timer(5)

    await ble_obj.connect()
    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # verify Relay and siren are on
    if ag_state_new.mode != ag_info.AG_MODE.AUTO or ag_state_new.relay != ag_info.AG_STATE.ON or ag_state_new.siren != ag_info.AG_STATE.ON:
        logger.info("Failed Scenario B: 1 CHARGEOFFs + BLE Disconnect")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
        return False

    return True


async def test_scenario_3(ble_obj: ble_manager.BLEManager) -> bool:
    """2 CHARGEOFF + BLE disconnect"""
    logger.info("test_scenario_3 : 2 CHARGEOFF + BLE Disconnect")

    # ensure mode is automatic, relay off, siren off
    await set_ag_states(ble_obj)
    time.sleep(1)

    # Because Relay won't turn on with speed older than 20s
    await ble_obj.send_command(pg.generate_command_packet("CHARGEON"))

    await ble_obj.send_command(pg.generate_command_packet("CHARGEOFF"))
    logger.info("Sent 1st CHARGEOFF")
    countdown_timer(5)
    logger.info("Sent 2nd CHARGEOFF")
    await ble_obj.send_command(pg.generate_command_packet("CHARGEOFF"))
    time.sleep(1)

    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # verify Relay and siren are off
    if ag_state_new.mode != ag_info.AG_MODE.AUTO or ag_state_new.relay != ag_info.AG_STATE.OFF or ag_state_new.siren != ag_info.AG_STATE.OFF:
        logger.info("scenario_b: invalid states before disconnect")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
        return False
    
    # disconnect from ble
    logger.info("Disconnecting from AG")
    await ble_obj.disconnect()

    countdown_timer(5)

    await ble_obj.connect()
    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # verify Relay and siren are on
    if ag_state_new.mode != ag_info.AG_MODE.AUTO or ag_state_new.relay != ag_info.AG_STATE.ON or ag_state_new.siren != ag_info.AG_STATE.ON:
        logger.info("Failed Scenario B: 1 CHARGEOFFs + BLE Disconnect")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
        return False

    return True


async def test_scenario_4(ble_obj: ble_manager.BLEManager) -> bool:
    """In AUTO mode, send 1 CHARGEOFF and then change MODE to MANUAL, SERVICE,
    then disconnect.
    20 Sec timer functionality should not work when switched to MANUAL or SERVICE
    mode in between.
    """
    logger.info("test_scenario_4 : 2 CHARGEOFF + BLE Disconnect")
    for agMode in (ag_info.AG_MODE.MANUAL, ag_info.AG_MODE.SERVICE):
        if agMode == ag_info.AG_MODE.MANUAL:
            modeChangeCmd = "SETMODEMANUAL"
        elif agMode == ag_info.AG_MODE.SERVICE:
            modeChangeCmd = "SETMODESERVICE"
        else:
            raise ValueError("Invalid mode here")
        
        # set AG to its default states
        await set_ag_states(ble_obj)

        # send one CHARGEOFF
        await ble_obj.send_command(pg.generate_command_packet("CHARGEOFF"))
        countdown_timer(2)
        # change MODE to agMode
        await ble_obj.send_command(pg.generate_command_packet(modeChangeCmd))
        logger.info(f"mode changed to {agMode}")

        await ble_obj.disconnect()
        countdown_timer(20)
        await ble_obj.connect()

        # read current status of the device
        await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
        response = ble_obj.get_response()
        ag_state_new = pg.parse_info_response(response)

        # verify Relay and siren are on
        if ag_state_new.mode != agMode or ag_state_new.relay != ag_info.AG_STATE.OFF or ag_state_new.siren != ag_info.AG_STATE.OFF:
            logger.info(f"Failed test_scenario_4 in {agMode}")
            logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
            return False

    return True


async def test_scenario_5(ble_obj: ble_manager.BLEManager) -> bool:
    """2 CHARGEOFFs before MODE change to MANUAL, SERVICE, then send 3rd CHARGEOFF
    Then validate the response.
    """
    logger.info("test_scenario_5 : 2 CHARGEOFFs befor MODE change to MANUAL, SERVICE, then send 3rd CHARGEOFF")
    
    for agMode in (ag_info.AG_MODE.MANUAL, ag_info.AG_MODE.SERVICE):
        if agMode == ag_info.AG_MODE.MANUAL:
            modeChangeCmd = "SETMODEMANUAL"
        elif agMode == ag_info.AG_MODE.SERVICE:
            modeChangeCmd = "SETMODESERVICE"
        else:
            raise ValueError("Invalid mode here")
        
        # put AG in its default state
        await set_ag_states(ble_obj)

        # send 1st CHARGEOFF
        await ble_obj.send_command(pg.generate_command_packet('CHARGEOFF'))
        logger.info("1st CHARGEFOFF sent")
        countdown_timer(5)

        # send 2nd CHARGEOFF
        await ble_obj.send_command(pg.generate_command_packet('CHARGEOFF'))
        logger.info("2nd CHARGEFOFF sent")
        countdown_timer(5)

        # change mode to agMode and verify the result
        await ble_obj.send_command(pg.generate_command_packet(modeChangeCmd))
        logger.info(f"mode changed to {agMode}")

        # wait for 10 s
        countdown_timer(10)

        # send 3rd CHARGEOFF
        await ble_obj.send_command(pg.generate_command_packet('CHARGEOFF'))
        logger.info("3rd CHARGEFOFF sent")

        # read current status of the device
        await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
        response = ble_obj.get_response()
        ag_state_new = pg.parse_info_response(response)

        # verify Relay and siren are on
        if ag_state_new.mode != agMode or ag_state_new.relay != ag_info.AG_STATE.OFF or ag_state_new.siren != ag_info.AG_STATE.OFF:
            logger.info(f"Failed test_scenario_5 in {agMode}")
            logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siren:{ag_state_new.siren}")
            return False

    return True


async def set_ag_states(ble_obj:ble_manager.BLEManager, mode: str='AUTO', relay:str = 'OFF', siren: str = 'OFF') -> None:
    """Function for setting the AG states to a desired value.
        Used during the Testing and development of this test application.
        """
    mode = mode.upper()
    relay = relay.upper()
    siren = siren.upper()

    cmdMode: str = ""
    cmdRelay: str = ""
    cmdSiron: str = ""

    if mode == 'AUTO' or mode == "AUTOMATIC":
        cmdMode = "SETMODEAUTOMATIC"
    elif mode == "MANUAL":
        cmdMode = "SETMODEMANUAL"
    elif mode == "SERVICE":
        cmdMode = "SETMODESERVICE"
    else:
        raise ValueError("Invalid MODE passed")

    if relay == "ON":
        cmdRelay = "RELAYON"
    elif relay == "OFF":
        cmdRelay = "RELAYOFF"
    else:
        raise ValueError("Invalid Relay state passed")

    if siren == "ON":
        cmdSiron = "SRNON"
    elif siren == "OFF":
        cmdSiron = "SRNOFF"
    else:
        raise ValueError("Invalid Siron state passed")
    
    await ble_obj.send_command(pg.generate_command_packet(cmdMode))
    await ble_obj.send_command(pg.generate_command_packet(cmdRelay))
    await ble_obj.send_command(pg.generate_command_packet(cmdSiron))
