#include <zephyr/logging/log.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/kernel.h>
#include <stdbool.h>

#include "hardware/adc.h"
#include "core/terminal_info.h"

LOG_MODULE_REGISTER(adc, LOG_LEVEL_INF);

// ============================================================================
// ADC STATIC DATA
// ============================================================================

/* Devicetree ADC channel specifications - stored in flash */
static const struct adc_dt_spec adc_channels[ADC_CHANNEL_NUM] = {
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0), /* ADC_PWR_IN */
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 1), /* ADC_INT_BATT */
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 2), /* ADC_IGN_OUT */
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 3), /* ADC_IGN_IN */
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 4)  /* ADC_BOOST_OUT */
};

/* Buffer for ADC sequence readings - aligned for optimal performance */
static int16_t adc_buffer[ADC_CHANNEL_NUM] __aligned(4);

/* ADC sequence structs - stored in RAM for performance */
static struct adc_sequence adc_sequences[ADC_CHANNEL_NUM];

/* ADC initialization status */
static bool adc_initialized = false;

int adc_init(void)
{
    int err;

    if (adc_initialized) {
        LOG_DBG("ADC already initialized");
        return 0;
    }

    LOG_INF("Initializing ADC with %d channels", ADC_CHANNEL_NUM);

    /* Check if all ADC devices are ready */
    for (size_t i = 0; i < ADC_CHANNEL_NUM; i++) {
        if (!adc_is_ready_dt(&adc_channels[i])) {
            LOG_ERR("ADC controller device %s not ready", adc_channels[i].dev->name);
            return ADC_ERROR_NOT_INITIALIZED;
        }
    }

    /* Setup all ADC channels */
    for (size_t i = 0; i < ADC_CHANNEL_NUM; i++) {
        err = adc_channel_setup_dt(&adc_channels[i]);
        if (err < 0) {
            LOG_ERR("Could not setup channel #%zu (%d)", i, err);
            return ADC_ERROR_READ_FAILED;
        }
    }

    /* Initialize ADC sequences */
    for (size_t i = 0; i < ADC_CHANNEL_NUM; i++) {
        adc_sequences[i].buffer = &adc_buffer[i];
        adc_sequences[i].buffer_size = sizeof(adc_buffer[i]);

        err = adc_sequence_init_dt(&adc_channels[i], &adc_sequences[i]);
        if (err < 0) {
            LOG_ERR("Could not initialize sequence for channel #%zu", i);
            return ADC_ERROR_CONVERSION_FAILED;
        }
    }

    adc_initialized = true;
    LOG_INF("ADC initialized successfully with %d channels", ADC_CHANNEL_NUM);
    return 0;
}

// ============================================================================
// ADC HELPER FUNCTIONS
// ============================================================================

static bool adc_is_channel_valid(adc_channel_t ch)
{
    return (ch < ADC_CHANNEL_COUNT);
}

// ============================================================================
// ADC MAIN FUNCTIONS
// ============================================================================

static int32_t adc_read_channel(adc_channel_t ch)
{
    int err;
    int32_t val_mv;

    if (!adc_initialized) {
        LOG_ERR("ADC not initialized");
        return ADC_ERROR_NOT_INITIALIZED;
    }

    if (!adc_is_channel_valid(ch)) {
        LOG_ERR("Invalid ADC channel: %d", ch);
        return ADC_ERROR_INVALID_CHANNEL;
    }

    /* Read ADC value */
    err = adc_read(adc_channels[ch].dev, &adc_sequences[ch]);
    if (err < 0) {
        LOG_ERR("Could not read channel %d (%d)", ch, err);
        return ADC_ERROR_READ_FAILED;
    }

    val_mv = (int32_t)adc_buffer[ch];

    /* Convert raw value to mV */
    err = adc_raw_to_millivolts_dt(&adc_channels[ch], &val_mv);
    if (err < 0) {
        LOG_WRN("Raw to mV conversion failed for channel %d", ch);
        return ADC_ERROR_CONVERSION_FAILED;
    }

    /* Apply gain factor to get final voltage */
    //val_mv = (val_mv * ADC_GAIN) / 1000;  // ADC_GAIN (62) represents gain factor, multiply then divide by 1000

    /* Validate voltage range */
    if (val_mv < ADC_MIN_MV || val_mv > ADC_MAX_MV) {
        LOG_WRN("ADC reading out of range: %d mV (channel %d)", val_mv, ch);
    }

    LOG_DBG("ADC channel %d: %d mV", ch, val_mv);
    return val_mv;
}

int adc_update_terminal_info(void)
{
    extern terminal_info_t terminal_info;
    int32_t voltage;
    
    if (!adc_initialized) {
        LOG_ERR("ADC not initialized");
        return ADC_ERROR_NOT_INITIALIZED;
    }
    
    // Read power input voltage (AIN2)
    voltage = adc_read_channel(ADC_PWR_IN);
    if (voltage >= 0) {
        terminal_info.runtime.power_in_voltage = (uint32_t)voltage;
    }
    
    // Read internal battery voltage (AIN3) - NEW
    voltage = adc_read_channel(ADC_INT_BATT);
    if (voltage >= 0) {
        terminal_info.runtime.int_batt_voltage = (uint32_t)voltage;
    }
    
    // Read ignition output voltage (AIN4)
    voltage = adc_read_channel(ADC_IGN_OUT);
    if (voltage >= 0) {
        terminal_info.runtime.ign_out_voltage = (uint32_t)voltage;
    }
    
    // Read ignition input voltage (AIN5)
    voltage = adc_read_channel(ADC_IGN_IN);
    if (voltage >= 0) {
        terminal_info.runtime.ign_in_voltage = (uint32_t)voltage;
    }
    
    // Read boost output voltage (AIN6)
    voltage = adc_read_channel(ADC_BOOST_OUT);
    if (voltage >= 0) {
        terminal_info.runtime.boost_out_voltage = (uint32_t)voltage;
    }
    
    LOG_DBG("ADC: Updated terminal_info with all voltage readings");
    return 0;
}
