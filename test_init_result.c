#include <stdio.h>
#include <stdbool.h>

// Test the new device initialization result structure
typedef struct {
    bool storage_init_failed;
    bool terminal_info_init_failed;
    bool peripheral_info_init_failed;
    bool watchdog_init_failed;
    bool pwm_init_failed;
    bool event_notify_init_failed;
    bool relay_manager_init_failed;
    bool siren_manager_init_failed;
    bool relay_callbacks_failed;
    bool siren_callbacks_failed;
    bool ble_manager_init_failed;
    bool gatt_service_init_failed;
    bool relay_commands_init_failed;
    bool mac_commands_init_failed;
} device_init_status_t;

typedef struct {
    bool success;
    device_init_status_t failed_modules;
    int total_failures;
} device_init_result_t;

const char* device_manager_get_failed_modules(device_init_result_t result)
{
    static char failed_list[512] = {0};
    int pos = 0;
    
    failed_list[0] = '\0';
    
    if (result.failed_modules.storage_init_failed) {
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "Storage");
    }
    if (result.failed_modules.terminal_info_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "TerminalInfo");
    }
    if (result.failed_modules.peripheral_info_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "PeripheralInfo");
    }
    if (result.failed_modules.watchdog_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "Watchdog");
    }
    if (result.failed_modules.pwm_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "PWM");
    }
    if (result.failed_modules.event_notify_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "EventNotify");
    }
    if (result.failed_modules.relay_manager_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "RelayManager");
    }
    if (result.failed_modules.siren_manager_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "SirenManager");
    }
    if (result.failed_modules.relay_callbacks_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "RelayCallbacks");
    }
    if (result.failed_modules.siren_callbacks_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "SirenCallbacks");
    }
    if (result.failed_modules.ble_manager_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "BLEManager");
    }
    if (result.failed_modules.gatt_service_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "GATTService");
    }
    if (result.failed_modules.relay_commands_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "RelayCommands");
    }
    if (result.failed_modules.mac_commands_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "MACCommands");
    }
    
    if (pos == 0) {
        return "None";
    }
    
    return failed_list;
}

int main() {
    printf("=== Device Manager Initialization Result Test ===\n\n");
    
    // Test 1: All modules successful
    device_init_result_t result1 = {0};
    result1.success = true;
    result1.total_failures = 0;
    
    printf("Test 1 - All modules successful:\n");
    printf("  Success: %s\n", result1.success ? "true" : "false");
    printf("  Total failures: %d\n", result1.total_failures);
    printf("  Failed modules: %s\n\n", device_manager_get_failed_modules(result1));
    
    // Test 2: Some non-critical modules failed
    device_init_result_t result2 = {0};
    result2.success = true;  // Still successful because no critical modules failed
    result2.total_failures = 3;
    result2.failed_modules.storage_init_failed = true;
    result2.failed_modules.watchdog_init_failed = true;
    result2.failed_modules.pwm_init_failed = true;
    
    printf("Test 2 - Non-critical modules failed:\n");
    printf("  Success: %s\n", result2.success ? "true" : "false");
    printf("  Total failures: %d\n", result2.total_failures);
    printf("  Failed modules: %s\n\n", device_manager_get_failed_modules(result2));
    
    // Test 3: Critical modules failed
    device_init_result_t result3 = {0};
    result3.success = false;  // Failed because critical modules failed
    result3.total_failures = 4;
    result3.failed_modules.terminal_info_init_failed = true;
    result3.failed_modules.ble_manager_init_failed = true;
    result3.failed_modules.relay_manager_init_failed = true;
    result3.failed_modules.gatt_service_init_failed = true;
    
    printf("Test 3 - Critical modules failed:\n");
    printf("  Success: %s\n", result3.success ? "true" : "false");
    printf("  Total failures: %d\n", result3.total_failures);
    printf("  Failed modules: %s\n\n", device_manager_get_failed_modules(result3));
    
    // Test 4: Mixed critical and non-critical failures
    device_init_result_t result4 = {0};
    result4.success = false;  // Failed because critical modules failed
    result4.total_failures = 6;
    result4.failed_modules.storage_init_failed = true;           // Non-critical
    result4.failed_modules.terminal_info_init_failed = true;     // Critical
    result4.failed_modules.watchdog_init_failed = true;          // Non-critical
    result4.failed_modules.ble_manager_init_failed = true;       // Critical
    result4.failed_modules.pwm_init_failed = true;               // Non-critical
    result4.failed_modules.relay_commands_init_failed = true;    // Non-critical
    
    printf("Test 4 - Mixed critical and non-critical failures:\n");
    printf("  Success: %s\n", result4.success ? "true" : "false");
    printf("  Total failures: %d\n", result4.total_failures);
    printf("  Failed modules: %s\n\n", device_manager_get_failed_modules(result4));
    
    printf("=== Test Complete ===\n");
    return 0;
}
