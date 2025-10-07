#include <zephyr/logging/log.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/kernel.h>
#include <stdbool.h>

#include "adc.h"

LOG_MODULE_REGISTER(adc, LOG_LEVEL_INF);

/* Devicetree ADC channel pointers - stored in flash */
static const struct adc_dt_spec adc_channels[ADC_CHANNEL_NUM] = {
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0), /* ADC_BOOST_OUT */
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 1), /* ADC_IGN_IN */
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 2), /* ADC_IGN_OUT */
    ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 3)  /* ADC_PWR_IN */
};

/* Buffer for ADC sequence readings - optimized size */
static int16_t adc_buffer[ADC_CHANNEL_NUM] __aligned(4);

/* ADC sequence structs - stored in RAM for performance */
static struct adc_sequence adc_sequences[ADC_CHANNEL_NUM];

/* ADC initialization status */
static bool adc_initialized = false;

int adc_init(void)
{
    int err;

    if (adc_initialized) {
        return 0; /* Already initialized */
    }

    /* Check if all ADC devices are ready */
    for (size_t i = 0; i < ADC_CHANNEL_NUM; i++) {
        if (!adc_is_ready_dt(&adc_channels[i])) {
            LOG_ERR("ADC controller device %s not ready", adc_channels[i].dev->name);
            return -1;
        }
    }

    /* Setup all ADC channels */
    for (size_t i = 0; i < ADC_CHANNEL_NUM; i++) {
        err = adc_channel_setup_dt(&adc_channels[i]);
        if (err < 0) {
            LOG_ERR("Could not setup channel #%zu (%d)", i, err);
            return -2;
        }
    }

    /* Initialize ADC sequences */
    for (size_t i = 0; i < ADC_CHANNEL_NUM; i++) {
        adc_sequences[i].buffer = &adc_buffer[i];
        adc_sequences[i].buffer_size = sizeof(adc_buffer[i]);

        err = adc_sequence_init_dt(&adc_channels[i], &adc_sequences[i]);
        if (err < 0) {
            LOG_ERR("Could not initialize sequence for channel #%zu", i);
            return -3;
        }
    }

    adc_initialized = true;
    LOG_INF("ADC initialized successfully");
    return 0;
}

bool adc_channel_valid(adc_channel_t ch)
{
    return (ch < ADC_CHANNEL_COUNT);
}

int32_t read_from_channel(adc_channel_t ch)
{
    int err;
    int32_t val_mv;

    if (!adc_initialized) {
        LOG_ERR("ADC not initialized");
        return -1;
    }

    if (!adc_channel_valid(ch)) {
        LOG_ERR("Invalid ADC channel: %d", ch);
        return -2;
    }

    err = adc_read(adc_channels[ch].dev, &adc_sequences[ch]);
    if (err < 0) {
        LOG_ERR("Could not read channel %d (%d)", ch, err);
        return -3;
    }

    val_mv = (int32_t)adc_buffer[ch];

    /* Convert raw value to mV */
    err = adc_raw_to_millivolts_dt(&adc_channels[ch], &val_mv);
    if (err < 0) {
        LOG_WRN("Raw to mV conversion failed for channel %d", ch);
        return -4;
    }

    /* Validate voltage range */
    if (val_mv < ADC_MIN_MV || val_mv > ADC_MAX_MV) {
        LOG_WRN("ADC reading out of range: %d mV", val_mv);
    }

    return val_mv;
}
