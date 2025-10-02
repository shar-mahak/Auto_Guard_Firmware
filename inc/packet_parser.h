#pragma once

#include <stdint.h> // for uint8_t, uint16_t, int8_t

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief Handles a status packet received from a peripheral device, processes its content, 
 *        and prepares a response packet.
 *
 * @param data Pointer to the incoming status packet data buffer
 * @param data_len Length of the incoming status packet data buffer in bytes
 * @param[out] response_packet Pointer to the pointer where the dynamically allocated response packet will be stored
 * @param[out] response_packet_len Pointer to store the length of the generated response packet
 *
 * This function performs the following steps:
 * 1. Checks if the incoming data length is at least STATUS_PACKET_LEN, logs a warning and returns if too short.
 * 2. Copies an 8-byte IMEI segment from the input buffer into the peripheral_info.imei field.
 * 3. Extracts status and speed values from the input buffer and updates peripheral_info.
 * 4. Logs the extracted peripheral status and speed.
 * 5. Determines an implicit command based on the charge status bit (bit 1) in the peripheral status.
 *    If the bit is set, the command "CHARGEON" is used, else "CHARGEOFF".
 * 6. Processes the command via process_cmd(), retrieving the command response and its length.
 * 7. Builds the final response packet using get_response_packet(), dynamically allocating memory,
 *    then stores the response pointer and length in the provided output parameters.
 *
 * Note: The caller is responsible for freeing the memory pointed to by *response_packet when no longer needed.
 */
// static void handle_status_packet(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len);


/**
 * @brief Handles a command packet received from the peripheral, processes the command,
 *        and prepares a response packet.
 *
 * @param data Pointer to the input data buffer containing the command packet
 * @param data_len Length of the input data buffer in bytes
 * @param[out] response_packet Pointer to the pointer where the dynamically allocated response packet will be stored
 * @param[out] response_packet_len Pointer to a variable to receive the length of the response packet
 *
 * This function performs the following:
 * 1. Checks if the IMEI in `peripheral_info` is set. If not, logs a warning and returns.
 * 2. Calculates the command string length by subtracting fixed header, IMEI, CRC, and stop field lengths from total data length.
 * 3. Validates the command string length, logging a warning and exiting if invalid.
 * 4. Copies the command string from the input buffer into a local null-terminated buffer.
 * 5. Logs the received command string.
 * 6. Calls `process_cmd()` with the command string to process it and get a response.
 * 7. Constructs a response packet with `get_response_packet()` using the command response content.
 *
 * Note:
 * - The response packet memory is dynamically allocated and must be freed by the caller.
 * - Command string length limits are enforced (1 to 49 bytes).
 * - Constants like `OFFSET_CMD_STRING` must be defined with the correct offsets.
 */
// static void handle_command_packet(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len);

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
