#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the IMEI command handler.
 * @return 0 on success, or a negative error code on failure.
 */
int cmd_imei_init(void);

/**
 * @brief Handles the SETIMEI command to set the whitelisted IMEI.
 * @param imei_data Pointer to 8-byte IMEI data
 * @param rsp_len Pointer to store response length
 * @return Pointer to response content
 */
uint8_t *handle_set_imei(const uint8_t *imei_data, uint8_t *rsp_len);

/**
 * @brief Handles the GETIMEI command to get the current whitelisted IMEI.
 * @param value Unused parameter (for compatibility with command table)
 * @param rsp_len Pointer to store response length
 * @return Pointer to response content
 */
uint8_t *handle_get_imei(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif
