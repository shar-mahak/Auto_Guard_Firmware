#pragma once
#include <stdint.h>
#include <stdbool.h>

#define MAC_LEN 6
#define IMEI_LEN 8
#define DEVICE_NAME "weware_ag3.0"
#define DEFAULT_PASSKEY 876563

// Common timeout values (in milliseconds)
#define TIMEOUT_30_SEC 30000
#define TIMEOUT_1_MIN 60000
#define TIMEOUT_2_MIN 120000
#define TIMEOUT_5_MIN 300000
#define TIMEOUT_10_SEC 10000
#define TIMEOUT_20_SEC 20000

// ============================================================================
// DEVICE MODE DEFINITIONS (moved from mode_manager)
// ============================================================================

/**
 * @brief Defines the operational modes of the device
 */
typedef enum {
    MODE_MANUAL,    /**< Manual control mode */
    MODE_AUTOMATIC, /**< Automatic operation mode */
    MODE_SERVICE    /**< Service/maintenance mode */
} device_mode_t;

/**
 * @brief Defines how the relay was triggered
 */
typedef enum {
    RELAY_TRIGGER_NONE = 0,           /**< Relay not triggered */
    RELAY_TRIGGER_MANUAL_COMMAND,     /**< Triggered via manual command (RELAYON) */
    RELAY_TRIGGER_AUTO_CHARGE_OFF_3X, /**< Triggered by auto mode: 3 charge off packets */
    RELAY_TRIGGER_AUTO_CHARGE_BLE,    /**< Triggered by auto mode: charge off + BLE disconnect */
    RELAY_TRIGGER_AUTO_SIM_REMOVE,    /**< Triggered by auto mode: SIM remove + 3 packets */
    RELAY_TRIGGER_SERVICE_MODE        /**< Triggered in service mode */
} relay_trigger_mode_t;


// ============================================================================
// MODULAR DEVICE CONFIGURATION STRUCTURES
// ============================================================================

/**
 * @brief Device Configuration Storage (modular structure for persistent storage)
 * 
 * @note This structure is packed to ensure reliable binary read/write operations
 *       with NVS storage. Without packing, compiler padding may cause corruption.
 *       Fields are ordered to ensure uint32_t alignment (ble_passkey at offset 0).
 */
typedef struct __attribute__((packed)) {
    // BLE Security Settings (placed first for uint32_t alignment)
    struct {
        uint32_t ble_passkey;       /**< BLE passkey for authentication (4-byte aligned at offset 0) */
        bool ble_security_enabled;  /**< Enable/disable BLE security and whitelisting */
    } ble_security_settings;
    
    // Device Identity Settings
    struct {
        uint8_t whitelisted_mac[6]; /**< BLE whitelisted MAC address */
    } identity_settings;
    
    // Device Mode Settings
    struct {
        uint8_t mode;               /**< Device mode (MANUAL, AUTOMATIC, SERVICE) */
    } mode_settings;
    
    // Relay Settings
    struct {
        uint8_t relay_status;       /**< Current relay state */
        uint8_t relay_triggered_mode; /**< How relay was triggered */
        bool relay_on_pending;      /**< Relay ON pending restore (waiting for valid speed), default: false */
    } relay_settings;
    
    // Auto Relay Logic Settings
    struct {
        bool auto_relay_charge_off_3x; /**< Enable/disable auto relay for 3x charge off packets */
        bool auto_relay_charge_ble; /**< Enable/disable auto relay for charge off + BLE disconnect */
        bool auto_relay_sim_remove; /**< Enable/disable auto relay for SIM remove + 3 packets */
    } auto_relay_settings;

    bool debug_data_enabled;               /**< add debug data in HEALTHON response packet */
} device_config_storage_t;

/**
 * @brief Device Configuration Runtime (modular structure for module settings)
 */
typedef struct {
    // BLE Module Settings
    struct {
        bool enable_advertising;
        bool enable_dfu;                       /* True if device ready for DFU False otherwise */
        uint16_t advertising_interval_ms;
        uint16_t connection_timeout_ms;
        const char *device_name;           /**< BLE device name */
    } ble_settings;
    
    // Relay Module Settings
    struct {
        uint32_t auto_off_timeout_ms;
        bool enable_auto_off;
    } relay_settings;
    
    // Siren Module Settings
    struct {
        uint32_t auto_off_timeout_ms;
        bool enable_auto_off;
        bool siren_status;
        uint8_t siren_triggered_mode;
    } siren_settings;
    
    // Event Notify Module Settings
    struct {
        uint32_t event_timeout_ms;
        bool enable_debug_logging;
        uint32_t auto_timeout_ms;          /**< Auto timeout in milliseconds */
        uint32_t charge_off_trigger_count; /**< Charge off trigger count */
        uint32_t sim_packet_trigger_count; /**< SIM packet trigger count */
    } event_notify_settings;
    
    // ADC Module Settings
    struct {
        uint32_t reading_interval_ms;
        uint16_t voltage_threshold_mv;
    } adc_settings;
    
    // Watchdog Module Settings
    struct {
        uint32_t feed_interval_ms;
        bool enable_auto_feed;
        uint32_t timeout_ms;               /**< Watchdog timeout in milliseconds */
        bool enable_interrupt;             /**< Enable watchdog interrupt */
    } watchdog_settings;
    
    // Device Manager Settings
    struct {
        bool enable_watchdog;              /**< Enable watchdog functionality */
        uint32_t status_print_interval_ms; /**< Status print interval in milliseconds */
        bool enable_periodic_status;       /**< Enable periodic status printing */
    } device_manager_settings;
    
    // Runtime Data Fields
    uint8_t macid[6];                      /**< Device MAC address (from BLE stack) */
    bool ignition_status;                  /**< Current ignition status */
    uint32_t power_in_voltage;             /**< Power input voltage in mV */
    uint32_t int_batt_voltage;             /**< Internal battery voltage in mV */
    uint32_t ign_in_voltage;               /**< Ignition input voltage in mV */
    uint32_t ign_out_voltage;              /**< Ignition output voltage in mV */
    uint32_t boost_out_voltage;            /**< Boost output voltage in mV */
    int32_t rssi_val;                      /**< RSSI value in dBm */
    uint32_t save_counter;                 /**< Save counter for tracking saves */

    // siron_status now in device_config_runtime_t.siren_settings.siren_status
    // bool siron_status;                     /**< Siren status (ON/OFF) */
} device_config_runtime_t;

// ============================================================================
// DEFAULT CONFIGURATION MACROS
// ============================================================================

/**
 * @brief Default device configuration storage
 * 
 * @note Field order matches structure layout for clarity
 */
#define DEVICE_CONFIG_STORAGE_DEFAULT { \
    .ble_security_settings = { \
        .ble_passkey = DEFAULT_PASSKEY, \
        .ble_security_enabled = false \
    }, \
    .identity_settings = { \
        .whitelisted_mac = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00} \
    }, \
    .mode_settings = { \
        .mode = 1 /* MODE_AUTOMATIC */ \
    }, \
    .relay_settings = { \
        .relay_status = 0, /* RELAY_STATUS_OFF */ \
        .relay_triggered_mode = 0, /* RELAY_TRIGGER_NONE */ \
        .relay_on_pending = false \
    }, \
    .auto_relay_settings = { \
        .auto_relay_charge_off_3x = true, \
        .auto_relay_charge_ble = true, \
        .auto_relay_sim_remove = false \
    }, \
    .debug_data_enabled = false \
}

/**
 * @brief Default device configuration runtime
 */
#define DEVICE_CONFIG_RUNTIME_DEFAULT { \
    .ble_settings = { \
        .enable_advertising = true, \
        .enable_dfu = false, \
        .advertising_interval_ms = 100, \
        .connection_timeout_ms = TIMEOUT_30_SEC, \
        .device_name = DEVICE_NAME \
    }, \
    .relay_settings = { \
        .auto_off_timeout_ms = TIMEOUT_5_MIN, /* 5 minutes */ \
        .enable_auto_off = true \
    }, \
    .siren_settings = { \
        .auto_off_timeout_ms = TIMEOUT_2_MIN, /* 2 minutes */ \
        .enable_auto_off = true, \
        .siren_status = false, \
        .siren_triggered_mode = 0, /* SIREN_TRIGGER_NONE */\
    }, \
    .event_notify_settings = { \
        .event_timeout_ms = TIMEOUT_1_MIN, /* 1 minute */ \
        .enable_debug_logging = false, \
        .auto_timeout_ms = TIMEOUT_20_SEC, /* 20 seconds */ \
        .charge_off_trigger_count = 3, \
        .sim_packet_trigger_count = 3 \
    }, \
    .adc_settings = { \
        .reading_interval_ms = TIMEOUT_10_SEC, /* 10 seconds */ \
        .voltage_threshold_mv = 1000 \
    }, \
    .watchdog_settings = { \
        .feed_interval_ms = 5000, /* 5 seconds */ \
        .enable_auto_feed = true, \
        .timeout_ms = TIMEOUT_30_SEC, /* 30 seconds */ \
        .enable_interrupt = false /* Disable interrupt (reset only) - updated to match watchdog.c */ \
    }, \
    .device_manager_settings = { \
        .enable_watchdog = true, \
        .status_print_interval_ms = TIMEOUT_30_SEC, /* 30 seconds */ \
        .enable_periodic_status = true \
    }, \
    .macid = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, \
    .ignition_status = false, \
    .power_in_voltage = 0, \
    .int_batt_voltage = 0, \
    .ign_in_voltage = 0, \
    .ign_out_voltage = 0, \
    .boost_out_voltage = 0, \
    .rssi_val = 0, \
    .save_counter = 0 \
}


// ============================================================================
// LEGACY COMPATIBILITY
// ============================================================================

/**
 * @brief Legacy terminal_info_t for backward compatibility
 * @deprecated Use device_config_storage_t and device_config_runtime_t instead
 */
typedef struct {
    device_config_storage_t config;
    device_config_runtime_t runtime;
} terminal_info_t;

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

extern terminal_info_t terminal_info;        /**< Global terminal info configuration */

// ============================================================================
// FUNCTION DECLARATIONS
// ============================================================================

/**
 * @brief Initialize terminal_info with defaults and load from storage if available
 * 
 * @return int 0 on success, negative error code on failure
 */
int terminal_info_init(void);