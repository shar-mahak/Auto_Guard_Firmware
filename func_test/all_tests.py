import time
import asyncio
from typing import Optional
import logging
logger = logging.getLogger(__name__)

import ag_info
import ble_manager
import packet_generator as pg
import cmd_list

# ------------------------------------------------------------------------------------------
# --------------------------- Tests Functions start ----------------------------------------

# --------------------------- Tests 1 ------------------------------------------------------

async def ag_default_mode_test(ble_obj: ble_manager.BLEManager) -> bool:
    """
    AG Default mode has to be automatic, Relay OFF, Siron OFF

    Test 1:
    """
    logger.info("ag_default_mode_test")
    ag_state = await test_command(ble_obj, "GETINFO")

    expected = (ag_info.AG_MODE.AUTO, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    result = ag_state.ag_state_check(*expected)
    if not result[0]:
        logger.error(f"AG Default state incorrect.: {result[1]}")
        return False

    logger.info("AG Default state verified")

    return True

# --------------------------- Tests 2 ------------------------------------------------------

async def mode_transition_test_legacyCommands(ble_obj: ble_manager.BLEManager) -> bool:
    '''
    Mode transition tests on AG using commnds of AG 1.0
    
    Test 2:
    Commands are: PROTECTON, PROTECTOFF, MAINTENANCEON, MAINTENANCEOFF
    NOTE: AG must be in AUTO mode before starting this test
    '''
    logger.info("mode_transition_test_legacyCommands")

    # Define transitions as (command, expected_mode, description)
    transitions = [
        (   "MAINTENANCEON",   ag_info.AG_MODE.SERVICE,    "AUTO -> SERVICE"   ),
        (   "MAINTENANCEOFF",  ag_info.AG_MODE.MANUAL,     "SERVICE -> MANUAL" ),
        (   "MAINTENANCEON",   ag_info.AG_MODE.SERVICE,    "MANUAL -> SERVICE" ),
        (   "PROTECTON",       ag_info.AG_MODE.AUTO,       "SERVICE -> AUTO"   ),
        (   "PROTECTOFF",      ag_info.AG_MODE.MANUAL,     "AUTO -> MANUAL"    ),
        (   "PROTECTON",       ag_info.AG_MODE.AUTO,       "MANUAL -> AUTO"    ),
    ]
    
    for command, expected_mode, description in transitions:
        ag_state = await test_command(ble_obj, command)
        result = ag_state.ag_state_check(expected_mode, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
        
        if not result[0]:
            logger.error(f"ERROR in {command} ({description}): {result[1]}")
            return False
        logger.info(f"{description} passed")
    
    return True

# --------------------------- Tests 3 ------------------------------------------------------

async def mode_transition_test_newCommands(ble_obj: ble_manager.BLEManager) -> bool:
    """
    Mode transition tests on AG using commnds of AG 3.0
    
    Test 3:
    Commands are: SETMODEAUTOMATIC, SETMODEMANUAL, SETMODESERVICE
    """
    logger.info("mode_transition_test_newCommands")
    
    transitions = [
        ("SETMODESERVICE",      ag_info.AG_MODE.SERVICE,    "AUTO -> SERVICE"   ),
        ("SETMODEMANUAL",       ag_info.AG_MODE.MANUAL,     "SERVICE -> MANUAL" ),
        ("SETMODESERVICE",      ag_info.AG_MODE.SERVICE,    "MANUAL -> SERVICE" ),
        ("SETMODEAUTOMATIC",    ag_info.AG_MODE.AUTO,       "SERVICE -> AUTO"   ),
        ("SETMODEMANUAL",       ag_info.AG_MODE.MANUAL,     "AUTO -> MANUAL"    ),
        ("SETMODEAUTOMATIC",    ag_info.AG_MODE.AUTO,       "MANUAL -> AUTO"    ),
    ]
    
    for command, expected_mode, description in transitions:
        ag_state = await test_command(ble_obj, command)
        result = ag_state.ag_state_check(expected_mode, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
        if not result[0]:
            logger.error(f"ERROR in {command} ({description}): {result[1]}")
            return False
        logger.info(f"{description} passed")

    return True

# --------------------------- Tests 4 ------------------------------------------------------

async def actuator_command_test_all_modes(ble_obj: ble_manager.BLEManager) -> bool:
    """Test actuator commands (RELAY, SIREN) across all modes"""
    logger.info("actuator_command_test_all_modes")
    
    # (mode, mode_command)
    MODE_COMMANDS = {
        ag_info.AG_MODE.MANUAL: "SETMODEMANUAL",
        ag_info.AG_MODE.AUTO: "SETMODEAUTOMATIC",
        ag_info.AG_MODE.SERVICE: "SETMODESERVICE",
    }
    
    # (cmd, relay_state, siren_state)
    ACTUATOR_TESTS = [
        ("RELAYON",
         lambda m: ag_info.AG_STATE.ON if m != ag_info.AG_MODE.SERVICE else ag_info.AG_STATE.OFF,
         ag_info.AG_STATE.OFF),

        ("SRNON", 
         lambda m: ag_info.AG_STATE.ON if m != ag_info.AG_MODE.SERVICE else ag_info.AG_STATE.OFF, 
         lambda m: ag_info.AG_STATE.ON if m != ag_info.AG_MODE.SERVICE else ag_info.AG_STATE.OFF),
   
        ("RELAYOFF", 
         ag_info.AG_STATE.OFF, 
         lambda m: ag_info.AG_STATE.ON if m != ag_info.AG_MODE.SERVICE else ag_info.AG_STATE.OFF),

        ("SRNOFF",
         ag_info.AG_STATE.OFF,
         ag_info.AG_STATE.OFF),
    ]
    
    for mode, mode_cmd in MODE_COMMANDS.items():
        logger.info(f"Testing mode: {mode}")
        ag_state = await test_command(ble_obj, mode_cmd) # switch to `mode_cmd` mode
        
        for cmd, relay_state, siren_state in ACTUATOR_TESTS:
            ag_state = await test_command(ble_obj, cmd)
            expected_relay = relay_state(mode) if callable(relay_state) else relay_state
            expected_siren = siren_state(mode) if callable(siren_state) else siren_state
            
            result = ag_state.ag_state_check(mode, expected_relay, expected_siren) # type: ignore
            if not result[0]:
                logger.error(f"ERROR: {mode_cmd} -> {cmd}: {result[1]}")
                return False
            logger.info(f"{cmd} passed")
    
    return True

# --------------------------- Tests 5 ------------------------------------------------------

async def ag_auto_mode_tests(ble_obj: ble_manager.BLEManager) -> bool:
    '''
    Complete AUTO mode test suite with theft detection scenarios

    Function to completely test the AUTO mode of AG.
    Following tests will be performed.

    1. Automatic theft detection tests should work
        1.1. 3 CHARGEOFF
        1.2. 1 CHARGEOFF + BLE Disconnect
        1.3. 2 CHAGEOFF + BLE Disconnect
        1.4. SIM Remove
        NOTE: Verify actuator trigger reason is being passed
    '''
    logger.info("="*50)
    logger.info("Starting AUTO MODE comprehensive tests")
    logger.info("="*50)
    
    test_suite = [
        (auto_theft_detect, "Theft Detection Tests"),
        (auto_theft_dont_detect, "Theft Don't detect Tests"),
    ]
    
    for test_func, test_name in test_suite:
        logger.info(f"--- Running: {test_name} ---")
        try:
            result = await test_func(ble_obj)
            status = "PASSED" if result else "FAILED"
            logger.info(f"{status}: {test_name}")
            if not result:
                return False
        except Exception as e:
            logger.error(f"EXCEPTION in {test_name}: {str(e)}")
            return False
    
    logger.info("="*50)
    logger.info("AUTO MODE tests completed successfully")
    logger.info("="*50)
    return True

# --------------------------- Tests 6 ------------------------------------------------------

async def ag_manual_mode_tests(ble_obj: ble_manager.BLEManager) -> bool:
    '''
    Complete MANUAL mode test suite

    Function to completely test the MANUAL mode of AG.
    Following tests will be performed.

    1. Automatic theft detection tests - Expected Resutlt (Should FAIL)
    2. Automatic theft don't detect tests - Expected Result (Should PASS)
    2. All actuator commands must run (Already verified in TEST 4)
    '''
    logger.info("="*50)
    logger.info("Starting MANUAL MODE comprehensive tests")
    logger.info("="*50)
    
    test_suite = [
        (auto_theft_detect, "Theft Detection Tests"),
        (auto_theft_dont_detect, "Theft Don't detect Tests"),
    ]
    
    for test_func, test_name in test_suite:
        logger.info(f"--- Running: {test_name} ---")
        try:
            result = await test_func(ble_obj)
            status = "PASSED" if result else "FAILED"
            logger.info(f"{status}: {test_name}")
            if not result:
                return False
        except Exception as e:
            logger.error(f"EXCEPTION in {test_name}: {str(e)}")
            return False
    
    logger.info("="*50)
    logger.info("AUTO MODE tests completed successfully")
    logger.info("="*50)
    return True

# --------------------------- Tests 7 ------------------------------------------------------

async def ag_service_mode_tests(ble_obj: ble_manager.BLEManager) -> bool:
    '''
    `SERVICE` Mode complete test

    1. No command other than "MODE change comand" shold execute
    2. Theft Detection Tests: Should Fail
    3. 
    '''
    return True

# --------------------------- Tests 8 ------------------------------------------------------
#DONE BY MAHAK

async def ag_stress_test(ble_obj: ble_manager.BLEManager) -> bool:
    '''
    Stress Test: Send 50+ commands at high frequency. Ensure no BLE crash, no reset, no state corruption
    '''
    logger.info("=" * 50)
    logger.info("Starting AG STRESS TEST")
    logger.info("=" * 50)

    commands = ["SETMODEAUTOMATIC", "SETMODEMANUAL", "SETMODESERVICE", "RELAYON",
               "RELAYOFF", "SRNON", "SRNOFF",
               ]
    
    total_command = 60
    delay = 0.05  # 50 ms

    try:
        logger.info("Setting state before stress test")
        await set_ag_states(ble_obj, mode="AUTO", relay="OFF", siren="OFF")

        for i in range(total_command):
            cmd = commands[i % len(commands)]
            logger.debug(f"Stress [{i+1}/{total_command}] -> {cmd}")

            ag_state = await test_command(ble_obj, cmd)

            # Every 10 commands, verify AG is still responsive
            if i % 10 == 0:
                alive_state = await test_command(ble_obj, "GETINFO")
                if not alive_state:
                    logger.error("AG not responding during stress test")
                    return False

            await asyncio.sleep(delay)

        logger.info("Validating AG state after stress test")
        final_state = await test_command(ble_obj, "GETINFO")

        # Validate final state 
        valid_modes = { 
            ag_info.AG_MODE.AUTO,
            ag_info.AG_MODE.MANUAL, 
            ag_info.AG_MODE.SERVICE,
        }

        if final_state.mode not in valid_modes:
            logger.error(f"Invalid mode after stress test: {final_state.mode}")
            return False
        
        if final_state.relay not in (ag_info.AG_STATE.ON, ag_info.AG_STATE.OFF):
            logger.error("Invalid relay state after stress test")
            return False

        if final_state.siren not in (ag_info.AG_STATE.ON, ag_info.AG_STATE.OFF):
            logger.error("Invalid siren state after stress test")
            return False

    except asyncio.TimeoutError:
        logger.error("Stress test failed due to timeout", exc_info=True)
        return False
    except Exception as e:
        logger.error(f"Stress test failed: {e}", exc_info=True)
        return False

    logger.info("=" * 50)
    logger.info("AG STRESS TEST PASSED")
    logger.info("=" * 50)
    return True

# --------------------------- Tests Functions End ------------------------------------------
# ------------------------------------------------------------------------------------------

# ------------------------------------------------------------------------------------------
# --------------------------- AUTO MODE THEFT DETECTION SCENARIOS END ----------------------

async def auto_theft_detect(ble_obj: ble_manager.BLEManager) -> bool:
    """AUTO mode: Theft detection positive scenarios"""
    logger.info("AUTO mode: Theft detection tests")
    
    test_scenarios = [
        ("3 CHARGEOFF Test", auto_3_Chargeoff_test(ble_obj, cmdModeChange=None)),
        ("1 CHARGEOFF + BLE Disconnect", auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=False, cmdModeChange=None)),
        ("2 CHARGEOFF + BLE Disconnect", auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=True, cmdModeChange=None)),
    ]
    
    # Execute sequentially (can't parallelize due to device state dependencies)
    for test_name, test_coro in test_scenarios:
        result = ""
        try:
            result = await test_coro
        except Exception as e:
            print(e)
            raise
        
        if not result:
            logger.error(f"{test_name} Failed")
            return False
        logger.info(f"{test_name} Passed")
    
    return True


async def auto_theft_dont_detect(ble_obj: ble_manager.BLEManager) -> bool:
    """AUTO mode: Theft detection negative scenarios (should NOT trigger)"""
    
    test_scenarios = [
        ("2 CHARGEOFF + 1 CHARGEON within 20s", 
         auto_twoChargeoff_oneChargeon(ble_obj)),
        
        ("2 CHARGEOFF + MODE MANUAL + 3rd CHARGEOFF", 
         auto_3_Chargeoff_test(ble_obj, cmdModeChange='MANUAL')),
        
        ("2 CHARGEOFF + MODE SERVICE + 3rd CHARGEOFF", 
         auto_3_Chargeoff_test(ble_obj, cmdModeChange='SERVICE')),

        ("1 CHARGEOFF + BLE Disconnect",
         auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=False, cmdModeChange=None)),

        ("2 CHARGEOFF + BLE Disconnect",
         auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=True, cmdModeChange=None)),
        
        ("1 CHARGEOFF + MODE MANUAL + BLE Disconnect",
         auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=False, cmdModeChange='MANUAL')),

        ("2 CHARGEOFF + MODE MANUAL + BLE Disconnect",
         auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=True, cmdModeChange='MANUAL')),

        ("1 CHARGEOFF + MODE SERVICE + BLE Disconnect",
         auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=False, cmdModeChange='SERVICE')),

        ("2 CHARGEOFF + MODE SERVICE + BLE Disconnect",
         auto_x_Chargeoff_bleDisconnect_test(ble_obj, twoChargeOff=True, cmdModeChange='SERVICE')),
    ]

    for test_name, test_coro in test_scenarios:
        result = await test_coro
        if not result:
            logger.error(f"{test_name} Failed")
            return False
        logger.info(f"{test_name} Passed")

    return True

# AUTO mode Theft detect and don't detect test
async def auto_3_Chargeoff_test(ble_obj: ble_manager.BLEManager, cmdModeChange: str|None = None) -> bool:
    """3 CHARGEOFF within 20s - should trigger theft in AUTO, not in MANUAL/SERVICE"""
    logger.info(f"3 CHARGEOFF test (mode change: {cmdModeChange})")
    
    # Reset to AUTO mode
    await set_ag_states(ble_obj, mode='AUTO')
    await test_command(ble_obj, "CHARGEON")

    # Send first 2 CHARGEOFFs
    for i in range(2):
        countdown_timer(5)
        await test_command(ble_obj, "CHARGEOFF")
    
    # Change mode if requested
    expected_mode = ag_info.AG_MODE.AUTO
    if cmdModeChange:
        await set_ag_states(ble_obj, mode=cmdModeChange)
        expected_mode = {
            'MANUAL': ag_info.AG_MODE.MANUAL,
            'SERVICE': ag_info.AG_MODE.SERVICE,
        }[cmdModeChange]
    
    # Send 3rd CHARGEOFF
    countdown_timer(5)
    ag_state = await test_command(ble_obj, "CHARGEOFF")
    countdown_timer(2)
    
    # Verify result based on mode
    if cmdModeChange:
        # Should NOT trigger theft in MANUAL/SERVICE
        expected = (expected_mode, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    else:
        # SHOULD trigger theft in AUTO
        expected = (ag_info.AG_MODE.AUTO, ag_info.AG_STATE.ON, ag_info.AG_STATE.ON)
    
    result = ag_state.ag_state_check(*expected)
    if not result[0]:
        logger.error(f"Unexpected state in mode {expected_mode}: {result[1]}")
        return False
    
    return True

# AUTO mode theft detect and theft don't detect test
async def auto_x_Chargeoff_bleDisconnect_test(
    ble_obj: ble_manager.BLEManager, 
    twoChargeOff: bool = False, 
    cmdModeChange: str|None = None
) -> bool:
    '''
    Test CHARGEOFF + BLE disconnect theft detection

    Arguments:
    ble_obj:
    twoChargeOff: True, Two Chargeoff will be sent. False, One Chargeoff will be sent
    cmdModeChange: 
    '''
    chargeoff_count = 2 if twoChargeOff else 1
    logger.info(f"{chargeoff_count} CHARGEOFF + mode:{cmdModeChange} + BLE Disconnect")
    
    # Setup
    await set_ag_states(ble_obj)
    time.sleep(1)
    await ble_obj.send_command(pg.generate_healthon())
    
    # Send CHARGEOFFs
    for i in range(chargeoff_count):
        ag_state = await test_command(ble_obj, "CHARGEOFF")
        result = ag_state.ag_state_check(ag_info.AG_MODE.AUTO, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
        if not result[0]:
            logger.error(f"Invalid state after CHARGEOFF {i+1}")
            return False
    
    # Change mode if requested
    expected_state = _get_expected_state_after_disconnect(cmdModeChange)
    
    if cmdModeChange:
        await set_ag_states(ble_obj, mode=cmdModeChange)
    
    # Disconnect and reconnect
    logger.info("Disconnecting from AG")
    await ble_obj.disconnect()
    countdown_timer(2)
    await ble_obj.connect()
    
    # Verify final state
    ag_state = await test_command(ble_obj, "GETINFO")
    result = ag_state.ag_state_check(*expected_state)
    
    if not result[0]:
        logger.error(f"Unexpected state after disconnect: {result[1]}")
        return False
    
    return True

def _get_expected_state_after_disconnect(cmdModeChange):
    """Determine expected state based on mode"""
    if cmdModeChange is None:
        # AUTO mode - theft should trigger
        return (ag_info.AG_MODE.AUTO, ag_info.AG_STATE.ON, ag_info.AG_STATE.ON)
    elif cmdModeChange == 'MANUAL':
        return (ag_info.AG_MODE.MANUAL, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    elif cmdModeChange == 'SERVICE':
        return (ag_info.AG_MODE.SERVICE, ag_info.AG_STATE.OFF, ag_info.AG_STATE.OFF)
    else:
        raise ValueError(f"Unknown mode: {cmdModeChange}")


async def auto_twoChargeoff_oneChargeon(ble_obj: ble_manager.BLEManager) -> bool:
    """2 CHARGEOFF + 1 CHARGEON within 20s - should NOT trigger theft"""
    logger.info("2 CHARGEOFF + 1 CHARGEON (theft don't detect test)")
    
    await test_command(ble_obj, "CHARGEON")
    
    for _ in range(2):
        countdown_timer(5)
        await test_command(ble_obj, "CHARGEOFF")
    
    countdown_timer(5)
    ag_state = await test_command(ble_obj, "CHARGEON")
    countdown_timer(2)
    
    # Should NOT trigger theft (chargeon resets counter)
    result = ag_state.ag_state_check(
        ag_info.AG_MODE.AUTO, 
        ag_info.AG_STATE.OFF,  # Fixed: should be OFF
        ag_info.AG_STATE.OFF   # Fixed: should be OFF
    )
    
    if not result[0]:
        logger.error(f"Theft incorrectly triggered: {result[1]}")
        return False
    
    logger.info("Theft correctly NOT detected (CHARGEON resets counter)")
    return True

# --------------------------- AUTO MODE THEFT DETECTION SCENARIOS END ----------------------
# ------------------------------------------------------------------------------------------

# ------------------------------------------------------------------------------------------
# --------------------------- HELPER FUNCTIONS START ---------------------------------------

def countdown_timer(seconds):
    """Waits for :seconds: secs and shows timer also on the screen"""
    logger.info(f"countdown for {seconds} s")
    while seconds > 0:
        mins, secs = divmod(seconds, 60)
        timer = f'{mins:02d}:{secs:02d}'
        print(timer, end='\r')  # Overwrites the same line
        time.sleep(1)
        seconds -= 1


async def test_command(ble_obj: ble_manager.BLEManager, command: str) -> ag_info.AG_CLASS:
    """Sends command and retrieves AG state with error handling"""
    try:
        if command.upper() == "CHARGEON":
            await asyncio.wait_for(ble_obj.send_command(pg.generate_healthon()), timeout=5)
        else:
            await asyncio.wait_for(ble_obj.send_command(pg.generate_command_packet(command)), timeout=5)

        await asyncio.wait_for(ble_obj.send_command(pg.generate_command_packet("GETINFO")), timeout=5)
        response = ble_obj.get_response()
        if not response:
            raise ValueError(f"Empty response received for command: {command}")
        return pg.parse_info_response(response)
    except asyncio.TimeoutError:
        logger.error(f"Timeout while executing command: {command}")
        raise


async def set_ag_states(
    ble_obj: ble_manager.BLEManager, 
    mode: str = 'AUTO', 
    relay: str = 'OFF', 
    siren: str = 'OFF'
) -> bool:
    """Set AG to desired state atomically"""
    
    mode = mode.upper()
    relay = relay.upper()
    siren = siren.upper()

    # Mode configuration mappings
    MODE_CONFIG = {
        'AUTO': ("SETMODEAUTOMATIC", ag_info.AG_MODE.AUTO),
        'AUTOMATIC': ("SETMODEAUTOMATIC", ag_info.AG_MODE.AUTO),
        'MANUAL': ("SETMODEMANUAL", ag_info.AG_MODE.MANUAL),
        'SERVICE': ("SETMODESERVICE", ag_info.AG_MODE.SERVICE),
    }
    
    # State configuration mappings
    STATE_CONFIG = {
        'ON': ("ON", ag_info.AG_STATE.ON),
        'OFF': ("OFF", ag_info.AG_STATE.OFF),
    }

    # Validate and get configs
    try:
        mode_cmd, ag_mode = MODE_CONFIG[mode]
        relay_cmd = f"RELAY{STATE_CONFIG[relay][0]}"
        ag_relay_state = STATE_CONFIG[relay][1]
        siren_cmd = f"SRN{STATE_CONFIG[siren][0]}"
        ag_siren_state = STATE_CONFIG[siren][1]
    except KeyError as e:
        raise ValueError(f"Invalid state parameter: {e}")
    
    # Execute state changes
    state_changes = [
        (mode_cmd, {"mode": ag_mode}),
        (relay_cmd, {"relay": ag_relay_state}),
        (siren_cmd, {"siren": ag_siren_state}),
    ]
    
    for cmd, expected_state in state_changes:
        ag_state = await test_command(ble_obj, cmd)
        result = ag_state.ag_state_check(**expected_state)
        if not result[0]:
            raise RuntimeError(f"Failed to execute {cmd}: {result[1]}")
    
    logger.info(f"AG state set: mode:{mode} relay:{relay} siren:{siren}")
    return True

# --------------------------- HELPER FUNCTIONS END -----------------------------------------
# ------------------------------------------------------------------------------------------