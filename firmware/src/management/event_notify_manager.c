#include "management/event_notify_manager.h"
#include "management/relay_manager.h"
#include "core/terminal_info.h"
#include "core/peripheral_info.h"
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <string.h>

LOG_MODULE_REGISTER(event_notify_manager, LOG_LEVEL_INF);

// ============================================================================
// CONFIGURATION AND STATE
// ============================================================================

// Configuration is now managed through terminal_info.runtime.event_notify_settings
static bool event_notify_initialized = false;

// ============================================================================
// CALLBACK REGISTRATION
// ============================================================================

static relay_notify_callback_t relay_turn_on_callback = NULL;
static turn_off_callback_t relay_turn_off_callback = NULL;
static siren_notify_callback_t siren_turn_on_callback = NULL;
static turn_off_callback_t siren_turn_off_callback = NULL;

// ============================================================================
// EVENT STATE VARIABLES
// ============================================================================

// Scenario A: 3 continuous charge off packets
static int charge_off_counter = 0;
static int64_t first_charge_off_timestamp = 0;
static bool charge_off_sequence_active = false;

// Scenario B: 1 charge off + BLE disconnect within 20 seconds
static bool charge_off_received = false;
static int64_t charge_off_received_timestamp = 0;
static bool ble_disconnected = false;
#define CHARGE_OFF_WINDOW_MS 20000  // Charge-off events must occur within 20 seconds window

// Scenario C: SIM remove + 3 continuous packets
static bool sim_removed = false;
static int sim_packet_counter = 0;
static int64_t first_sim_packet_timestamp = 0;
static bool sim_monitoring_active = false;

// ============================================================================
// EXTERNAL REFERENCES
// ============================================================================

extern terminal_info_t terminal_info;
extern peripheral_info_t peripheral_info;

// ============================================================================
// INTERNAL HELPER FUNCTIONS
// ============================================================================

/**
 * @brief Check if device is in automatic mode
 */
static bool is_automatic_mode(void)
{
    // Use global terminal_info configuration
    return (device_mode_t)terminal_info.config.mode_settings.mode == MODE_AUTOMATIC;
}

/**
 * @brief Notify relay manager to turn on
 */
static bool notify_relay_turn_on(event_source_t source)
{
    if (relay_turn_on_callback) {
        return relay_turn_on_callback(source);
    }
    LOG_WRN("Relay turn on callback not registered");
    return false;
}

/**
 * @brief Notify relay manager to turn off
 */
static void notify_relay_turn_off(void)
{
    if (relay_turn_off_callback) {
        relay_turn_off_callback();
    } else {
        LOG_WRN("Relay turn off callback not registered");
    }
}

/**
 * @brief Notify siren manager to turn on
 */
static bool notify_siren_turn_on(event_source_t source)
{
    if (siren_turn_on_callback) {
        return siren_turn_on_callback(source);
    }
    LOG_WRN("Siren turn on callback not registered");
    return false;
}

/**
 * @brief Notify siren manager to turn off
 */
static void notify_siren_turn_off(void)
{
    if (siren_turn_off_callback) {
        siren_turn_off_callback();
    } else {
        LOG_WRN("Siren turn off callback not registered");
    }
}

/**
 * @brief Process charge off event
 */
static void process_charge_off_event(void)
{
    if (!is_automatic_mode()) {
        return;
    }
    
    // Processing charge off event
    int64_t now = k_uptime_get();
    
    // Scenario A: 3 continuous charge off packets within 20 seconds
    int64_t elapsed = 0;
    if (!charge_off_sequence_active) {
        charge_off_sequence_active = true;
        first_charge_off_timestamp = now;
        charge_off_counter = 1;
        elapsed = 0;  // First packet, no elapsed time yet
    } else {
        // Check if still within 20 second window
        elapsed = now - first_charge_off_timestamp;
        if (elapsed > CHARGE_OFF_WINDOW_MS) {
            // Window expired, restart sequence with this packet
            LOG_INF("Scenario A window expired, restarting sequence");
            first_charge_off_timestamp = now;
            charge_off_counter = 1;
            elapsed = 0;  // Reset elapsed for new sequence
        } else {
            charge_off_counter++;
        }
    }
    
    // Check if trigger count is met within 20 second window and auto relay is enabled
    // Use global terminal_info configuration
    if (charge_off_counter >= terminal_info.runtime.event_notify_settings.charge_off_trigger_count && 
        elapsed <= CHARGE_OFF_WINDOW_MS &&
        terminal_info.config.auto_relay_settings.auto_relay_charge_off_3x) {
        LOG_WRN("Event: CHARGE-OFF TRIGGERED (%d packets within %lld ms)", charge_off_counter, elapsed);
        
        // Notify both relay and siren asynchronously
        notify_relay_turn_on(EVENT_SOURCE_AUTO_CHARGE_OFF_3X);
        notify_siren_turn_on(EVENT_SOURCE_AUTO_CHARGE_OFF_3X);
        
        // Reset sequence
        charge_off_counter = 0;
        charge_off_sequence_active = false;
    }
    
    // Scenario B: 1 charge off + BLE disconnect within 20 seconds
    charge_off_received = true;
    charge_off_received_timestamp = now;
    
    // If BLE is already disconnected, check if within window and trigger immediately
    if (ble_disconnected && terminal_info.config.auto_relay_settings.auto_relay_charge_ble) {
        int64_t elapsed = now - charge_off_received_timestamp;
        if (elapsed <= CHARGE_OFF_WINDOW_MS) {
            LOG_WRN("Event: CHARGE-OFF + BLE DISCONNECT TRIGGERED (immediate)");
            notify_relay_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE);
            notify_siren_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE);
            // Reset Scenario B state
            charge_off_received = false;
            ble_disconnected = false;
        }
    }
}

/**
 * @brief Process charge on event
 */
static void process_charge_on_event(void)
{
    if (!is_automatic_mode()) {
        return;
    }
    
    // Cancel scenario A
    charge_off_counter = 0;
    charge_off_sequence_active = false;
    
    // Cancel scenario B
    charge_off_received = false;
    charge_off_received_timestamp = 0;
    
    // Only turn off peripherals if they were triggered by auto logic
    // Use global terminal_info configuration
    
    // Check if relay was triggered by auto logic and turn it off
    // relay_turn_off() handles all cases: pending flag, hardware state, and storage
    if (terminal_info.config.relay_settings.relay_triggered_mode == RELAY_TRIGGER_AUTO_CHARGE_OFF_3X ||
        terminal_info.config.relay_settings.relay_triggered_mode == RELAY_TRIGGER_AUTO_CHARGE_BLE ||
        terminal_info.config.relay_settings.relay_triggered_mode == RELAY_TRIGGER_AUTO_SIM_REMOVE) {
        notify_relay_turn_off();
    }
    
    // Check if siren is on and turn it off (siren doesn't have trigger mode tracking)
    if (terminal_info.runtime.siren_settings.siren_status) {
        notify_siren_turn_off();
    }
}

/**
 * @brief Process BLE connection event
 */
static void process_ble_connected_event(void)
{
    if (!is_automatic_mode()) {
        return;
    }
    
    // Cancel scenario B
    charge_off_received = false;
    charge_off_received_timestamp = 0;
    ble_disconnected = false;
}

/**
 * @brief Process BLE disconnection event
 */
static void process_ble_disconnected_event(void)
{
    if (!is_automatic_mode()) {
        return;
    }
    
    LOG_INF("Processing BLE disconnected event");
    ble_disconnected = true;
    
    // If charge off was already received, check if within 20 second window and trigger immediately
    // Use global terminal_info configuration
    if (charge_off_received && terminal_info.config.auto_relay_settings.auto_relay_charge_ble) {
        int64_t now = k_uptime_get();
        int64_t elapsed = now - charge_off_received_timestamp;
        
        if (elapsed <= CHARGE_OFF_WINDOW_MS) {
            LOG_WRN("Event: CHARGE-OFF + BLE DISCONNECT TRIGGERED (within %lld ms)", elapsed);
            notify_relay_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE);
            notify_siren_turn_on(EVENT_SOURCE_AUTO_CHARGE_BLE);
            // Reset Scenario B state
            charge_off_received = false;
            charge_off_received_timestamp = 0;
            ble_disconnected = false;
        } else {
            LOG_INF("BLE disconnect too late (%lld ms > %d ms) - canceling Scenario B", elapsed, CHARGE_OFF_WINDOW_MS);
            // BLE disconnected too late, cancel Scenario B
            charge_off_received = false;
            charge_off_received_timestamp = 0;
            ble_disconnected = false;
        }
    }
}

/**
 * @brief Process SIM removed event
 */
static void process_sim_removed_event(void)
{
    if (!is_automatic_mode()) {
        return;
    }
    
    LOG_INF("Processing SIM removed event - starting packet monitoring");
    
    sim_removed = true;
    sim_monitoring_active = true;
    sim_packet_counter = 0;
    first_sim_packet_timestamp = 0;
}

/**
 * @brief Process SIM inserted event
 */
static void process_sim_inserted_event(void)
{
    if (!is_automatic_mode()) {
        return;
    }
    
    LOG_INF("Processing SIM inserted event - canceling monitoring");
    
    sim_removed = false;
    sim_monitoring_active = false;
    sim_packet_counter = 0;
}

/**
 * @brief Process packet received event
 */
static void process_packet_received_event(void)
{
    // Always attempt relay restoration when packet is received (if pending)
    // This handles speed validation for pending relay restore
    relay_restore_if_valid();
    
    // Continue with SIM monitoring logic (only in automatic mode)
    if (!is_automatic_mode()) {
        return;
    }
    
    if (!sim_monitoring_active || !sim_removed) {
        return; // Not monitoring or SIM not removed
    }
    
    int64_t now = k_uptime_get();
    
    if (sim_packet_counter == 0) {
        // First packet after SIM remove
        sim_packet_counter = 1;
        first_sim_packet_timestamp = now;
        LOG_INF("First packet after SIM remove (1/%d)", terminal_info.runtime.event_notify_settings.sim_packet_trigger_count);
    } else {
        // Continue sequence
        sim_packet_counter++;
        LOG_INF("Packet sequence continued (%d/%d)", sim_packet_counter, terminal_info.runtime.event_notify_settings.sim_packet_trigger_count);
    }
    
    // Check if trigger count is met and auto relay is enabled
    // Use global terminal_info configuration
    if (sim_packet_counter >= terminal_info.runtime.event_notify_settings.sim_packet_trigger_count && 
        terminal_info.config.auto_relay_settings.auto_relay_sim_remove) {
        LOG_WRN("SIM packet trigger count reached - notifying relay and siren!");
        
        // Notify both relay and siren asynchronously
        notify_relay_turn_on(EVENT_SOURCE_AUTO_SIM_REMOVE);
        notify_siren_turn_on(EVENT_SOURCE_AUTO_SIM_REMOVE);
        
        // Reset sequence
        sim_packet_counter = 0;
        sim_monitoring_active = false;
        sim_removed = false;
    }
}

// ============================================================================
// PUBLIC API FUNCTIONS
// ============================================================================

int event_notify_manager_init(void)
{
    if (event_notify_initialized) {
        LOG_WRN("EM: ALREADY INIT");
        return -EALREADY;
    }
    
    // Configuration is now managed through terminal_info.runtime.event_notify_settings
    
    event_notify_manager_reset_state();
    event_notify_initialized = true;
    
    LOG_INF("Event Manager: OK");
    
    return 0;
}

int event_notify_manager_register_relay_callbacks(relay_notify_callback_t turn_on_cb, turn_off_callback_t turn_off_cb)
{
    if (!event_notify_initialized) {
        LOG_ERR("EM: NOT INIT");
        return -ENOTSUP;
    }
    
    relay_turn_on_callback = turn_on_cb;
    relay_turn_off_callback = turn_off_cb;
    
    // Relay callbacks registered (no logging needed)
    return 0;
}

int event_notify_manager_register_siren_callbacks(siren_notify_callback_t turn_on_cb, turn_off_callback_t turn_off_cb)
{
    if (!event_notify_initialized) {
        LOG_ERR("EM: NOT INIT");
        return -ENOTSUP;
    }
    
    siren_turn_on_callback = turn_on_cb;
    siren_turn_off_callback = turn_off_cb;
    
    // Siren callbacks registered (no logging needed)
    return 0;
}

int event_notify_manager_process_event(event_type_t event_type, const void *data)
{
    if (!event_notify_initialized) {
        LOG_ERR("EM: NOT INIT");
        return -ENOTSUP;
    }
    
    LOG_DBG("Processing event: %s", event_type_to_string(event_type));
    
    switch (event_type) {
        case EVENT_TYPE_CHARGE_OFF:
            process_charge_off_event();
            break;
            
        case EVENT_TYPE_CHARGE_ON:
            process_charge_on_event();
            break;
            
        case EVENT_TYPE_BLE_CONNECTED:
            process_ble_connected_event();
            break;
            
        case EVENT_TYPE_BLE_DISCONNECTED:
            process_ble_disconnected_event();
            break;
            
        case EVENT_TYPE_SIM_REMOVED:
            process_sim_removed_event();
            break;
            
        case EVENT_TYPE_SIM_INSERTED:
            process_sim_inserted_event();
            break;
            
        case EVENT_TYPE_PACKET_RECEIVED:
            process_packet_received_event();
            break;
            
        case EVENT_TYPE_MANUAL_COMMAND:
            // Manual commands are handled directly by command handlers
            LOG_DBG("Manual command event - handled by command handlers");
            break;
            
        case EVENT_TYPE_SERVICE_MODE:
            // Service mode commands are handled directly by command handlers
            LOG_DBG("Service mode event - handled by command handlers");
            break;
            
        default:
            LOG_ERR("Unknown event type: %d", event_type);
            return -EINVAL;
    }
    
    return 0;
}

void event_notify_manager_process_auto_logic(void)
{
    if (!event_notify_initialized || !is_automatic_mode()) {
        return;
    }
    
    int64_t now = k_uptime_get();
    
    // Process scenario A timeout: 3 packets must be received within 20 seconds
    if (charge_off_sequence_active) {
        int64_t elapsed = now - first_charge_off_timestamp;
        if (elapsed > CHARGE_OFF_WINDOW_MS) {
            // 20 second window expired without receiving 3 packets - resetting
            LOG_INF("Scenario A timeout: %d packets received but window (%d ms) expired - resetting", 
                    charge_off_counter, CHARGE_OFF_WINDOW_MS);
            charge_off_counter = 0;
            charge_off_sequence_active = false;
        }
    }
    
    // Process scenario B: Check if 20 second window expired without BLE disconnect
    if (charge_off_received && !ble_disconnected) {
        int64_t elapsed = now - charge_off_received_timestamp;
        if (elapsed > CHARGE_OFF_WINDOW_MS) {
            // 20 second window expired without BLE disconnect - cancel Scenario B
            LOG_INF("Scenario B timeout: BLE did not disconnect within %d ms - canceling", CHARGE_OFF_WINDOW_MS);
            charge_off_received = false;
            charge_off_received_timestamp = 0;
        }
    }
    
    // Process scenario C timeout
    if (sim_monitoring_active && sim_packet_counter > 0) {
        int64_t elapsed = now - first_sim_packet_timestamp;
        if (elapsed > terminal_info.runtime.event_notify_settings.auto_timeout_ms) {
            LOG_INF("SIM packet sequence timed out - resetting");
            sim_packet_counter = 0;
            sim_monitoring_active = false;
            sim_removed = false;
        }
    }
}

void event_notify_manager_reset_state(void)
{
    // Reset scenario A
    charge_off_counter = 0;
    first_charge_off_timestamp = 0;
    charge_off_sequence_active = false;
    
    // Reset scenario B
    charge_off_received = false;
    charge_off_received_timestamp = 0;
    ble_disconnected = false;
    
    // Reset scenario C
    sim_removed = false;
    sim_packet_counter = 0;
    first_sim_packet_timestamp = 0;
    sim_monitoring_active = false;
    
    // Event notify manager state reset (no logging needed)
}


// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

const char* event_type_to_string(event_type_t event_type)
{
    switch (event_type) {
        case EVENT_TYPE_CHARGE_OFF:
            return "CHARGE_OFF";
        case EVENT_TYPE_CHARGE_ON:
            return "CHARGE_ON";
        case EVENT_TYPE_BLE_CONNECTED:
            return "BLE_CONNECTED";
        case EVENT_TYPE_BLE_DISCONNECTED:
            return "BLE_DISCONNECTED";
        case EVENT_TYPE_SIM_REMOVED:
            return "SIM_REMOVED";
        case EVENT_TYPE_SIM_INSERTED:
            return "SIM_INSERTED";
        case EVENT_TYPE_PACKET_RECEIVED:
            return "PACKET_RECEIVED";
        case EVENT_TYPE_MANUAL_COMMAND:
            return "MANUAL_COMMAND";
        case EVENT_TYPE_SERVICE_MODE:
            return "SERVICE_MODE";
        default:
            return "UNKNOWN";
    }
}

const char* event_source_to_string(event_source_t event_source)
{
    switch (event_source) {
        case EVENT_SOURCE_NONE:
            return "None";
        case EVENT_SOURCE_MANUAL_COMMAND:
            return "Manual Command";
        case EVENT_SOURCE_AUTO_CHARGE_OFF_3X:
            return "Auto: 3x Charge Off";
        case EVENT_SOURCE_AUTO_CHARGE_BLE:
            return "Auto: Charge Off + BLE Disconnect";
        case EVENT_SOURCE_AUTO_SIM_REMOVE:
            return "Auto: SIM Remove + 3 Packets";
        case EVENT_SOURCE_SERVICE_MODE:
            return "Service Mode";
        default:
            return "Unknown";
    }
}
