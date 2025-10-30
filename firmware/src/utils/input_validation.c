#include "utils/input_validation.h"
#include <zephyr/logging/log.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

LOG_MODULE_REGISTER(input_validation, LOG_LEVEL_INF);

validation_result_t validate_packet_buffer(const uint8_t *data, uint16_t data_len)
{
    // Check for null pointer
    if (data == NULL) {
        LOG_ERR("Packet data pointer is NULL");
        return VALIDATION_ERROR_NULL_POINTER;
    }

    // Check for reasonable length bounds
    if (data_len < MIN_PACKET_SIZE) {
        LOG_WRN("Packet too short: %d bytes (minimum: %d)", data_len, MIN_PACKET_SIZE);
        return VALIDATION_ERROR_INVALID_LENGTH;
    }

    if (data_len > MAX_PACKET_SIZE) {
        LOG_WRN("Packet too large: %d bytes (maximum: %d)", data_len, MAX_PACKET_SIZE);
        return VALIDATION_ERROR_INVALID_LENGTH;
    }

    // Check for proper alignment (should be word-aligned for efficiency)
    if ((uintptr_t)data & 0x1) {
        LOG_WRN("Packet data not properly aligned: %p", data);
        return VALIDATION_ERROR_INVALID_LENGTH;
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_packet_header(const uint8_t *data, uint16_t data_len)
{
    validation_result_t result = validate_packet_buffer(data, data_len);
    if (result != VALIDATION_SUCCESS) {
        return result;
    }

    // Validate header bytes
    if (data[0] != 0x78 || data[1] != 0x78) {
        LOG_WRN("Invalid packet header: 0x%02X 0x%02X (expected: 0x78 0x78)", 
                data[0], data[1]);
        return VALIDATION_ERROR_INVALID_HEADER;
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_packet_type(uint8_t packet_type)
{
    switch (packet_type) {
        case 0x01: // PACKET_TYPE_STATUS
        case 0x03: // PACKET_TYPE_COMMAND
            return VALIDATION_SUCCESS;
        default:
            LOG_WRN("Invalid packet type: 0x%02X", packet_type);
            return VALIDATION_ERROR_INVALID_TYPE;
    }
}

validation_result_t validate_packet_payload_length(const uint8_t *data, uint16_t data_len, uint8_t packet_type)
{
    validation_result_t result = validate_packet_header(data, data_len);
    if (result != VALIDATION_SUCCESS) {
        return result;
    }

    if (data_len < 4) {
        LOG_WRN("Packet too short for payload length field");
        return VALIDATION_ERROR_INVALID_LENGTH;
    }

    uint8_t declared_payload_len = data[3]; // OFFSET_PAYLOAD_LEN
    // Packet Length = Information Content + Error Check
    // Total packet = Header(2) + Type(1) + Length(1) + Information Content + Error Check(2) + Stop Bit(2)
    // Total packet = 6 + Packet Length
    uint16_t declared_total_len = 6 + declared_payload_len;

    // Check if declared length matches actual length
    if (declared_total_len != data_len) {
        LOG_WRN("Packet length mismatch: declared %d, actual %d", 
                declared_total_len, data_len);
        return VALIDATION_ERROR_INVALID_PAYLOAD;
    }

    // Validate payload length based on packet type
    switch (packet_type) {
        case 0x01: // GW HEALTH packet
            // Information Content: IMEI(8) + status(1) + speed(1) = 10 bytes
            // Error Check: 2 bytes
            // Total Packet Length = 10 + 2 = 12 bytes
            if (declared_payload_len < 12) {
                LOG_WRN("GW Health packet payload too short: %d (expected: 12)", declared_payload_len);
                return VALIDATION_ERROR_INVALID_PAYLOAD;
            }
            break;
        case 0x03: // COMMAND packet
            // Information Content: MAC(6) + command string (variable)
            // Error Check: 2 bytes
            // Minimum: MAC(6) + empty command(0) + error_check(2) = 8 bytes
            if (declared_payload_len < 8) {
                LOG_WRN("Command packet payload too short: %d (minimum: 8)", declared_payload_len);
                return VALIDATION_ERROR_INVALID_PAYLOAD;
            }
            break;
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_command_string(const char *command, size_t max_length)
{
    if (command == NULL) {
        LOG_ERR("Command string is NULL");
        return VALIDATION_ERROR_NULL_POINTER;
    }

    size_t cmd_len = strlen(command);
    if (cmd_len == 0) {
        LOG_WRN("Command string is empty");
        return VALIDATION_ERROR_INVALID_COMMAND;
    }

    if (cmd_len > max_length) {
        LOG_WRN("Command string too long: %zu (max: %zu)", cmd_len, max_length);
        return VALIDATION_ERROR_INVALID_COMMAND;
    }

    // Check for valid characters (alphanumeric, underscore, and comma for command-value separation)
    for (size_t i = 0; i < cmd_len; i++) {
        if (!isalnum(command[i]) && command[i] != '_' && command[i] != ',') {
            LOG_WRN("Invalid character in command: '%c' at position %zu", command[i], i);
            return VALIDATION_ERROR_INVALID_COMMAND;
        }
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_command_value(const char *value_str, size_t max_length, int min_val, int max_val)
{
    if (value_str == NULL) {
        LOG_ERR("Value string is NULL");
        return VALIDATION_ERROR_NULL_POINTER;
    }

    size_t value_len = strlen(value_str);
    if (value_len > max_length) {
        LOG_WRN("Value string too long: %zu (max: %zu)", value_len, max_length);
        return VALIDATION_ERROR_INVALID_VALUE;
    }

    // Check if it's a valid number
    if (value_len == 0) {
        LOG_WRN("Value string is empty");
        return VALIDATION_ERROR_INVALID_VALUE;
    }

    // Check for valid numeric characters (0-9 only for numeric values)
    for (size_t i = 0; i < value_len; i++) {
        if (!isdigit(value_str[i])) {
            LOG_WRN("Invalid character in value: '%c' at position %zu", value_str[i], i);
            return VALIDATION_ERROR_INVALID_VALUE;
        }
    }

    // Convert to integer and validate range
    int value = 0;
    for (size_t i = 0; i < value_len; i++) {
        value = value * 10 + (value_str[i] - '0');
        // Check for overflow
        if (value < 0) {
            LOG_WRN("Value overflow during conversion");
            return VALIDATION_ERROR_INVALID_VALUE;
        }
    }

    if (value < min_val || value > max_val) {
        LOG_WRN("Value out of range: %d (valid range: %d-%d)", value, min_val, max_val);
        return VALIDATION_ERROR_INVALID_RANGE;
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_imei_data(const uint8_t *imei, size_t length)
{
    if (imei == NULL) {
        LOG_ERR("IMEI data pointer is NULL");
        return VALIDATION_ERROR_NULL_POINTER;
    }

    if (length != MAX_IMEI_LENGTH) {
        LOG_WRN("Invalid IMEI length: %zu (expected: %d)", length, MAX_IMEI_LENGTH);
        return VALIDATION_ERROR_INVALID_LENGTH;
    }

    // Check for all zeros (invalid IMEI)
    bool all_zeros = true;
    for (size_t i = 0; i < length; i++) {
        if (imei[i] != 0) {
            all_zeros = false;
            break;
        }
    }

    if (all_zeros) {
        LOG_WRN("IMEI is all zeros (invalid)");
        return VALIDATION_ERROR_INVALID_FORMAT;
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_mac_address(const uint8_t *mac, size_t length)
{
    if (mac == NULL) {
        LOG_ERR("MAC address pointer is NULL");
        return VALIDATION_ERROR_NULL_POINTER;
    }

    if (length != MAX_MAC_LENGTH) {
        LOG_WRN("Invalid MAC address length: %zu (expected: %d)", length, MAX_MAC_LENGTH);
        return VALIDATION_ERROR_INVALID_LENGTH;
    }

    // Check for all zeros (invalid MAC)
    bool all_zeros = true;
    for (size_t i = 0; i < length; i++) {
        if (mac[i] != 0) {
            all_zeros = false;
            break;
        }
    }

    if (all_zeros) {
        LOG_WRN("MAC address is all zeros (invalid)");
        return VALIDATION_ERROR_INVALID_FORMAT;
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_mac_address_string(const char *mac_str, size_t max_length)
{
    if (mac_str == NULL) {
        LOG_ERR("MAC address string is NULL");
        return VALIDATION_ERROR_NULL_POINTER;
    }

    size_t mac_len = strlen(mac_str);
    if (mac_len > max_length) {
        LOG_WRN("MAC address string too long: %zu (max: %zu)", mac_len, max_length);
        return VALIDATION_ERROR_INVALID_VALUE;
    }

    if (mac_len == 0) {
        LOG_WRN("MAC address string is empty");
        return VALIDATION_ERROR_INVALID_VALUE;
    }

    // Check for valid hexadecimal characters (0-9, A-F, a-f)
    for (size_t i = 0; i < mac_len; i++) {
        char c = mac_str[i];
        if (!((c >= '0' && c <= '9') || 
              (c >= 'A' && c <= 'F') || 
              (c >= 'a' && c <= 'f'))) {
            LOG_WRN("Invalid character in MAC address: '%c' at position %zu", c, i);
            return VALIDATION_ERROR_INVALID_VALUE;
        }
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_adc_reading(uint16_t adc_value, uint8_t channel)
{
    // Basic range check
    if (adc_value > MAX_ADC_VALUE) {
        LOG_WRN("ADC reading out of range: %d mV (max: %d)", adc_value, MAX_ADC_VALUE);
        return VALIDATION_ERROR_INVALID_RANGE;
    }

    // Channel-specific validation
    switch (channel) {
        case 0: // ADC_PWR_IN
        case 1: // ADC_INT_BATT
        case 2: // ADC_IGN_OUT
        case 3: // ADC_IGN_IN
        case 4: // ADC_BOOST_OUT
            // These channels should have reasonable voltage ranges
            // Allow 0 mV (no input) but warn about suspiciously low readings
            if (adc_value > 0 && adc_value < MIN_VOLTAGE_THRESHOLD) {
                LOG_WRN("ADC channel %d reading suspiciously low: %d mV (may indicate disconnected input)", channel, adc_value);
                // Don't return error for low readings, just warn - they might be legitimate
            }
            if (adc_value > MAX_VOLTAGE_THRESHOLD) {
                LOG_WRN("ADC channel %d reading suspiciously high: %d mV", channel, adc_value);
                return VALIDATION_ERROR_INVALID_RANGE;
            }
            break;
        default:
            LOG_WRN("Invalid ADC channel: %d", channel);
            return VALIDATION_ERROR_INVALID_RANGE;
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_string(const char *str, size_t max_length)
{
    if (str == NULL) {
        LOG_ERR("String pointer is NULL");
        return VALIDATION_ERROR_NULL_POINTER;
    }

    size_t str_len = strlen(str);
    if (str_len > max_length) {
        LOG_WRN("String too long: %zu (max: %zu)", str_len, max_length);
        return VALIDATION_ERROR_INVALID_LENGTH;
    }

    // Check for printable characters only
    for (size_t i = 0; i < str_len; i++) {
        if (!isprint(str[i])) {
            LOG_WRN("Non-printable character in string: 0x%02X at position %zu", str[i], i);
            return VALIDATION_ERROR_INVALID_FORMAT;
        }
    }

    return VALIDATION_SUCCESS;
}

validation_result_t validate_numeric_range(int value, int min_val, int max_val)
{
    if (value < min_val || value > max_val) {
        LOG_WRN("Value out of range: %d (valid range: %d-%d)", value, min_val, max_val);
        return VALIDATION_ERROR_INVALID_RANGE;
    }

    return VALIDATION_SUCCESS;
}

const char* validation_error_message(validation_result_t result)
{
    switch (result) {
        case VALIDATION_SUCCESS:
            return "Validation successful";
        case VALIDATION_ERROR_NULL_POINTER:
            return "Null pointer error";
        case VALIDATION_ERROR_INVALID_LENGTH:
            return "Invalid length error";
        case VALIDATION_ERROR_INVALID_HEADER:
            return "Invalid packet header";
        case VALIDATION_ERROR_INVALID_TYPE:
            return "Invalid packet type";
        case VALIDATION_ERROR_INVALID_PAYLOAD:
            return "Invalid payload error";
        case VALIDATION_ERROR_INVALID_COMMAND:
            return "Invalid command format";
        case VALIDATION_ERROR_INVALID_VALUE:
            return "Invalid value format";
        case VALIDATION_ERROR_BUFFER_OVERFLOW:
            return "Buffer overflow detected";
        case VALIDATION_ERROR_INVALID_RANGE:
            return "Value out of valid range";
        case VALIDATION_ERROR_INVALID_FORMAT:
            return "Invalid data format";
        default:
            return "Unknown validation error";
    }
}
