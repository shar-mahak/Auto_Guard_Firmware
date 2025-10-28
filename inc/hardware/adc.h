#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

// ============================================================================
// ADC CONFIGURATION CONSTANTS
// ============================================================================

/* ADC gain factor for voltage scaling */
#define ADC_GAIN 62

/* Number of ADC channels being used */
#define ADC_CHANNEL_NUM 5

/* ADC voltage limits for validation */
#define ADC_MAX_MV 3300
#define ADC_MIN_MV 0

/* ADC error codes */
#define ADC_ERROR_NOT_INITIALIZED -1
#define ADC_ERROR_INVALID_CHANNEL -2
#define ADC_ERROR_READ_FAILED -3
#define ADC_ERROR_CONVERSION_FAILED -4

// ============================================================================
// ADC CHANNEL DEFINITIONS
// ============================================================================

/**
 * @brief ADC channel enumeration for accessing specific channels
 */
typedef enum {
    ADC_PWR_IN = 0,       /**< Power input voltage (AIN2) */
    ADC_INT_BATT = 1,     /**< Internal battery voltage (AIN3) */
    ADC_IGN_OUT = 2,      /**< Ignition output voltage (AIN4) */
    ADC_IGN_IN = 3,       /**< Ignition input voltage (AIN5) */
    ADC_BOOST_OUT = 4,    /**< Boost converter output voltage (AIN6) */
    ADC_CHANNEL_COUNT = 5 /**< Total number of ADC channels */
} adc_channel_t;

// ============================================================================
// ADC FUNCTION DECLARATIONS
// ============================================================================

/**
 * @brief Initialize ADC hardware and configure all channels
 * 
 * @return 0 on success, negative error code on failure
 * @retval ADC_ERROR_NOT_INITIALIZED if ADC device not ready
 * @retval ADC_ERROR_READ_FAILED if channel setup fails
 * @retval ADC_ERROR_CONVERSION_FAILED if sequence initialization fails
 */
int adc_init(void);

/**
 * @brief Read voltage from specified ADC channel
 * 
 * @param[in] ch ADC channel to read from
 * @return Voltage in millivolts on success, negative error code on failure
 * @retval ADC_ERROR_NOT_INITIALIZED if ADC not initialized
 * @retval ADC_ERROR_INVALID_CHANNEL if channel number is invalid
 * @retval ADC_ERROR_READ_FAILED if ADC read operation fails
 * @retval ADC_ERROR_CONVERSION_FAILED if raw to mV conversion fails
 */
int32_t adc_read_channel(adc_channel_t ch);

/**
 * @brief Update all ADC readings in terminal_info
 * 
 * This function reads all ADC channels and updates the corresponding
 * voltage fields in the global terminal_info structure.
 * 
 * @return 0 on success, negative error code on failure
 */
int adc_update_terminal_info(void);

/**
 * @brief Validate ADC channel number
 * 
 * @param[in] ch Channel number to validate
 * @return true if channel is valid, false otherwise
 */
bool adc_is_channel_valid(adc_channel_t ch);

/**
 * @brief Check if ADC is initialized and ready
 * 
 * @return true if ADC is initialized, false otherwise
 */
bool adc_is_initialized(void);

#ifdef __cplusplus
}
#endif