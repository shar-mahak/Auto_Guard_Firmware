import asyncio
import logging
# Logger configuration
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(name)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)

import ble_manager
import packet_generator as pg
import ag_info
import all_tests


TARGET_MAC = "C8:04:8F:D9:85:BE"

ag_info.AG_OBJ.ag_mac = TARGET_MAC
ble_obj = ble_manager.BLEManager(TARGET_MAC)


async def main(ble_obj: ble_manager.BLEManager):
    """
    Parameters:
    ble_obj : object for managing the target BLE device
    interactive_mode : Waits for taking input string of command to send to BLE device 
    """
    await ble_obj.connect()

    await ble_obj.send_command(pg.generate_command_packet("CHARGEON"))

    # Fow now Only 
    await all_tests.set_ag_states(ble_obj)

    # Test starts here
    result = await all_tests.ag_default_mode_test(ble_obj)
    if result:
        logger.info("AG Default mode test passed.")
    else:
        logger.info("AG Default mode test Failed.")

    result = await all_tests.mode_transition_test_legacyCommands(ble_obj)
    if result:
        logger.info(f"AG Mode change commands (legacy) passed.")
    else:
        logger.info(f"AG Mode change commands (legacy) Failed.")

    result = await all_tests.mode_transition_test_newCommands(ble_obj)
    if result:
        logger.info("AG Mode change commands (new) passed.")
    else:
        logger.info("AG Mode change commands (new) Failed.")

    # # Test starts here
    # # result = await all_tests.test_scenario_1(ble_obj)
    # # if result:
    # #     logger.info("test_scenario_1: 3 CHARGEOFFs | Testing: Passed")
    
    # # result = await all_tests.test_scenario_2(ble_obj)
    # # if result:
    # #     logger.info("test_scenario_2: 1 CHARGEOFF + BLE Disconnect | Testing: Passed")

    # # result = await all_tests.test_scenario_3(ble_obj)
    # # if result:
    # #     logger.info("test_scenario_3: 2 CHARGEOFF + BLE Disconnect | Testing: Passed")

    # result = await all_tests.test_scenario_4(ble_obj)
    # if result:
    #     logger.info("test_scenario_4: 1 CHARGEOFF and then change MODE to MANUAL, SERVICE, then disconnect | Test: Passed")

    # result = await all_tests.test_scenario_5(ble_obj)
    # if result:
    #     logger.info("test_scenario_5 : 2 CHARGEOFFs befor MODE change to MANUAL, SERVICE, then send 3rd CHARGEOFF | Test: Passed")

    await ble_obj.disconnect()


if __name__ == "__main__":
    # if sys.argv[1] == '-i':
    #     asyncio.run(main(ble_obj, True))

    asyncio.run(main(ble_obj))