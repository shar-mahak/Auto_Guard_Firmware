#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Validation result codes
typedef enum {
    VALIDATION_SUCCESS = 0,
    VALIDATION_ERROR_NULL_POINTER = -1,
    VALIDATION_ERROR_INVALID_LENGTH = -2,
    VALIDATION_ERROR_INVALID_HEADER = -3,
    VALIDATION_ERROR_INVALID_TYPE = -4,
    VALIDATION_ERROR_INVALID_PAYLOAD = -5,
    VALIDATION_ERROR_INVALID_COMMAND = -6,
    VALIDATION_ERROR_INVALID_VALUE = -7,
    VALIDATION_ERROR_BUFFER_OVERFLOW = -8,
    VALIDATION_ERROR_INVALID_RANGE = -9,
    VALIDATION_ERROR_INVALID_FORMAT = -10
} validation_result_t;

// Packet validation limits
#define MAX_PACKET_SIZE 512
#define MIN_PACKET_SIZE 10
#define MAX_COMMAND_LENGTH 50
#define MAX_VALUE_LENGTH 20
#define MAX_IMEI_LENGTH 8
#define MAX_MAC_LENGTH 6

// ADC validation ranges (in millivolts)
#define MIN_ADC_VALUE 0
#define MAX_ADC_VALUE 3300  // 3.3V max for nRF52832
#define MIN_VOLTAGE_THRESHOLD 100  // Minimum reasonable voltage
#define MAX_VOLTAGE_THRESHOLD 3000 // Maximum reasonable voltage

/**
 * @brief Validates a packet buffer for basic safety and structure
 * 
 * @param data Pointer to packet data
 * @param data_len Length of packet data
 * @return validation_result_t Validation result code
 */
validation_result_t validate_packet_buffer(const uint8_t *data, uint16_t data_len);

/**
 * @brief Validates packet header (0x78 0x78)
 * 
 * @param data Pointer to packet data
 * @param data_len Length of packet data
 * @return validation_result_t Validation result code
 */
validation_result_t validate_packet_header(const uint8_t *data, uint16_t data_len);

/**
 * @brief Validates packet type field
 * 
 * @param packet_type Packet type value
 * @return validation_result_t Validation result code
 */
validation_result_t validate_packet_type(uint8_t packet_type);

/**
 * @brief Validates packet payload length consistency
 * 
 * @param data Pointer to packet data
 * @param data_len Actual data length
 * @param packet_type Packet type
 * @return validation_result_t Validation result code
 */
validation_result_t validate_packet_payload_length(const uint8_t *data, uint16_t data_len, uint8_t packet_type);

/**
 * @brief Validates command string format and content
 * 
 * @param command Command string to validate
 * @param max_length Maximum allowed command length
 * @return validation_result_t Validation result code
 */
validation_result_t validate_command_string(const char *command, size_t max_length);

/**
 * @brief Validates command value parameter
 * 
 * @param value_str Value string to validate
 * @param max_length Maximum allowed value length
 * @param min_val Minimum allowed numeric value
 * @param max_val Maximum allowed numeric value
 * @return validation_result_t Validation result code
 */
validation_result_t validate_command_value(const char *value_str, size_t max_length, int min_val, int max_val);

/**
 * @brief Validates IMEI data
 * 
 * @param imei Pointer to IMEI data
 * @param length IMEI length
 * @return validation_result_t Validation result code
 */
validation_result_t validate_imei_data(const uint8_t *imei, size_t length);

/**
 * @brief Validates MAC address data
 * 
 * @param mac Pointer to MAC address data
 * @param length MAC address length
 * @return validation_result_t Validation result code
 */
validation_result_t validate_mac_address(const uint8_t *mac, size_t length);

/**
 * @brief Validates MAC address string (hexadecimal format)
 * 
 * @param mac_str MAC address string to validate
 * @param max_length Maximum allowed string length
 * @return validation_result_t Validation result code
 */
validation_result_t validate_mac_address_string(const char *mac_str, size_t max_length);

/**
 * @brief Validates ADC reading value
 * 
 * @param adc_value ADC reading in millivolts
 * @param channel ADC channel identifier
 * @return validation_result_t Validation result code
 */
validation_result_t validate_adc_reading(uint16_t adc_value, uint8_t channel);

/**
 * @brief Validates string for null termination and printable characters
 * 
 * @param str String to validate
 * @param max_length Maximum allowed string length
 * @return validation_result_t Validation result code
 */
validation_result_t validate_string(const char *str, size_t max_length);

/**
 * @brief Validates numeric range
 * 
 * @param value Value to validate
 * @param min_val Minimum allowed value
 * @param max_val Maximum allowed value
 * @return validation_result_t Validation result code
 */
validation_result_t validate_numeric_range(int value, int min_val, int max_val);

/**
 * @brief Gets human-readable validation error message
 * 
 * @param result Validation result code
 * @return const char* Error message string
 */
const char* validation_error_message(validation_result_t result);

#ifdef __cplusplus
}
#endif
