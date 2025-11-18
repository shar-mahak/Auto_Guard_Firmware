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
    Sends `command` to the ble_obj, receive the debug info from ble_obj by `GETINFO` command,
    parse the data then return the current ag_state.
    """
    await ble_obj.send_command(pg.generate_command_packet(command))
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state = pg.parse_info_response(response)

    return ag_state


async def ag_default_mode_test(ble_obj: ble_manager.BLEManager) -> bool:
    """
    AG Default mode has to be automatic, Relay OFF, Siron OFF

    Test 1:
    """
    logger.info("ag_default_mode_test")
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
    
    Test 2:
    Commands are: PROTECTON, PROTECTOFF, MAINTENANCEON, MAINTENANCEOFF
    NOTE: AG must be in AUTO mode before starting this test
    """
    logger.info("mode_transition_test_legacyCommands")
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
    
    Test 3:
    Commands are: SETMODEAUTOMATIC, SETMODEMANUAL, SETMODESERVICE
    """
    logger.info("mode_transition_test_newCommands")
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


async def actuator_command_test_all_modes(ble_obj: ble_manager.BLEManager) -> bool:
    """
    Test all actuator commands, RELAYON, RELAYOFF, SRNON, SRNOFF
    
    TEST 4:
    """
    logger.info("action_command_test_all_modes")
    modeChangeCommand = ""
    for m in (ag_info.AG_MODE.MANUAL, ag_info.AG_MODE.AUTO, ag_info.AG_MODE.SERVICE):
        if m==ag_info.AG_MODE.MANUAL:
            modeChangeCommand = "SETMODEMANUAL"
        if m==ag_info.AG_MODE.AUTO:
            modeChangeCommand = "SETMODEAUTOMATIC"
        if m==ag_info.AG_MODE.SERVICE:
            modeChangeCommand = "SETMODESERVICE"
        
        # set to m mode
        ag_state = await test_command(ble_obj, modeChangeCommand)
        # verify if the device is changed to mode m
        result = ag_state.ag_state_check(m, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
        if result[0] != True:
            logger.info(f"ERROR: in command {modeChangeCommand}")
            logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
            return False
        
        # RELAY ON
        ag_state = await test_command(ble_obj, "RELAYON")
        # verify if the device is changed to mode m
        result = ag_state.ag_state_check(m, ag_info.AG_STATE.ON, ag_info.AG_STATE.OFF)
        # add check for service mode
        if result[0] == False and m == ag_info.AG_MODE.SERVICE:
            _result_ = ag_state.ag_state_check(m, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
            if _result_[0] != True:
                logger.info(f"ERROR: in command {modeChangeCommand} -> RELAYON")
                logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
                return False
            elif _result_[0] == True:
                logger.info(f"\t{modeChangeCommand} RELAYON sucessfulll")
        if result[0] != True and m!=ag_info.AG_MODE.SERVICE:
            logger.info(f"ERROR: in command {modeChangeCommand} -> RELAYON")
            logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
            return False
        else:
            logger.info("\tRELAYON sucessfull")
        
        # SIRON ON
        ag_state = await test_command(ble_obj, "SRNON")
        # verify if the device is changed to mode m
        result = ag_state.ag_state_check(m, ag_info.AG_STATE.ON, ag_info.AG_STATE.ON)
        # add check for service mode
        if result[0] == False and m == ag_info.AG_MODE.SERVICE:
            _result_ = ag_state.ag_state_check(m, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
            if _result_[0] != True:
                logger.info(f"ERROR: in command {modeChangeCommand} -> SRNON")
                logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
                return False
            elif _result_[0] == True:
                logger.info(f"\t{modeChangeCommand} SRNON sucessfulll")
        if result[0] != True:
            logger.info(f"ERROR: in command {modeChangeCommand} -> SRNON")
            logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
            return False
        else:
            logger.info("\tSRNON sucessfull")

        # RELAY OFF
        ag_state = await test_command(ble_obj, "RELAYOFF")
        # verify if the device is changed to mode m
        result = ag_state.ag_state_check(m, ag_info.AG_STATE.OFF, ag_info.AG_STATE.ON)
        # add check for service mode
        if result[0] == False and m == ag_info.AG_MODE.SERVICE:
            _result_ = ag_state.ag_state_check(m, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
            if _result_[0] != True:
                logger.info(f"ERROR: in command {modeChangeCommand} -> RELAYOFF")
                logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
                return False
            elif _result_[0] == True:
                logger.info(f"\t{modeChangeCommand} RELAYOFF sucessfulll")
        if result[0] != True:
            logger.info(f"ERROR: in command {modeChangeCommand} -> RELAYOFF")
            logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
            return False
        else:
            logger.info("\tRELAYOFF sucessfull")

        # SIRON OFF
        ag_state = await test_command(ble_obj, "SRNOFF")
        # verify if the device is changed to mode m
        result = ag_state.ag_state_check(m, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
        # add check for service mode
        if result[0] == False and m == ag_info.AG_MODE.SERVICE:
            _result_ = ag_state.ag_state_check(m, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
            if _result_[0] != True:
                logger.info(f"ERROR: in command {modeChangeCommand} -> SRNOFF")
                logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
                return False
            elif _result_[0] == True:
                logger.info(f"\t{modeChangeCommand} SRNOFF sucessfulll")
        if result[0] != True:
            logger.info(f"ERROR: in command {modeChangeCommand} -> SRNOFF")
            logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
            return False
        else:
            logger.info("\tSRNOFF sucessfull")
        
    return True


async def ag_auto_mode_tests(ble_obj: ble_manager.BLEManager) -> bool:
    """
    AUTO mode complete test

    Function to completely test the AUTO mode of AG.
    Following tests will be performed.

    1. Automatic theft detection tests should work
        1.1. 3 CHARGEOFF
        1.2. 1 CHARGEOFF + BLE Disconnect
        1.3. 2 CHAGEOFF + BLE Disconnect
        1.4. SIM Remove
        NOTE: Verify actuator trigger reason is being passed
    """

    # Automatic Theft detection tests
    result = await auto_theft_detect(ble_obj)
    if result:
        logger.info("Theft Detection Tests Passed")
    else:
        logger.info("Theft Detection Test Failed")

    # Test Actuator command working in Auto mode | Already checked in previous tests
    # Automatic Theft don't detection tests
    result = await auto_theft_dont_detect(ble_obj)
    if result:
        logger.info("Theft don't Detection Tests Passed")
    else:
        logger.info("Theft don't Detection Tests Failed")
    return True


async def ag_manual_mode_tests(ble_obj: ble_manager.BLEManager) -> bool:
    """
    
    """
    return True

async def ag_service_mdoe_tests(ble_obj: ble_manager.BLEManager) -> bool:
    """
    
    """
    return True

async def auto_theft_detect(ble_obj: ble_manager.BLEManager) -> bool:
    """
    """
    logger.info("AUTO mode: Theft detection tests")

    # 3 CHARGEOFF within 20 secs
    result = await auto_x_Chargeoff_test(ble_obj, cmdModeChange=None)
    if result:
        logger.info("3 CHARGEOFF Test passed")
    else:
        logger.info("3 CHARGEOFF Test Failed")
        return False
    
    # 1 CHARGEOFF + BLE Disconnect within 20 secs
    result = await auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=False, cmdModeChange=None)
    if result:
        logger.info("1 CHARGEOFF + BLE Disconnect Test Passed")
    else:
        logger.info("1 CHARGEOFF + BLE Disconnect Test Failed")
        return False
    
    # 2 CHRAGEOFF + BLE Disconnect within 20 secs
    result = await auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=True, cmdModeChange=None)
    if result:
        logger.info("2 CHARGEOFF + BLE Disconnect Test Passed")
    else:
        logger.info("2 CHARGEOFF + BLE Disconnect Test Failed")
        return False
    
    # 1 CHARGEOFF -> MODE MANUAL -> BLE Disconnect within 20 secs
    result = await auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=False, cmdModeChange='MANUAL')
    if result:
        logger.info("1 CHARGEOFF + MODE MANUAL + BLE Disconnect Test Passed")
    else:
        logger.info("1 CHARGEOFF + MODE MANUAL + BLE Disconnect Test Failed")
    
    # 2 CHARGEOFF -> MODE MANUAL -> BLE Disconnect within 20 secs
    result = await auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=True, cmdModeChange='MANUAL')
    if result:
        logger.info("1 CHARGEOFF + MODE MANUAL + BLE Disconnect Test Passed")
    else:
        logger.info("1 CHARGEOFF + MODE MANUAL + BLE Disconnect Test Failed")

    # 1 CHARGEOFF -> MODE SERVICE -> BLE Disconnect within 20 secs
    result = await auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=False, cmdModeChange='SERVICE')
    if result:
        logger.info("1 CHARGEOFF + MODE SERVICE + BLE Disconnect Test Passed")
    else:
        logger.info("1 CHARGEOFF + MODE SERVICE + BLE Disconnect Test Failed")

    # 2 CHARGEOFF -> MODE SERVICE -> BLE Disconnect within 20 secs
    result = await auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=True, cmdModeChange='SERVICE')
    if result:
        logger.info("1 CHARGEOFF + MODE SERVICE + BLE Disconnect Test Passed")
    else:
        logger.info("1 CHARGEOFF + MODE SERVICE + BLE Disconnect Test Failed")

    return True


async def auto_theft_dont_detect(ble_obj: ble_manager.BLEManager) -> bool:
    '''
    '''

    return True


async def auto_x_Chargeoff_test(ble_obj: ble_manager.BLEManager, cmdModeChange: str|None = None) -> bool:
    """
    3 CHARGEOFF packet within 20 sec.
    NOTE: Siron off after 2 minutes is not included
    """
    logger.info("test_scenario_1 : 3 CHARGEOFFs")
    
    ag_state = await test_command(ble_obj, "CHARGEON") # bcz relay won't turn on with speed older than 20s
    for _ in range(2):
        countdown_timer(5)
        ag_state = await test_command(ble_obj, "CHARGEOFF")

    # if MODE change before third CHARGEOFF
    if cmdModeChange!=None and cmdModeChange in ('MANUAL', 'SERVICE'):
        if cmdModeChange == 'MANUAL':
            ag_mode = ag_info.AG_MODE.MANUAL
        elif cmdModeChange == "SERVICE":
            ag_mode = ag_info.AG_MODE.SERVICE
        
        result = await set_ag_states(ble_obj, cmdModeChange)
        if not result:
            raise RuntimeError(f"Error changing mode to {cmdModeChange}")
    else:
        raise ValueError(f"{cmdModeChange} not a recognised command")

    countdown_timer(5)
    ag_state = await test_command(ble_obj, "CHARGEOFF")

    countdown_timer(2)

    # check if Relay and siren are on
    result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.ON, ag_info.AG_STATE.ON)
    if result[0] != True:
        logger.info(f"ERROR: in Theft detection by 3 CHRAGEOFF")
        logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
        return False

    return True


async def auto_x_Chargeoff_bleDisconnect_test(ble_obj: ble_manager.BLEManager, twoChargeOff: bool = False, cmdModeChange: str|None = None) -> bool:
    """
    1 or 2 CHARGEOFF + Mode Change(parameter dependent) + BLE Disconnect
    
    Arguments:
    ble_obj:
    twoChargeOff: 
    cmdModeChange: 

    Return:

    """
    chargeOffCount = 1
    if twoChargeOff:
        chargeOffCount = 2

    logger.info(f"test_scenario_2: {chargeOffCount} CHARGEOFF + modechanged:{cmdModeChange} + BLE Disconnect")

    # ensure mode is automatic, relay off, siren off
    result = await set_ag_states(ble_obj)
    if result:
        logger.debug("AG in Default mode")
    time.sleep(1) # 1 second sleep

    # Because Relay won't turn on with speed older than 20s
    await ble_obj.send_command(pg.generate_command_packet("CHARGEON"))

    for _ in range(chargeOffCount):
        ag_state = await test_command(ble_obj, "CHARGEOFF")
        result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
        if result[0] != True:
            logger.info(f"Invalid AG State after {_+1} CHARGEOFF")
            logger.info(f"mode:{ag_state.mode} relay:{ag_state.relay} siren:{ag_state.siren}")
            return False
    
    # change AG Mode
    if cmdModeChange!=None and cmdModeChange in ('MANUAL', 'SERVICE'):
        if cmdModeChange == "MANUAL":
            ag_mode = ag_info.AG_MODE.MANUAL
        elif cmdModeChange == "SERVICE":
            ag_mode = ag_info.AG_MODE.SERVICE

        result = await set_ag_states(ble_obj, cmdModeChange)
        if not result:
            raise RuntimeError(f"Error changing mode to {cmdModeChange}")
    else:
        raise ValueError(f"{cmdModeChange} not a recognised command")
    
    # disconnect from ble
    logger.info("Disconnecting from AG")
    await ble_obj.disconnect()

    countdown_timer(2)

    await ble_obj.connect()

    # read current status of the device
    await ble_obj.send_command(pg.generate_command_packet("GETINFO"))
    response = ble_obj.get_response()
    ag_state = pg.parse_info_response(response)

    if cmdModeChange == None:
        result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.ON, ag_info.AG_STATE.ON)
        if result[0] != True:
            logger.info(f"ERROR: in Theft detection by 1 CHRAGEOFF + BLE Disconnect")
            logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
            return False
    else:
        result = ag_state.ag_state_check(ag_mode, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
        if result[0] != True:
            logger.info(f"ERROR: in Theft detection by 1 CHRAGEOFF + BLE Disconnect")
            logger.info(f"{result[1]["mode"]} {result[1]["relay"]} {result[1]["siren"]}")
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


async def set_ag_states(ble_obj:ble_manager.BLEManager, mode: str='AUTO', relay:str = 'OFF', siren: str = 'OFF') -> bool:
    """
    Function for setting the AG states to a desired value.
    Used during the Testing and development of this test application.
    """
    mode = mode.upper()
    relay = relay.upper()
    siren = siren.upper()

    cmdMode: str = ""
    cmdRelay: str = ""
    cmdSiren: str = ""

    if mode == 'AUTO' or mode == "AUTOMATIC":
        cmdMode = "SETMODEAUTOMATIC"
        ag_mode = ag_info.AG_MODE.AUTO
    elif mode == "MANUAL":
        cmdMode = "SETMODEMANUAL"
        ag_mode = ag_info.AG_MODE.MANUAL
    elif mode == "SERVICE":
        cmdMode = "SETMODESERVICE"
        ag_mode = ag_info.AG_MODE.SERVICE
    else:
        raise ValueError("Invalid MODE passed")

    if relay == "ON":
        cmdRelay = "RELAYON"
        ag_relay = ag_info.AG_STATE.ON
    elif relay == "OFF":
        cmdRelay = "RELAYOFF"
        ag_relay = ag_info.AG_STATE.OFF
    else:
        raise ValueError("Invalid Relay state passed")

    if siren == "ON":
        cmdSiren = "SRNON"
        ag_siren = ag_info.AG_STATE.ON
    elif siren == "OFF":
        cmdSiren = "SRNOFF"
        ag_siren = ag_info.AG_STATE.OFF
    else:
        raise ValueError("Invalid Siron state passed")
    
    # Change mode
    ag_state = await test_command(ble_obj, cmdMode)
    result = ag_state.ag_state_check(mode=ag_mode)
    if result[0] != True:
        raise RuntimeError(f"Error in command {cmdMode}")
    
    # Change Relay state
    ag_state = await test_command(ble_obj, cmdRelay)
    result = ag_state.ag_state_check(relay=ag_relay)
    if result[0] != True:
        raise RuntimeError(f"Error in command {cmdRelay}")
    
    # Change in Siren state
    ag_state = await test_command(ble_obj, cmdSiren)
    result = ag_state.ag_state_check(siren=ag_siren)
    if result[0] != True:
        raise RuntimeError(f"Error in command {cmdSiren}")
    
    return True
