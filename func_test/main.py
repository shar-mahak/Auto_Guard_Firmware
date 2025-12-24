import asyncio
import logging
import logger_setup
logger_setup.setup_logging()
logger = logging.getLogger(__name__)

import ble_manager
import packet_generator as pg
import ag_info
import all_tests


# Change Configurations later
TARGET_MAC = logger_setup.TestConfig.TARGET_MAC

ag_info.AG.ag_mac = TARGET_MAC
ble_obj = ble_manager.BLEManager(TARGET_MAC)


async def run_all_tests(ble_obj: ble_manager.BLEManager) -> dict:
    """Run all tests and return aggregated results"""
    tests = [
        ("AG Default Mode", all_tests.ag_default_mode_test),
        ("Mode Transition Legacy", all_tests.mode_transition_test_legacyCommands),
        ("Mode Transition New", all_tests.mode_transition_test_newCommands),
        ("Actuator Commands", all_tests.actuator_command_test_all_modes),
        ("AG Auto Mode", all_tests.ag_auto_mode_tests),
        ("AG Manual Mode", all_tests.ag_manual_mode_tests),
        ("AG Service Mode", all_tests.ag_service_mode_tests),
        ("AG Stress Test", all_tests.ag_stress_test),
    ]
    
    results = {}
    for test_name, test_func in tests:
        start_time = asyncio.get_event_loop().time()
        try:
            result = await test_func(ble_obj)
            execution_time = asyncio.get_event_loop().time() - start_time
            
            results[test_name] = {
                "passed": result,
                "execution_time": execution_time,
                "error": None
            }
            
            status = "PASSED" if result else "FAILED"
            logger.info(f"{test_name}: {status} ({execution_time:.2f}s)")
            
        except Exception as e:
            logger.error(f"{test_name}: EXCEPTION - {e}", exc_info=True)
            results[test_name] = {
                "passed": False,
                "execution_time": asyncio.get_event_loop().time() - start_time,
                "error": str(e)
            }
    
    return results

def generate_test_report(results: dict):
    """Generate JSON and summary report"""
    import json
    from datetime import datetime
    
    report = {
        "timestamp": datetime.now().isoformat(),
        "target_mac": TARGET_MAC,
        "total_tests": len(results),
        "passed": sum(1 for r in results.values() if r["passed"]),
        "failed": sum(1 for r in results.values() if not r["passed"]),
        "tests": results
    }
    
    # Save JSON report
    with open(f"test_report_{datetime.now().strftime('%Y%m%d_%H%M%S')}.json", "w") as f:
        json.dump(report, f, indent=2)
    
    logger.info(f"{'='*50}")
    logger.info(f"Test Summary: {report['passed']}/{report['total_tests']} passed")
    logger.info(f"{'='*50}")


async def main(ble_obj: ble_manager.BLEManager):
    test_results = {}
    
    try:
        await ble_obj.connect()
        await ble_obj.send_command(pg.generate_healthon())
        await all_tests.set_ag_states(ble_obj)
        
        # Run tests and collect results
        test_results = await run_all_tests(ble_obj)
        
    except asyncio.TimeoutError:
        logger.error("Test execution timed out")
    except Exception as e:
        logger.error(f"Critical error during test execution: {e}", exc_info=True)
    finally:
        try:
            await ble_obj.disconnect()
        except Exception as e:
            logger.error(f"Error during disconnect: {e}")
        
        # Generate test report
        generate_test_report(test_results)


if __name__ == "__main__":

    asyncio.run(main(ble_obj))