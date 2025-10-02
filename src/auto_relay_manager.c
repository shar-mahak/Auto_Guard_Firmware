#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <stdbool.h>

#include "auto_relay_manager.h"
#include "mode_manager.h"
#include "command/cmd_relay.h"
#include "peripheral_info.h"

LOG_MODULE_REGISTER(auto_relay_manager, LOG_LEVEL_INF);

// Configuration
#define AUTO_RELAY_TIMEOUT_MS 20000  // 20 seconds
#define CHARGE_OFF_TRIGGER_COUNT 3   // 3 continuous charge off packets
#define SIM_PACKET_TRIGGER_COUNT 3   // 3 continuous packets after SIM remove

// State variables for scenario a) - 3 continuous charge off packets
static int charge_off_counter = 0;
static int64_t first_charge_off_timestamp = 0;
static bool charge_off_sequence_active = false;

// State variables for scenario b) - 1 charge off + BLE disconnect + 20s timer
static bool charge_off_received = false;
static bool ble_disconnected = false;
static bool auto_relay_timer_active = false;
static int64_t auto_relay_start_time = 0;

// State variables for scenario c) - SIM remove + 3 continuous packets
static bool sim_removed = false;
static int sim_packet_counter = 0;
static int64_t first_sim_packet_timestamp = 0;
static bool sim_monitoring_active = false;

// Note: active_scenario tracking removed - each scenario operates independently

// External references
extern peripheral_info_t peripheral_info;

int auto_relay_manager_init(void)
{
    auto_relay_reset_state();
    LOG_INF("Automatic relay manager initialized");
    return 0;
}

void auto_relay_reset_state(void)
{
    // Reset scenario a) state
    charge_off_counter = 0;
    first_charge_off_timestamp = 0;
    charge_off_sequence_active = false;
    
    // Reset scenario b) state
    charge_off_received = false;
    ble_disconnected = false;
    auto_relay_timer_active = false;
    auto_relay_start_time = 0;
    
    // Reset scenario c) state
    sim_removed = false;
    sim_packet_counter = 0;
    first_sim_packet_timestamp = 0;
    sim_monitoring_active = false;
    
    LOG_INF("Auto relay state reset");
}

void auto_relay_notify_charge_off(void)
{
    device_mode_t current_mode = mode_manager_get_mode();
    
    // Only process in automatic mode
    if (current_mode != MODE_AUTOMATIC) {
        return;
    }
    
    LOG_INF("Charge off packet received in automatic mode");
    
    // Scenario a) - 3 continuous charge off packets
    int64_t now = k_uptime_get();
    
    // If no sequence active or time window expired, start new sequence
    if (!charge_off_sequence_active || (now - first_charge_off_timestamp > AUTO_RELAY_TIMEOUT_MS)) {
        LOG_INF("Starting new charge-off sequence");
        charge_off_counter = 1;
        first_charge_off_timestamp = now;
        charge_off_sequence_active = true;
    } else {
        charge_off_counter++;
    }
    
    LOG_INF("Consecutive CHARGEOFF commands: %d in %lld ms", charge_off_counter, now - first_charge_off_timestamp);
    
    // Check if 3-strikes rule is met
    if (charge_off_counter >= CHARGE_OFF_TRIGGER_COUNT) {
        LOG_WRN("3-strikes charge-off rule triggered!");
        
        if (relay_trigger_with_speed_check()) {
            LOG_INF("Relay triggered by 3-strikes charge-off rule");
        }
        
        // Reset sequence
        charge_off_counter = 0;
        charge_off_sequence_active = false;
    }
    
    // Scenario b) - 1 charge off + BLE disconnect + 20s timer
    // Always process this scenario independently
    charge_off_received = true;
    
    // Check if BLE is disconnected
    if (peripheral_info.ble_connected == 0) {
        ble_disconnected = true;
        LOG_INF("BLE is disconnected, starting 20-second timer");
        
        // Start the timer
        auto_relay_timer_active = true;
        auto_relay_start_time = now;
    } else {
        LOG_INF("BLE is still connected, not starting timer");
    }
}

void auto_relay_notify_charge_on(void)
{
    LOG_INF("Charge on packet received, canceling all automatic relay timers");
    
    // Cancel scenario b) timer
    auto_relay_timer_active = false;
    charge_off_received = false;
    ble_disconnected = false;
    
    // Reset scenario a) sequence
    charge_off_counter = 0;
    charge_off_sequence_active = false;
}

void auto_relay_notify_ble_status(bool connected)
{
    device_mode_t current_mode = mode_manager_get_mode();
    
    // Only process in automatic mode
    if (current_mode != MODE_AUTOMATIC) {
        return;
    }
    
    LOG_INF("BLE connection status changed: %s", connected ? "connected" : "disconnected");
    
    if (!connected) {
        ble_disconnected = true;
        
        // If we already received a charge off packet, start the timer
        if (charge_off_received && !auto_relay_timer_active) {
            LOG_INF("BLE disconnected after charge off, starting 20-second timer");
            auto_relay_timer_active = true;
            auto_relay_start_time = k_uptime_get();
        }
    } else {
        // BLE reconnected - cancel timer if it was running
        if (auto_relay_timer_active) {
            LOG_INF("BLE reconnected, canceling automatic relay timer");
            auto_relay_timer_active = false;
            charge_off_received = false;
            ble_disconnected = false;
        }
    }
}

void auto_relay_notify_sim_status(bool sim_present)
{
    device_mode_t current_mode = mode_manager_get_mode();
    
    // Only process in automatic mode
    if (current_mode != MODE_AUTOMATIC) {
        return;
    }
    
    LOG_INF("SIM status changed: %s", sim_present ? "present" : "removed");
    
    if (!sim_present) {
        // SIM removed - start monitoring for 3 continuous packets
        sim_removed = true;
        sim_packet_counter = 0;
        first_sim_packet_timestamp = 0;
        sim_monitoring_active = true;
        LOG_INF("SIM removed, starting packet monitoring for 3 continuous packets");
    } else {
        // SIM inserted - cancel monitoring
        if (sim_monitoring_active) {
            LOG_INF("SIM inserted, canceling packet monitoring");
            sim_monitoring_active = false;
            sim_removed = false;
            sim_packet_counter = 0;
        }
    }
}

// Static variable to track previous SIM status
static bool previous_sim_status = true; // Assume SIM is present initially

/**
 * @brief Detects SIM status from peripheral status field.
 * 
 * This function analyzes the peripheral status to determine if SIM is present.
 * The implementation depends on the specific status bit mapping used by the peripheral.
 * 
 * @return true if SIM is present, false if removed
 */
static bool detect_sim_status_from_peripheral(void)
{
    // TODO: Implement SIM detection based on peripheral status field
    // This depends on the specific status bit mapping used by the peripheral device
    // For now, we'll assume SIM is present (bit 0 = 1 means SIM present)
    // You may need to adjust this based on your peripheral's status field definition
    
    // Example implementation - adjust based on your peripheral's status field:
    // return (peripheral_info.status & 0x01) != 0;  // Bit 0 = SIM present
    
    // For now, return true (SIM present) to avoid false triggers
    // This should be implemented based on your peripheral's actual status field
    return true;
}

void auto_relay_check_sim_status(void)
{
    device_mode_t current_mode = mode_manager_get_mode();
    
    // Only process in automatic mode
    if (current_mode != MODE_AUTOMATIC) {
        return;
    }
    
    // Detect current SIM status
    bool current_sim_status = detect_sim_status_from_peripheral();
    
    // Check if SIM status has changed
    if (current_sim_status != previous_sim_status) {
        LOG_INF("SIM status changed from %s to %s", 
                previous_sim_status ? "present" : "removed",
                current_sim_status ? "present" : "removed");
        
        // Notify about the status change
        auto_relay_notify_sim_status(current_sim_status);
        
        // Update previous status
        previous_sim_status = current_sim_status;
    }
}

void auto_relay_notify_packet_received(void)
{
    device_mode_t current_mode = mode_manager_get_mode();
    
    // Only process in automatic mode and if SIM monitoring is active
    if (current_mode != MODE_AUTOMATIC || !sim_monitoring_active) {
        return;
    }
    
    int64_t now = k_uptime_get();
    
    // If no sequence active or time window expired, start new sequence
    if (sim_packet_counter == 0 || (now - first_sim_packet_timestamp > AUTO_RELAY_TIMEOUT_MS)) {
        LOG_INF("Starting new SIM packet sequence");
        sim_packet_counter = 1;
        first_sim_packet_timestamp = now;
    } else {
        sim_packet_counter++;
    }
    
    LOG_INF("Consecutive packets after SIM remove: %d in %lld ms", sim_packet_counter, now - first_sim_packet_timestamp);
    
    // Check if 3 packets rule is met
    if (sim_packet_counter >= SIM_PACKET_TRIGGER_COUNT) {
        LOG_WRN("3-packets after SIM remove rule triggered!");
        
        if (relay_trigger_with_speed_check()) {
            LOG_INF("Relay triggered by 3-packets after SIM remove rule");
        }
        
        // Reset sequence
        sim_packet_counter = 0;
        sim_monitoring_active = false;
        sim_removed = false;
    }
}

void auto_relay_process(void)
{
    device_mode_t current_mode = mode_manager_get_mode();
    
    // Only process in automatic mode
    if (current_mode != MODE_AUTOMATIC) {
        return;
    }
    
    // Check scenario b) timer
    if (auto_relay_timer_active) {
        int64_t now = k_uptime_get();
        int64_t elapsed = now - auto_relay_start_time;
        
        if (elapsed >= AUTO_RELAY_TIMEOUT_MS) {
            LOG_WRN("20-second timer expired! Triggering automatic relay ON");
            
            // Trigger relay with speed check
            if (relay_trigger_with_speed_check()) {
                LOG_INF("Automatic relay ON triggered successfully");
            } else {
                LOG_WRN("Automatic relay ON failed (speed check or other error)");
            }
            
            // Reset state
            auto_relay_timer_active = false;
            charge_off_received = false;
            ble_disconnected = false;
        }
    }
}

bool auto_relay_is_active(void)
{
    return auto_relay_timer_active || charge_off_sequence_active || sim_monitoring_active;
}

auto_relay_scenario_t auto_relay_get_active_scenario(void)
{
    // Return the first active scenario found (for debugging purposes)
    if (charge_off_sequence_active) {
        return AUTO_RELAY_SCENARIO_CHARGE_OFF_3X;
    } else if (auto_relay_timer_active) {
        return AUTO_RELAY_SCENARIO_CHARGE_OFF_BLE;
    } else if (sim_monitoring_active) {
        return AUTO_RELAY_SCENARIO_SIM_REMOVE_3X;
    } else {
        return AUTO_RELAY_SCENARIO_CHARGE_OFF_3X; // Default return
    }
}

void auto_relay_cancel_timer(void)
{
    LOG_INF("Canceling all automatic relay timers");
    
    // Cancel all scenarios
    auto_relay_timer_active = false;
    charge_off_received = false;
    ble_disconnected = false;
    
    charge_off_counter = 0;
    charge_off_sequence_active = false;
    
    sim_packet_counter = 0;
    sim_monitoring_active = false;
    sim_removed = false;
}