import logging
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(name)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)
from typing import Optional
import time

import ag_info
import ble_manager
import packet_generator as pg
import cmd_list


async def test_command(bleObj: ble_manager.BLEManager, command: str, prev_agObj: Optional[ag_info.AG]=None):
    if command not in cmd_list.command_list:
        raise ValueError(f"{command} not a valid command")
    
    await bleObj.send_command(pg.generate_command_packet(command))
    await bleObj.send_command(pg.generate_command_packet("GETINFO"))
    response = bleObj.get_response()
    if response != None:
        ag_state_new: ag_info.AG = pg.parse_info_response(response)

    if ag_state_new.mode!=ag_info.AG_MODE.AUTO or ag_state_new.relay!=ag_info.AG_STATE.ON or ag_state_new.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Error in {command} command")
        logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
        return False


async def scenario_a(ble_obj: ble_manager.BLEManager) -> bool:
    """Three CHARGEOFF packet within 20 sec"""
    logger.info("Testing Scenario A: 3 CHARGEOFFs")

    # assure mode is automatic, relay off, siron off
    await ble_obj.send_command(pg.generate_command_packet("SETMODEAUTOMATIC"))
    await ble_obj.send_command(pg.generate_command_packet("RELAYOFF"))
    await ble_obj.send_command(pg.generate_command_packet("SRNOFF"))
    time.sleep(1) # 1 second sleep

    for _ in range(3):
        await ble_obj.send_command(pg.generate_command_packet("CHARGEOFF"))
        time.sleep(5) # 5 seconds sleep

    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # check if Relay and siron are on
    if ag_state_new.relay != ag_info.AG_STATE.ON or ag_state_new.siron != ag_info.AG_STATE.ON:
        logger.info("Failed Scenario A: 3 CHARGEOFFs")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siron:{ag_state_new.siron}")
        return False
    
    # add 10 sec delay so that BLE disconnect event does not occurs
    # time.sleep(10)
    return True


async def scenario_b(ble_obj: ble_manager.BLEManager) -> bool:
    """1 CHARGEOFF + BLE disconnect"""
    logger.info("Testing Scenario B: 1 CHARGEOFF + BLE Disconnect")

    # assure mode is automatic, relay off, siron off
    await ble_obj.send_command(pg.generate_command_packet("SETMODEAUTOMATIC"))
    await ble_obj.send_command(pg.generate_command_packet("RELAYOFF"))
    await ble_obj.send_command(pg.generate_command_packet("SRNOFF"))
    time.sleep(1) # 1 second sleep

    await ble_obj.send_command(pg.generate_command_packet("CHARGEOFF"))
    logger.info("Sent 1 CHARGEOFF")
    time.sleep(2) # 2 seconds sleep

    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # verify Relay and siron are off
    if ag_state_new.mode != ag_info.AG_MODE.AUTO or ag_state_new.relay != ag_info.AG_STATE.OFF or ag_state_new.siron != ag_info.AG_STATE.OFF:
        logger.info("scenario_b: invalid states before disconnect")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siron:{ag_state_new.siron}")
        return False
    
    # disconnect from ble
    logger.info("Disconnecting from AG")
    await ble_obj.disconnect()

    time.sleep(5)

    await ble_obj.connect()
    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)

    # verify Relay and siron are on
    if ag_state_new.mode != ag_info.AG_MODE.AUTO or ag_state_new.relay != ag_info.AG_STATE.ON or ag_state_new.siron != ag_info.AG_STATE.ON:
        logger.info("Failed Scenario B: 1 CHARGEOFFs + BLE Disconnect")
        logger.info(f"mode:{ag_state_new.mode} relay:{ag_state_new.relay} siron:{ag_state_new.siron}")
        return False

    return True


async def basic_command_test(ble_obj: ble_manager.BLEManager) -> bool:
    logger.info("basic_command_test")

    for agMode in (ag_info.AG_MODE.MANUAL, ag_info.AG_MODE.AUTO, ag_info.AG_MODE.SERVICE):

        if agMode == ag_info.AG_MODE.MANUAL:
            modeChangeCmd = "SETMODEMANUAL"
            logger.info("Testing Manual mode")
        elif agMode == ag_info.AG_MODE.AUTO:
            modeChangeCmd = "SETMODEAUTOMATIC"
            logger.info("Testing Auto mode")
        elif agMode == ag_info.AG_MODE.SERVICE:
            modeChangeCmd = "SETMODESERVICE"
            logger.info("Testing Service mode")
        else:
            raise ValueError("basic_command_test: Invlaid mode detected")
        
        await ble_obj.send_command(pg.generate_command_packet(modeChangeCmd))

        # Test RELAYON
        await ble_obj.send_command(pg.generate_command_packet("RELAYON"))
        await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
        response = ble_obj.get_response()
        ag_state_new = pg.parse_info_response(response)

        if modeChangeCmd == "SETMODESERVICE":
            if ag_state_new.mode != agMode or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
                logger.info(f"Service mode: ERROR in RELAYON")
                logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
                return False

        elif ag_state_new.mode!=agMode or ag_state_new.relay!=ag_info.AG_STATE.ON or ag_state_new.siron!=ag_info.AG_STATE.OFF:
            logger.info(f"Error in RELAYON command")
            logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
            return False
        
        # Test SRNON
        await ble_obj.send_command(pg.generate_command_packet("SRNON"))
        await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
        response = ble_obj.get_response()
        ag_state_new = pg.parse_info_response(response)

        if modeChangeCmd == "SETMODESERVICE":
            if ag_state_new.mode != agMode or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
                logger.info(f"Service mode: ERROR in RELAYON")
                logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
                return False
            
        elif ag_state_new.mode!=agMode or ag_state_new.relay!=ag_info.AG_STATE.ON or ag_state_new.siron!=ag_info.AG_STATE.ON:
            logger.info(f"Error in SRNON command")
            logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
            return False
        
        # Test SRNOFF
        await ble_obj.send_command(pg.generate_command_packet("SRNOFF"))
        await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
        response = ble_obj.get_response()
        ag_state_new = pg.parse_info_response(response)

        if modeChangeCmd == "SETMODESERVICE":
            if ag_state_new.mode != agMode or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
                logger.info(f"Service mode: ERROR in RELAYON")
                logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
                return False
            
        elif ag_state_new.mode!=agMode or ag_state_new.relay!=ag_info.AG_STATE.ON or ag_state_new.siron!=ag_info.AG_STATE.OFF:
            logger.info(f"Error in SRNOFF command")
            logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
            return False

        # Test RELAYOFF
        await ble_obj.send_command(pg.generate_command_packet("RELAYOFF"))
        await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
        response = ble_obj.get_response()
        ag_state_new = pg.parse_info_response(response)

        if modeChangeCmd == "SETMODESERVICE":
            if ag_state_new.mode != agMode or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
                logger.info(f"Service mode: ERROR in RELAYON")
                logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
                return False
            
        elif ag_state_new.mode!=agMode or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
            logger.info(f"Error in SRNOFF command")
            logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
            return False
    
    return True


async def test_mode_change_commands(ble_obj: ble_manager.BLEManager) -> bool:
    ag_state_prev = ag_info.AG()
    ag_state_new = ag_info.AG()

    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_prev = pg.parse_info_response(response)

    # verify default modes of AG
    if ag_state_prev.mode != ag_info.AG_MODE.AUTO or  ag_state_prev.relay!=ag_info.AG_STATE.OFF or ag_state_prev.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Invalid Default AG states")
        logger.info(f"mode: {ag_state_prev.mode} relay: {ag_state_prev.relay} siron: {ag_state_prev.siron}")
        return False
    
    # Switch to Auto Mode
    await ble_obj.send_command(pg.generate_command_packet("PROTECTON"))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)
    if ag_state_new.mode!=ag_info.AG_MODE.AUTO or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Error in PROTECTON command")
        logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
        return False
    
    # Switch to Manual mode
    await ble_obj.send_command(pg.generate_command_packet("PROTECTOFF"))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)
    if ag_state_new.mode!=ag_info.AG_MODE.MANUAL or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Error in PROTECTOFF command")
        logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
        return False
    
    # Switch to Service Mode
    await ble_obj.send_command(pg.generate_command_packet("MAINTENANCEON"))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)
    if ag_state_new.mode!=ag_info.AG_MODE.SERVICE or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Error in MAINTENANCEON command")
        logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
        return False

    # Switch to Manual Mode
    await ble_obj.send_command(pg.generate_command_packet("MAINTENANCEOFF"))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)
    if ag_state_new.mode!=ag_info.AG_MODE.MANUAL or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Error in MAINTENANCEOFF command")
        logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
        return False
    
    # Switch to Service Mode
    await ble_obj.send_command(pg.generate_command_packet("SETMODESERVICE"))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)
    if ag_state_new.mode!=ag_info.AG_MODE.SERVICE or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Error in SETMODESERVICE command")
        logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
        return False

    # Switch to Manual mode
    await ble_obj.send_command(pg.generate_command_packet("SETMODEMANUAL"))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)
    if ag_state_new.mode!=ag_info.AG_MODE.MANUAL or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Error in SETMODEMANUAL command")
        logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
        return False

    # Switch to Auto Mode
    await ble_obj.send_command(pg.generate_command_packet("SETMODEAUTOMATIC"))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state_new = pg.parse_info_response(response)
    if ag_state_new.mode!=ag_info.AG_MODE.AUTO or ag_state_new.relay!=ag_info.AG_STATE.OFF or ag_state_new.siron!=ag_info.AG_STATE.OFF:
        logger.info(f"Error in SETMODEAUTOMATIC command")
        logger.info(f"mode: {ag_state_new.mode} relay: {ag_state_new.relay} siron: {ag_state_new.siron}")
        return False
    
    return True

async def set_ag_states(ble_obj:ble_manager.BLEManager, mode: str='AUTO', relay:str = 'OFF', siron: str = 'OFF') -> None:
    """Function for setting the AG states to a desired value.
        Used during the Testing and development of this test application.
        """
    mode = mode.upper()
    relay = relay.upper()
    siron = siron.upper()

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

    if siron == "ON":
        cmdSiron = "SRNON"
    elif siron == "OFF":
        cmdSiron = "SRNOFF"
    else:
        raise ValueError("Invalid Siron state passed")
    
    await ble_obj.send_command(pg.generate_command_packet(cmdMode))
    await ble_obj.send_command(pg.generate_command_packet(cmdRelay))
    await ble_obj.send_command(pg.generate_command_packet(cmdSiron))
