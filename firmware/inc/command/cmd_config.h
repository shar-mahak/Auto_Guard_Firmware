#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- Mode Configuration Handlers ---

/**
 * @brief Handle SETMODEMANUAL command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_mode_manual(int value, uint8_t *rsp_len);

/**
 * @brief Handle SETMODEAUTOMATIC command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_mode_automatic(int value, uint8_t *rsp_len);

/**
 * @brief Handle SETMODESERVICE command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_mode_service(int value, uint8_t *rsp_len);

// --- BLE Security Configuration Handlers ---

/**
 * @brief Handle SETBLEPASSKEY command
 * @param value BLE passkey value
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_ble_passkey(int value, uint8_t *rsp_len);

/**
 * @brief Handle SETBLESEC command
 * @param value 1 to enable, 0 to disable BLE security
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_ble_security(int value, uint8_t *rsp_len);

// --- Auto Relay Configuration Handlers ---

/**
 * @brief Handle SETRELAY3X command
 * @param value 1 to enable, 0 to disable 3x charge off relay
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_auto_relay_charge_off_3x(int value, uint8_t *rsp_len);

/**
 * @brief Handle SETRELAYBLE command
 * @param value 1 to enable, 0 to disable BLE charge relay
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_auto_relay_charge_ble(int value, uint8_t *rsp_len);

/**
 * @brief Handle SETRELAYSIM command
 * @param value 1 to enable, 0 to disable SIM remove relay
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_auto_relay_sim_remove(int value, uint8_t *rsp_len);

/**
 * @brief Handler for adding extra debug data to 
 * debug response packet (response packet of HEALTHON)
 * @param value 1: enable, 0: disable
 * @param rsp_len 
 * @return uint8_t* Response content bytes
 */
uint8_t *handle_add_debug_data(int value, uint8_t *rsp_len);

/**
 * @brief Handler for enabling and disaling the SMP GATT service
 * 
 * @param value 
 * @param[out] rsp_len 
 * @return uint8_t* Response content bytes
 */
uint8_t *handle_gatt_smp_en_dis(int value, uint8_t *rsp_len);

// --- Initialization ---

/**
 * @brief Initialize configuration command module
 * @return 0 on success, negative error code on failure
 */
int cmd_config_init(void);

#ifdef __cplusplus
}
#endif
