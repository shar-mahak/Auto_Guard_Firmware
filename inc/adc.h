#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* EXPLAIN GAIN HERE */
#define GAIN 62

/* Number of ADC channels being used */
#define ADC_CHANNEL_NUM 4

/* ADC channel read time period in ms */
#define ADC_TASK_DATA_UPDATE_MS 500
/**
 * @brief enums for accessing the ADC channels with right indexes
 */
enum adc_channel{
    ADC_BOOST_OUT,
    ADC_IGN_IN,
    ADC_IGN_OUT,
    ADC_PWR_IN
};

/**
 * @brief Check if devictree pointers are initialized sucessfully 
 * and initialize the sequence structs.
 * 
 * @return -1 - devicetree pointer not correct
 * -2 - Couldn't setup channel
 * -3 - Couldn't initialize sequence
 * 0 - Success
 */
int adc_init();

/**
 * @brief Reads ADC channel for the parameter provided and returns the
 * value in milli volts.
 * 
 * @param[in] ch one of enums from enum edc_channel
 * 
 * @return val_mv voltage converted into millivolts
 * -1 adc_read error
 * -2 adc_raw_to_millivolts_dt error
 * 
 * @note Conversion from Raw value to correct voltage not implemented
 */
int32_t read_from_channel(enum adc_channel ch);

// int adc_task_entry(void *p1, void *p2, void *p3);

#ifdef __cplusplus
}
#endif