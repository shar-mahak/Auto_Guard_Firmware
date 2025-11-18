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

    result = await all_tests.actuator_command_test_all_modes(ble_obj)
    if result:
        logger.info("AG actuator commands Passed.")
    else:
        logger.info("AG actuator commands Failed.")

    # AG AUTO mode tests
    result = await all_tests.ag_auto_mode_tests(ble_obj)
    if result:
        logger.info("AG AUTO mode all tests passed")
    else:
        logger.info("AG AUTO mode tests failed")

    # AG MANUAL mode tests
    result = await all_tests.ag_manual_mode_tests(ble_obj)
    if result:
        logger.info("AG MANUAL mode all tests passed")
    else:
        logger.info("AG MANUAL mode tests failed")

    # AG Service mode tests
    result = await all_tests.ag_service_mdoe_tests(ble_obj)
    if result:
        logger.info("AG SERVICE mode all tests passed")
    else:
        logger.info("AG SERVICE mode tests failed")

    await ble_obj.disconnect()


if __name__ == "__main__":

    asyncio.run(main(ble_obj))