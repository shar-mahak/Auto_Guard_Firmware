
#include "communication/response_builder.h"
#include "core/terminal_info.h"
#include "core/version_api.h"
#include "version.h"
#include "utils/utils.h"
#include <zephyr/logging/log.h>
#include <string.h>
#include "core/peripheral_info.h"

#define MAX_RESPONSE_LEN 40  // Header(2) + Type(1) + Len(1) + Content(30) + CRC(2) + Stop(2) = 38, rounded to 40
#define PACKET_HEADER_LEN 2
#define PACKET_TYPE_LEN 1
#define PACKET_LENGTH_LEN 1
#define CRC_LEN 2
#define STOP_BYTES_LEN 2
#define PACKET_HEADER_BYTE1 0x78
#define PACKET_HEADER_BYTE2 0x78
#define STOP_BYTE1 0x0D
#define STOP_BYTE2 0x0A

// Packet structure offsets
#define OFFSET_HEADER_BYTE1 0
#define OFFSET_HEADER_BYTE2 1
#define OFFSET_PACKET_TYPE 2
#define OFFSET_LENGTH 3
#define OFFSET_CONTENT 4
#define OFFSET_CRC_HIGH 0  // Relative to CRC position
#define OFFSET_CRC_LOW 1   // Relative to CRC position
#define OFFSET_STOP_BYTE1 2  // Relative to CRC position
#define OFFSET_STOP_BYTE2 3  // Relative to CRC position

LOG_MODULE_REGISTER(response_builder, LOG_LEVEL_INF);

// Static response buffer to avoid dynamic allocation
static uint8_t response_buffer[MAX_RESPONSE_LEN];

extern peripheral_info_t peripheral_info; 

/**
 * @brief Build health packet response content according to ESP implementation
 * @param content_buffer Buffer to store the health content
 * @param buffer_size Size of the content buffer
 * @return Actual size of content built, or 0 on error
 */
// uint8_t build_health_response_content(uint8_t *content_buffer, uint8_t buffer_size)
// {
//     const uint8_t required_size = 17; // MAC(6) + sensor_status(1) + data_0(1) + data_1(1) + data_2(2) + data_3(2) + data_4(2) + hwversion(1) + fwversion(1) + sensor_status_ext(1)
    
//     if (!content_buffer || buffer_size < required_size) {
//         LOG_ERR("RESP: Invalid buffer for health content");
//         return 0;
//     }
    
//     uint8_t index = 0;
    
//     // Add MAC ID (6 bytes)
//     memcpy(&content_buffer[index], terminal_info.runtime.macid, 6);
//     index += 6;
    
//     // Build sensor_status byte according to protocol specification:
//     // Bit 0: ADC_IGN_OUT > 0
//     // Bit 1: ADC_IGN_IN > 0  
//     // Bit 2: Service mode
//     // Bit 3: ADC_POWER_IN > 0
//     // Bit 4: Relay status from terminal_info
//     // Bit 5: Siren status from terminal_info
//     uint8_t sensor_status = 0;
    
//     if (terminal_info.runtime.ign_out_voltage > 0) {
//         sensor_status |= 0x01; // Bit 0: ADC_IGN_OUT > 0
//     }
    
//     if (terminal_info.runtime.ign_in_voltage > 0) {
//         sensor_status |= 0x02; // Bit 1: ADC_IGN_IN > 0
//     }
    
//     if (terminal_info.config.mode_settings.mode == MODE_SERVICE) {
//         sensor_status |= 0x04; // Bit 2: Service mode
//     }
    
//     if (terminal_info.runtime.power_in_voltage > 0) {
//         sensor_status |= 0x08; // Bit 3: ADC_POWER_IN > 0
//     }
    
//     if (terminal_info.config.relay_settings.relay_status) {
//         sensor_status |= 0x10; // Bit 4: Relay status
//     }
    
//     if (terminal_info.runtime.siron_status) {
//         sensor_status |= 0x20; // Bit 5: Siren status
//     }
    
//     content_buffer[index++] = sensor_status;
    
//     // data_0: charge_sense (high 4 bits) + charge_off_count (low 4 bits)
//     uint8_t charge_sense = (terminal_info.runtime.power_in_voltage * 15) / 3300; // Scale to 0-15
//     if (charge_sense > 15) charge_sense = 15;
//     uint8_t charge_off_count = terminal_info.runtime.event_notify_settings.charge_off_trigger_count;
//     if (charge_off_count > 15) charge_off_count = 15;
//     uint8_t data_0 = (charge_sense << 4) | (charge_off_count & 0x0F);
//     content_buffer[index++] = data_0;
    
//     // data_1: RSSI value
//     uint8_t data_1 = (uint8_t)(terminal_info.runtime.rssi_val);
//     content_buffer[index++] = data_1;
    
//     // data_2: 16-bit value (placeholder - need to determine what this should be)
//     uint16_t data_2 = 0x0000; // TODO: Define what this should contain
//     content_buffer[index++] = (data_2 >> 8) & 0xFF; // High byte
//     content_buffer[index++] = data_2 & 0xFF;         // Low byte
    
//     // data_3: connection count (high byte) + disconnection count (low byte)
//     uint8_t ag_conn_count = 0;    // TODO: Get actual connection count
//     uint8_t ag_discon_count = 0;  // TODO: Get actual disconnection count
//     uint16_t data_3 = (ag_conn_count << 8) | ag_discon_count;
//     content_buffer[index++] = (data_3 >> 8) & 0xFF; // High byte
//     content_buffer[index++] = data_3 & 0xFF;         // Low byte
    
//     // data_4: reset value (high byte) + reset count (low byte)
//     uint8_t reset_value_num = 0;  // TODO: Get actual reset value
//     uint8_t reset_count = 0;      // TODO: Get actual reset count
//     uint16_t data_4 = (reset_value_num << 8) | reset_count;
//     content_buffer[index++] = (data_4 >> 8) & 0xFF; // High byte
//     content_buffer[index++] = data_4 & 0xFF;         // Low byte
    
//     // hwversion: Hardware version (decimal format, low byte only: e.g., 2.0.1 -> 201 -> 0xC9)
//     uint16_t hwversion_decimal = hardware_version_get_decimal();
//     uint8_t hwversion = (uint8_t)(hwversion_decimal & 0xFF); // Take low byte only
//     content_buffer[index++] = hwversion;
//     content_buffer[index++] = 0x00; //dummy hw ver byte
    
//     // fwversion: Firmware version (decimal format, low byte only: e.g., 2.0.1 -> 201 -> 0xC9)
//     uint16_t fwversion_decimal = firmware_version_get_decimal();
//     uint8_t fwversion = (uint8_t)(fwversion_decimal & 0xFF); // Take low byte only
//     content_buffer[index++] = fwversion;
//     content_buffer[index++] = 0x00; //dummy fw ver byte
    
//     LOG_DBG("HEALTH: HW version decimal=%u (0x%02X), FW version decimal=%u (0x%02X)", 
//             hwversion_decimal, hwversion, fwversion_decimal, fwversion);
    
//     // sensor_status_ext: Extended sensor status (placeholder)
//     // uint8_t sensor_status_ext = 0x00; // TODO: Define extended sensor status
//     // content_buffer[index++] = sensor_status_ext;

//     // protectionOff: Extended sensor status (placeholder)
//     uint8_t protectionOff = 0x00;
//     if(terminal_info.config.mode_settings.mode == MODE_MANUAL) {
//         protectionOff = 0x01;
//     }
//     content_buffer[index++] = protectionOff;

//     LOG_INF("HEALTH: MAC=%02X%02X%02X%02X%02X%02X, SENSOR=0x%02X, DATA0=0x%02X, DATA1=0x%02X, DATA2=0x%04X, DATA3=0x%04X, DATA4=0x%04X, HW=0x%02X, FW=0x%02X, protectionOff=0x%02X",
//             terminal_info.runtime.macid[0], terminal_info.runtime.macid[1],
//             terminal_info.runtime.macid[2], terminal_info.runtime.macid[3],
//             terminal_info.runtime.macid[4], terminal_info.runtime.macid[5],
//             sensor_status, data_0, data_1, data_2, data_3, data_4, hwversion, fwversion, protectionOff);
    
//     return index; // Return actual content size
// }

uint8_t build_health_response_content(uint8_t *content_buffer, uint8_t buffer_size)
{
    const uint8_t required_size = 17; // MAC(6) + sensor_status(1) + data_0(1) + data_1(1) + data_2(2) + data_3(2) + data_4(2) + hwversion(1) + fwversion(1) + sensor_status_ext(1)
    
    if (!content_buffer || buffer_size < required_size) {
        LOG_ERR("RESP: Invalid buffer for health content");
        return 0;
    }
    
    uint8_t index = 0;
    
    // Add MAC ID (6 bytes)
    memcpy(&content_buffer[index], terminal_info.runtime.macid, 6);
    reverse_array(&content_buffer[index], 6);
    index += 6;
    
    // Build sensor_status byte according to protocol specification:
    uint8_t sensor_status = 0;

    if (terminal_info.runtime.siren_settings.siren_status) {
        sensor_status |= 0x01; // Bit 0: Siren status
    }

    if (terminal_info.config.relay_settings.relay_status) {
        sensor_status |= 0x02; // Bit 1: Relay status
    }
    
    if (terminal_info.runtime.power_in_voltage > 0) {
        sensor_status |= 0x04; // Bit 2: Charge (External power connected or not)
    }

    if (terminal_info.config.mode_settings.mode == MODE_SERVICE) {
        sensor_status |= 0x08; // Bit 3: Service mode
    }

    if (terminal_info.runtime.ign_in_voltage) {
        sensor_status |= 0x10; // Bit 5,4: 01-> High
    }

    if (terminal_info.runtime.ign_out_voltage) {
        sensor_status |= 0x40; // Bit 7,6: 01 -> High
    }
    
    content_buffer[index++] = sensor_status;
    
    uint8_t charge_sense = 0x00;
    if (terminal_info.runtime.power_in_voltage > 1000) {
        charge_sense = 0x01;
    }
    uint8_t charge_off_count = terminal_info.runtime.event_notify_settings.charge_off_trigger_count;
    if (charge_off_count > 15) charge_off_count = 15;
    uint8_t data_0 = (charge_sense << 4) | (charge_off_count & 0x0F);
    content_buffer[index++] = data_0;
    
    // data_1: RSSI value
    uint8_t data_1 = (uint8_t)(terminal_info.runtime.rssi_val);
    content_buffer[index++] = data_1;
    
    // data_2: 16-bit value (placeholder - need to determine what this should be)
    if (terminal_info.runtime.int_batt_voltage > 0x0CE4) {
        terminal_info.runtime.int_batt_voltage = 0x0CE4;
    }
    uint16_t data_2 = (uint16_t)(2414 * terminal_info.runtime.int_batt_voltage / 3300); // TODO: Define what this should contain
    content_buffer[index++] = (data_2 >> 8) & 0xFF; // High byte
    content_buffer[index++] = data_2 & 0xFF;         // Low byte
    
    // data_3: connection count (high byte) + disconnection count (low byte)
    uint8_t ag_conn_count = 0;    // TODO: Get actual connection count
    uint8_t ag_discon_count = 0;  // TODO: Get actual disconnection count
    uint16_t data_3 = (ag_conn_count << 8) | ag_discon_count;
    content_buffer[index++] = (data_3 >> 8) & 0xFF; // High byte
    content_buffer[index++] = data_3 & 0xFF;         // Low byte
    
    // data_4: reset value (high byte) + reset count (low byte)
    uint8_t reset_value_num = 0;  // TODO: Get actual reset value
    uint8_t reset_count = 0;      // TODO: Get actual reset count
    uint16_t data_4 = (reset_value_num << 8) | reset_count;
    content_buffer[index++] = (data_4 >> 8) & 0xFF; // High byte
    content_buffer[index++] = data_4 & 0xFF;         // Low byte
    
    // hwversion: Hardware version (decimal format, low byte only: e.g., 2.0.1 -> 201 -> 0xC9)
    uint16_t hwversion_decimal = hardware_version_get_decimal();
    uint8_t hwversion = (uint8_t)(hwversion_decimal & 0xFF); // Take low byte only
    content_buffer[index++] = hwversion;
    content_buffer[index++] = 0x00; //dummy hw ver byte
    
    // fwversion: Firmware version (decimal format, low byte only: e.g., 2.0.1 -> 201 -> 0xC9)
    uint16_t fwversion_decimal = firmware_version_get_decimal();
    uint8_t fwversion = (uint8_t)(fwversion_decimal & 0xFF); // Take low byte only
    content_buffer[index++] = fwversion;
    content_buffer[index++] = 0x00; //dummy fw ver byte
    
    LOG_DBG("HEALTH: HW version decimal=%u (0x%02X), FW version decimal=%u (0x%02X)", 
            hwversion_decimal, hwversion, fwversion_decimal, fwversion);
    
    // protectionOff: Extended sensor status (placeholder)
    uint8_t protectionOff = 0x00;
    if(terminal_info.config.mode_settings.mode == MODE_MANUAL) {
        protectionOff = 0x01;
    }
    content_buffer[index++] = protectionOff;

    LOG_INF("HEALTH: MAC=%02X%02X%02X%02X%02X%02X, SENSOR=0x%02X, DATA0=0x%02X, DATA1=0x%02X, DATA2=0x%04X, DATA3=0x%04X, DATA4=0x%04X, HW=0x%02X, FW=0x%02X, protectionOff=0x%02X",
            terminal_info.runtime.macid[0], terminal_info.runtime.macid[1],
            terminal_info.runtime.macid[2], terminal_info.runtime.macid[3],
            terminal_info.runtime.macid[4], terminal_info.runtime.macid[5],
            sensor_status, data_0, data_1, data_2, data_3, data_4, hwversion, fwversion, protectionOff);
    
    return index; // Return actual content size
}

uint8_t build_health_response_content1(uint8_t *content_buffer, uint8_t buffer_size)
{
    /**
     * @brief HEALTH RESPONSE PAYLOAD STRUCTURE
     * MAC(6) + WHITELISTED_MAC(6) + FW_VER(1) + HW_VER(1) + RSSI(1) + 
     * INT_BATT_V(1) + PWR_IN_V(1) + IGN_IN_V(1) + IGN_OUT_V(1) + 
     * BOOST_OUT_V(1) + RELAY_SIREN_FLAGS(1) + STATUS_FLAGS(1) = 18 bytes
     */
    const uint8_t REQUIRED_SIZE = 18;
    uint8_t index = 0;

    // Validate buffer before proceeding
    if (!content_buffer || buffer_size < REQUIRED_SIZE) {
        LOG_ERR("RESP: Invalid buffer");
        return 0;
    }

    // Firmware version (1 byte)
    content_buffer[index++] = (uint8_t)firmware_version_1byte();

    // Hardware version (1 byte)
    content_buffer[index++] = (uint8_t)hardware_version_1byte();

    // Voltage readings (5 bytes) - scaled by /100
    content_buffer[index++] = (uint8_t)(terminal_info.runtime.int_batt_voltage / 100);
    content_buffer[index++] = (uint8_t)(terminal_info.runtime.power_in_voltage / 100);
    content_buffer[index++] = (uint8_t)(terminal_info.runtime.ign_in_voltage / 100);
    content_buffer[index++] = (uint8_t)(terminal_info.runtime.ign_out_voltage / 100);

    /**
     * Relay/Siren status byte (1 byte):
     * bit0     : Relay state (1=ON, 0=OFF)
     * bit1-3   : Relay state change reason
     * bit4     : Siren state (1=ON, 0=OFF)
     * bit5-7   : Siren state change reason
     */
    content_buffer[index++] = 
        (terminal_info.config.relay_settings.relay_status & 0x01) |
        ((terminal_info.config.relay_settings.relay_triggered_mode & 0x07) << 1) |
        ((terminal_info.runtime.siren_settings.siren_status & 0x01) << 4) |
        ((terminal_info.runtime.siren_settings.siren_triggered_mode & 0x07) << 5);

    /**
     * System status flags byte (1 byte):
     * bit0     : Relay ON pending
     * bit1     : AG BLE status (1=Connected, 0=Advertising)
     * bit2-3   : Operating mode
     * bit4     : AG external power connected
     * bit5     : Peripheral external power connected
     * bit6     : BLE Security enabled
     * bit7     : Reserved
     */
    content_buffer[index++] = 
        (terminal_info.config.relay_settings.relay_on_pending & 0x01) |
        ((peripheral_info.ble_connected & 0x01) << 1) |
        ((terminal_info.config.mode_settings.mode & 0x03) << 2) |
        (((terminal_info.runtime.power_in_voltage > 1000) & 0x01) << 4) |
        ((peripheral_info.charger_connected & 0x01) << 5) |
        ((terminal_info.config.ble_security_settings.ble_security_enabled & 0x01) << 6);

    if (terminal_info.config.debug_data_enabled) {
        // Extra debug data only if adding debug data is enabled

        content_buffer[index++] = (uint8_t)terminal_info.runtime.rssi_val; // RSSI - Connection strength indicator (1 byte)
        
    }
    return index; // Should always be REQUIRED_SIZE (18)
}

/**
 * @brief Get response packet type from input packet type
 * @param packet_type Input packet type
 * @return Response packet type
 */
static uint8_t get_response_packet_type(uint8_t packet_type)
{
    switch (packet_type) {
        case 0x01: return 0x02;  // GW_HEALTH_PACKET response
        case 0x03: return 0x04;  // COMMAND_PACKET response
        default:   return packet_type;  // Pass through other types
    }
}

/**
 * @brief Build response packet using static buffer
 * @param packet_type Input packet type (0x01 or 0x03)
 * @param info_content Response content data
 * @param info_content_len Length of response content
 * @param response_len Output parameter for total response length
 * @return Pointer to response buffer or NULL on error
 */
uint8_t *get_response_packet(uint8_t packet_type, const uint8_t *info_content, uint8_t info_content_len, uint8_t *response_len)
{
    // Input validation
    if (response_len == NULL) {
        LOG_ERR("RESP: NULL response_len pointer");
        return NULL;
    }

    if (info_content_len > 0 && info_content == NULL) {
        LOG_ERR("RESP: NULL content with non-zero length");
        return NULL;
    }

    // Calculate total packet length
    *response_len = PACKET_HEADER_LEN + PACKET_TYPE_LEN + PACKET_LENGTH_LEN + 
                    info_content_len + CRC_LEN + STOP_BYTES_LEN;
    
    // Check if response fits in static buffer
    if (*response_len > MAX_RESPONSE_LEN) {
        LOG_ERR("RESP: TOO LARGE (%d > %d)", *response_len, MAX_RESPONSE_LEN);
        return NULL;
    }

    // Clear buffer
    memset(response_buffer, 0, *response_len);

    // Build packet header
    response_buffer[OFFSET_HEADER_BYTE1] = PACKET_HEADER_BYTE1;
    response_buffer[OFFSET_HEADER_BYTE2] = PACKET_HEADER_BYTE2;
    response_buffer[OFFSET_PACKET_TYPE] = get_response_packet_type(packet_type);
    response_buffer[OFFSET_LENGTH] = info_content_len + CRC_LEN;  // Length includes CRC

    // Copy content if present
    if (info_content && info_content_len > 0) {
        memcpy(&response_buffer[OFFSET_CONTENT], info_content, info_content_len);
    }

    // Calculate CRC over: packet_type + length + content
    uint16_t crc = generate_packet_CRC_16(response_buffer, OFFSET_PACKET_TYPE, info_content_len + 2);
    crc = swap_uint16_endian(crc);

    // Add CRC and stop bytes
    uint8_t crc_pos = OFFSET_CONTENT + info_content_len;
    response_buffer[crc_pos + OFFSET_CRC_HIGH] = (crc >> 8) & 0xFF;
    response_buffer[crc_pos + OFFSET_CRC_LOW] = crc & 0xFF;
    response_buffer[crc_pos + OFFSET_STOP_BYTE1] = STOP_BYTE1;
    response_buffer[crc_pos + OFFSET_STOP_BYTE2] = STOP_BYTE2;

    LOG_HEXDUMP_INF(response_buffer, *response_len, "RESP PKT");

    return response_buffer;
}

