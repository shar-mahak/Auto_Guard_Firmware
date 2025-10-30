#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Parse incoming packet data and generate response packet if necessary
 * 
 * This function validates and processes incoming packets from peripheral devices.
 * It supports two packet types:
 * - STATUS packets (0x01): Updates peripheral info and processes implicit commands
 * - COMMAND packets (0x03): Processes explicit commands from peripheral
 * 
 * @param data Pointer to incoming data buffer
 * @param data_len Length of incoming data buffer
 * @param response_packet Pointer to buffer pointer where response will be allocated and returned
 *                       (must be freed by caller)
 * @param response_packet_len Pointer to store length of response packet
 * @param rssi_val RSSI value of received packet (used for logging and stats)
 * 
 * @note The function performs comprehensive validation including:
 *       - Buffer and header validation
 *       - Packet type validation  
 *       - Payload length validation
 *       - IMEI and command string validation
 * 
 * @note The caller is responsible for freeing the memory pointed to by *response_packet
 */
void packet_parser(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len, int8_t rssi_val);

#ifdef __cplusplus
}
#endif
