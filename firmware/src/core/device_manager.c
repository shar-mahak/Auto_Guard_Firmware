#include "core/device_manager.h"
#include "communication/ble_manager.h"
#include "hardware/watchdog.h"
#include "management/storage.h"
#include "core/terminal_info.h"
#include "core/peripheral_info.h"
#include "core/version_api.h"
// mode_manager removed - mode management now in terminal_info
#include "management/event_notify_manager.h"
#include "management/relay_manager.h"
#include "management/siren_manager.h"
#include "communication/gatt_svc.h"
#include "command/cmd_siron.h"
#include "command/cmd_relay.h"
#include "command/cmd_mac.h"
#include "hardware/pwm.h"
#include "hardware/adc.h"
#include "hardware/led_manager.h"
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <string.h>
#include <stdio.h>

LOG_MODULE_REGISTER(device_manager, LOG_LEVEL_INF);

// Static variables
static device_state_t current_state = DEVICE_STATE_INITIALIZING;
// Configuration is now accessed directly from terminal_info.runtime.device_manager_settings
static uint32_t start_time_ms = 0;
static bool device_initialized = false;
static uint32_t last_status_print_time = 0;
static uint32_t last_adc_read_time = 0;

// Configuration is now managed through terminal_info.runtime.device_manager_settings

// Dynamic BLE name generation moved to BLE manager

// Device manager no longer handles BLE callbacks - BLE manager is self-contained

device_init_result_t device_manager_init(void)
{
    if (device_initialized) {
        LOG_WRN("DM: ALREADY INIT");
        device_init_result_t result = {0};
        result.success = true;
        return result;
    }

    // Configuration is now accessed directly from terminal_info.runtime.device_manager_settings
    extern terminal_info_t terminal_info;
    current_state = DEVICE_STATE_INITIALIZING;

    LOG_INF("DM: INIT");

    // Initialize result structure
    device_init_result_t result = {0};
    result.success = true;
    result.total_failures = 0;
    int err;

    // Step 1: Initialize storage (non-critical)
    err = storage_init();
    if (err) {
        LOG_WRN("DM: STORAGE INIT FAIL (%d) - using defaults", err);
        result.failed_modules.storage_init_failed = true;
        result.total_failures++;
    }
    
    // Step 2: Initialize terminal_info (CRITICAL - must succeed)
    err = terminal_info_init();
    if (err) {
        LOG_ERR("DM: TERMINAL INFO INIT FAIL (%d)", err);
        result.failed_modules.terminal_info_init_failed = true;
        result.total_failures++;
        result.success = false;
    }

    // Step 3: Initialize peripheral info (non-critical)
    err = peripheral_info_init();
    if (err) {
        LOG_ERR("DM: PERIPHERAL INFO FAIL (%d)", err);
        result.failed_modules.peripheral_info_init_failed = true;
        result.total_failures++;
    }

    // Step 4: Initialize watchdog (non-critical)
    if (terminal_info.runtime.device_manager_settings.enable_watchdog && watchdog_is_supported()) {
        err = watchdog_init();
        if (err) {
            LOG_ERR("DM: WATCHDOG INIT FAIL (%d)", err);
            result.failed_modules.watchdog_init_failed = true;
            result.total_failures++;
        } else {
            err = watchdog_enable();
            if (err) {
                LOG_ERR("DM: WATCHDOG ENABLE FAIL (%d)", err);
                result.failed_modules.watchdog_init_failed = true;
                result.total_failures++;
            } else {
                // Feed the watchdog immediately after enabling
                err = watchdog_feed();
                if (err) {
                    LOG_ERR("DM: WATCHDOG FEED FAIL (%d)", err);
                }
            }
        }
    } else if (terminal_info.runtime.device_manager_settings.enable_watchdog) {
        LOG_WRN("DM: WATCHDOG NOT SUPPORTED");
    }

    // Step 5: Initialize PWM (non-critical)
    err = pwm_init();
    if (err) {
        LOG_ERR("DM: PWM FAIL (%d)", err);
        result.failed_modules.pwm_init_failed = true;
        result.total_failures++;
    }

    // Step 6: Initialize ADC (CRITICAL for voltage monitoring)
    err = adc_init();
    if (err) {
        LOG_ERR("DM: ADC FAIL (%d)", err);
        result.failed_modules.adc_init_failed = true;
        result.total_failures++;
        result.success = false;
    }

    // Step 6.5: Initialize LED manager (non-critical)
    err = led_manager_init();
    if (err) {
        LOG_ERR("DM: LED MANAGER FAIL (%d)", err);
        result.failed_modules.led_init_failed = true;
        result.total_failures++;
    }

    // Step 7: Initialize event notify manager (CRITICAL for auto relay functionality)
    err = event_notify_manager_init();
    if (err) {
        LOG_ERR("DM: EVENT NOTIFY FAIL (%d)", err);
        result.failed_modules.event_notify_init_failed = true;
        result.total_failures++;
        result.success = false;
    }

    // Step 8: Initialize relay manager (CRITICAL for relay functionality)
    err = relay_init();
    if (err) {
        LOG_ERR("DM: RELAY MANAGER FAIL (%d)", err);
        result.failed_modules.relay_manager_init_failed = true;
        result.total_failures++;
        result.success = false;
    }

    // Step 9: Initialize siren manager (CRITICAL for siren functionality)
    err = siren_manager_init();
    if (err) {
        LOG_ERR("DM: SIREN MANAGER FAIL (%d)", err);
        result.failed_modules.siren_manager_init_failed = true;
        result.total_failures++;
        result.success = false;
    }

    // Step 10: Register callbacks (CRITICAL for auto relay functionality)
    err = event_notify_manager_register_relay_callbacks(relay_turn_on, relay_turn_off);
    if (err) {
        LOG_ERR("DM: RELAY CALLBACKS FAIL (%d)", err);
        result.failed_modules.relay_callbacks_failed = true;
        result.total_failures++;
        result.success = false;
    }

    err = event_notify_manager_register_siren_callbacks(siren_manager_turn_on, siren_manager_turn_off_callback);
    if (err) {
        LOG_ERR("DM: SIREN CALLBACKS FAIL (%d)", err);
        result.failed_modules.siren_callbacks_failed = true;
        result.total_failures++;
        result.success = false;
    }

    // Step 11: Initialize BLE manager (CRITICAL for communication)
    err = ble_manager_init();
    if (err) {
        LOG_ERR("DM: BLE MANAGER FAIL (%d)", err);
        result.failed_modules.ble_manager_init_failed = true;
        result.total_failures++;
        result.success = false;
    }

    // Step 12: Initialize GATT service (CRITICAL for BLE communication)
    err = gatt_svc_init();
    if (err) {
        LOG_ERR("DM: GATT SERVICE FAIL (%d)", err);
        result.failed_modules.gatt_service_init_failed = true;
        result.total_failures++;
        result.success = false;
    }

    // Step 13: Initialize command handlers (non-critical)
    cmd_siron_init();
    
    err = cmd_relay_init();
    if (err) {
        LOG_ERR("DM: RELAY COMMANDS FAIL (%d)", err);
        result.failed_modules.relay_commands_init_failed = true;
        result.total_failures++;
    }
    
    err = cmd_mac_init();
    if (err) {
        LOG_ERR("DM: MAC COMMANDS FAIL (%d)", err);
        result.failed_modules.mac_commands_init_failed = true;
        result.total_failures++;
    }
    
    device_initialized = true;
    current_state = DEVICE_STATE_READY;
    start_time_ms = k_uptime_get();
    
    // Feed watchdog after initialization is complete
    if (terminal_info.runtime.device_manager_settings.enable_watchdog && watchdog_is_supported()) {
        err = watchdog_feed();
        if (err) {
            LOG_ERR("DM: WATCHDOG POST-FEED FAIL (%d)", err);
        }
    }
    
    // Print version information
    firmware_version_print();
    
    // Print terminal info status after full initialization
    device_manager_print_status();
    
    // Log final result
    if (result.success) {
        LOG_INF("DM: READY - ALL MODULES INITIALIZED");
    } else {
        LOG_WRN("DM: READY - %d MODULES FAILED: %s", result.total_failures, device_manager_get_failed_modules(result));
    }
    
    return result;
}

int device_manager_start(void)
{
    if (!device_initialized) {
        LOG_ERR("DM: NOT INIT");
        return -ENOTSUP;
    }

    if (current_state != DEVICE_STATE_READY) {
        LOG_ERR("DM: NOT READY (%d)", current_state);
        return -EINVAL;
    }

    // Start BLE advertising
    int err = ble_manager_start_advertising();
    if (err) {
        LOG_ERR("BLE Advertising: FAILED (%d)", err);
        return err;
    }

    current_state = DEVICE_STATE_RUNNING;
    LOG_INF("DM: STARTED");
    return 0;
}

int device_manager_stop(void)
{
    if (!device_initialized) {
        LOG_ERR("DM: NOT INIT");
        return -ENOTSUP;
    }

    // Stop BLE advertising
    ble_manager_stop_advertising();

    // Disable watchdog
    if (terminal_info.runtime.device_manager_settings.enable_watchdog && watchdog_is_supported()) {
        watchdog_disable();
    }

    current_state = DEVICE_STATE_SHUTDOWN;
    LOG_INF("DM: STOPPED");
    return 0;
}

device_state_t device_manager_get_state(void)
{
    return current_state;
}

void device_manager_process(void)
{
    if (!device_initialized || current_state != DEVICE_STATE_RUNNING) {
        return;
    }

    int err;

    uint32_t current_time = k_uptime_get();


    // Process event notify manager (centralized event processing)
    event_notify_manager_process_auto_logic();
        
    // Process siren manager (2-minute timer only)
    siren_manager_process_auto_logic();

    // Update ADC readings at configured interval
    if (current_time - last_adc_read_time >= terminal_info.runtime.adc_settings.reading_interval_ms) {
        err = adc_update_terminal_info();
        if (err) {
            LOG_ERR("ADC: UPDATE FAIL (%d)", err);
        } else {
            // Update LEDs after ADC reading (Red LED based on power voltage)
            led_manager_update();
        }
        last_adc_read_time = current_time;
    }

    // Print comprehensive status at configured interval
    if (terminal_info.runtime.device_manager_settings.enable_periodic_status && 
        current_time - last_status_print_time >= terminal_info.runtime.device_manager_settings.status_print_interval_ms) {
        device_manager_print_status();
        last_status_print_time = current_time;
    }

    // Feed the watchdog to prevent system reset
    if (terminal_info.runtime.device_manager_settings.enable_watchdog && watchdog_is_supported()) {
        err = watchdog_feed();
        if (err) {
            LOG_ERR("WD: FEED FAIL (%d)", err);
        }
    }
}

uint32_t device_manager_get_uptime_ms(void)
{
    if (!device_initialized) {
        return 0;
    }
    return k_uptime_get() - start_time_ms;
}

bool device_manager_is_ready(void)
{
    return device_initialized && current_state == DEVICE_STATE_RUNNING;
}

// Removed unused device_manager_update_device_name function

void device_manager_print_status(void)
{
    if (!device_initialized) {
        LOG_ERR("Device manager not initialized");
        return;
    }

    // Use global terminal_info configuration
    extern peripheral_info_t peripheral_info;
    
     // Device Mode
    const char* mode_str = "UNK";
    switch (terminal_info.config.mode_settings.mode) {
        case 0: mode_str = "MAN"; break;
        case 1: mode_str = "AUTO"; break;
        case 2: mode_str = "SVC"; break;
    }
    
    // Relay Status - Show values directly from storage
    const char* relay_status = terminal_info.config.relay_settings.relay_status ? "ON" : "OFF";
    
    // Relay mode - from storage configuration
    const char* relay_mode = terminal_info.config.relay_settings.relay_status ? 
        (terminal_info.config.mode_settings.mode == 1 ? "AUTO" : "MAN") : "OFF";
    
    // Relay pending state info
    const char* relay_pending_info = terminal_info.config.relay_settings.relay_on_pending ? 
        (relay_is_speed_valid() ? "PEND/SPDOK" : "PEND/NO_SPD") : "NONE";
    
    // Siren Status
    const char* siren_status = terminal_info.runtime.siren_settings.siren_status ? "ON" : "OFF";
    const char* siren_mode = terminal_info.runtime.siren_settings.siren_status ? 
        (terminal_info.config.mode_settings.mode == 1 ? "AUTO" : "MAN") : "OFF";
    
    // Split status logging into multiple lines to avoid argument limit
    LOG_INF("STATUS|BN:%s|UT:%u|MD:%s|MAC:%02X%02X%02X%02X%02X%02X|WMAC:%02X%02X%02X%02X%02X%02X",
            ble_manager_get_device_name(),                    // BN: Device name
            device_manager_get_uptime_ms(),                   // UT: Uptime (ms)
            mode_str,                                         // MD: Mode (MAN/AUTO/SVC)
            terminal_info.runtime.macid[0], terminal_info.runtime.macid[1], terminal_info.runtime.macid[2],  // MAC: Device MAC
            terminal_info.runtime.macid[3], terminal_info.runtime.macid[4], terminal_info.runtime.macid[5],
            terminal_info.config.identity_settings.whitelisted_mac[0], terminal_info.config.identity_settings.whitelisted_mac[1], terminal_info.config.identity_settings.whitelisted_mac[2],  // WMAC: Whitelisted MAC
            terminal_info.config.identity_settings.whitelisted_mac[3], terminal_info.config.identity_settings.whitelisted_mac[4], terminal_info.config.identity_settings.whitelisted_mac[5]
    );
    
    // Prepare relay mode string with trigger mode
    char relay_mode_full[16] = {0};
    snprintf(relay_mode_full, sizeof(relay_mode_full), "%s/%s", 
             relay_mode,
             relay_trigger_mode_to_string((relay_trigger_mode_t)terminal_info.config.relay_settings.relay_triggered_mode));
    
    LOG_INF("STATUS|RL:%s|RM:%s|RP:%s|SR:%s/%s|IG:%s|PV:%u|IB:%u|IV:%u|OV:%u|BV:%u|RS:%d",
            relay_status,                                     // RL: Relay status from storage (ON/OFF)
            relay_mode_full,                                  // RM: Relay mode/Mode (AUTO/MAN/trigger mode)
            relay_pending_info,                               // RP: Relay pending info (NONE/PEND/SPDOK/PEND/NO_SPD)
            siren_status,                                     // SR: Siren status (ON/OFF)
            siren_mode,                                       // Siren mode (AUTO/MAN/OFF)
            terminal_info.runtime.ignition_status ? "ON" : "OFF",     // IG: Ignition status
            terminal_info.runtime.power_in_voltage,                   // PV: Power in voltage (mV)
            terminal_info.runtime.int_batt_voltage,                   // IB: Internal battery voltage (mV) - NEW
            terminal_info.runtime.ign_in_voltage,                     // IV: Ignition in voltage (mV)
            terminal_info.runtime.ign_out_voltage,                    // OV: Ignition out voltage (mV)
            terminal_info.runtime.boost_out_voltage,                  // BV: Boost out voltage (mV)
            terminal_info.runtime.rssi_val                           // RS: RSSI (dBm)
    );
    
    LOG_INF("STATUS|BC:%s|CC:%s|CO:%u|ST:%u|SP:%u|SC:%u|WD:%s",
            peripheral_info.ble_connected ? "YES" : "NO",     // BC: BLE connected
            peripheral_info.charger_connected ? "YES" : "NO", // CC: Charger connected
            peripheral_info.chargoff_count,                   // CO: Charge off count
            peripheral_info.status,                           // ST: Peripheral status
            peripheral_info.speed,                            // SP: Speed
            terminal_info.runtime.save_counter,                       // SC: Save counter
            terminal_info.runtime.device_manager_settings.enable_watchdog ? "EN" : "DIS"     // WD: Watchdog status
    );
}

const char* device_manager_get_error_message(device_init_result_t result)
{
    if (result.success) {
        return "All modules initialized successfully";
    }
    
    if (result.total_failures == 0) {
        return "No failures detected";
    }
    
    return "One or more modules failed to initialize";
}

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
    if (result.failed_modules.adc_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "ADC");
    }
    if (result.failed_modules.led_init_failed) {
        if (pos > 0) pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, ", ");
        pos += snprintf(failed_list + pos, sizeof(failed_list) - pos, "LEDManager");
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

