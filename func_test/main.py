import asyncio
import logging
# Logger configuration
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(name)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)

import ble_manager
import packet_generator as pg
import cmd_list
import sys
import ag_info
import all_tests


TARGET_MAC = "C8:04:8F:D9:85:BE"

ag_info.AG_OBJ.set_ag_mac(TARGET_MAC)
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
    # await all_tests.set_ag_states(ble_obj)

    # Test starts here
    result = await all_tests.test_mode_change_commands(ble_obj)
    if result:
        logger.info("Mode change commands Passed !")

    result = await all_tests.basic_command_test(ble_obj)
    if result:
        logger.info("Basic command test Passed !")

    result = await all_tests.scenario_a(ble_obj)
    if result:
        logger.info("Scenario A: 3 CHARGEOFFs | Testing: Passed")
    
    result = await all_tests.scenario_b(ble_obj)
    if result:
        logger.info("Scenario A: 1 CHARGEOFF + BLE Disconnect | Testing: Passed")

    await ble_obj.disconnect()


if __name__ == "__main__":
    # if sys.argv[1] == '-i':
    #     asyncio.run(main(ble_obj, True))

    asyncio.run(main(ble_obj))