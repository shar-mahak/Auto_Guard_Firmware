#pragma once
#include <stdint.h>


 /**
 * @brief Handler function for the CHARGEON command.
 *
 * This function fetches the current device mode (@ref current_mode of type device_mode_t),
 * compares it against possible modes, and performs actions as follows:
 * - If mode is MODE_SERVICE: returns the response "CNA:MAIN ON".
 * - If mode is MODE_MANUAL or MODE_AUTOMATIC: (actions not specified here).
 *
 * @param[in] value The value provided with the command after the command keyword.
 *                  This is zero (0) in the cases of CHARGEON or CHARGEOFF commands.
 * @param[out] rsp_len Pointer to a variable where the length of the response
 *                     string returned by this handler will be stored.
 *
 * @return Returns a pointer to a uint8_t buffer containing the response content.
 *         The response is mapped from the command_table[] array of type command_entry_t.
 *
 * @note If 
 */
uint8_t *handle_charge_on(int value, uint8_t *rsp_len);


/**
 * @brief 
 * 
 * @param[in] value
 * @param[out] rsp_len 
 * 
 * @return 
 */
uint8_t *handle_charge_off(int value, uint8_t *rsp_len);
