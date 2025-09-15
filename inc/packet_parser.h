#pragma once

#include <stdint.h> // for uint8_t, uint16_t, int8_t

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Parse incoming packet data and generate response packet if necessary.
 * 
 * @param data Pointer to incoming data buffer
 * @param data_len Length of incoming data buffer
 * @param response_packet Pointer to buffer pointer where response will be allocated and returned (must be freed by caller)
 * @param response_packet_len Pointer to store length of response packet
 * @param rssi_val RSSI value of received packet (optional, may be used for logging or stats)
 */
void packet_parser(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len, int8_t rssi_val);

#ifdef __cplusplus
}
#endif
