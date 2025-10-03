#pragma once

/* ADC gain factor for voltage scaling */
#define GAIN 62

/* Number of ADC channels being used */
#define ADC_CHANNEL_NUM 4

/* Maximum ADC reading value in mV */
#define ADC_MAX_MV 3300

/* Minimum ADC reading value in mV */
#define ADC_MIN_MV 0
/**
 * @brief enums for accessing the ADC channels with right indexes
 */
typedef enum {
    ADC_BOOST_OUT = 0,
    ADC_IGN_IN = 1,
    ADC_IGN_OUT = 2,
    ADC_PWR_IN = 3,
    ADC_CHANNEL_COUNT = 4
} adc_channel_t;

/**
 * @brief Check if devicetree pointers are initialized successfully 
 * and initialize the sequence structs.
 * 
 * @return -1 - devicetree pointer not correct
 * -2 - Couldn't setup channel
 * -3 - Couldn't initialize sequence
 * 0 - Success
 */
int adc_init(void);

/**
 * @brief Read ADC value from specified channel
 * 
 * @param[in] ch one of enums from adc_channel_t
 * @return ADC value in millivolts, or negative error code
 */
int read_from_channel(adc_channel_t ch);
