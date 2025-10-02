#include <zephyr/logging/log.h>
#include <zephyr/drivers/adc.h>

#include "adc.h"
#include "terminal_info.h"

LOG_MODULE_REGISTER(adc, LOG_LEVEL_DBG);


/*devicetree adc channel pointers*/
const struct adc_dt_spec adc_channel_boost_out = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user),0);
const struct adc_dt_spec adc_channel_ign_in = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user),1);
const struct adc_dt_spec adc_channel_ign_out = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user),2);
const struct adc_dt_spec adc_channel_pwr_in = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user),3);

/*  */
const struct adc_dt_spec chans[ADC_CHANNEL_NUM] = {adc_channel_boost_out, adc_channel_ign_in, adc_channel_ign_out, adc_channel_pwr_in};

/* buffer for struct adc_sequence .buffer field */
int16_t sequence_buff[ADC_CHANNEL_NUM] = {0};

/* adc_sequence structs array */
struct adc_sequence sequence[ADC_CHANNEL_NUM];

extern terminal_info_t terminal_info;

int adc_init()
{
    int err;

    /* check if device is ready */
    for (size_t i=0; i < ADC_CHANNEL_NUM; i++) {
        if(!adc_is_ready_dt(&chans[i])) {
            LOG_ERR("ADC controller devivce %s not ready", chans[i].dev->name);
            return -1;
        }
    }

    /* setup channels */
    for (size_t i=0; i < ADC_CHANNEL_NUM; i++) {
        err = adc_channel_setup_dt(&chans[i]);
        if (err == -ENOTSUP) {
            LOG_ERR("adc_channel_setup_dt() err:%d", err);
        }
        else if (err < 0) {
            LOG_ERR("Could not setup channel #%d (%d)", i, err);
            return -2;
        }
    }

    /* Initialize ADC sequence */
    for (size_t i=0; i < ADC_CHANNEL_NUM; i++) {
        sequence[i].buffer = &sequence_buff[i];
        sequence[i].buffer_size = sizeof(sequence_buff[i]);

        err = adc_sequence_init_dt(&chans[i], &sequence[i]);
        if (err < 0) {
            LOG_ERR("Could not initalize sequnce");
            return -3;
        }
    }

    return 0;
}

int32_t read_from_channel(enum adc_channel ch)
{
    int err;
    int32_t val_mv;

    err = adc_read(chans[ch].dev, &sequence[ch]);
    if (err < 0) {
        LOG_ERR("Could not read (%d)", err);
        return -1;
    }

    val_mv = (int32_t)sequence_buff[ch];
    LOG_INF("ADC device_name: %s, channel %d: Raw_reading: %d", chans[ch].dev->name, chans[ch].channel_id, val_mv);    

    /* Convert raw value to mV */
    err = adc_raw_to_millivolts_dt(&chans[ch], &val_mv);
    if (err < 0) {
        LOG_WRN("(value in mV not available)\n");
        return -2;
    } else {
        LOG_INF("mV = %d", val_mv);
    }

    return val_mv;
}

// /* Thread entry: periodically read all four channels one by one and store results. */
// int adc_task_entry(void *p1, void *p2, void *p3)
// {
//     ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);

//     if (adc_init() != 0) {
//         LOG_ERR("ADC init failed, aborting thread");
//         return -1; /* Thread exits if init fails. */
//     }

//     while (true) {
//         int32_t mv = 0;

//         for (size_t i=0; i < ADC_CHANNEL_NUM; i++) {
//             mv = read_from_channel(i);
//             if (mv < 0) {
//                 LOG_ERR("Couldn't read from ADC");
//             } else {
//                 // set variables in terminal_info
//                 switch (i)
//                 {
//                     case ADC_BOOST_OUT:
//                         terminal_info.internal_batt_voltage = (int16_t)mv;
//                         break;

//                     case ADC_IGN_IN:
//                         terminal_info.ingnition_in_voltag = (int16_t)mv;
//                         break;

//                     case ADC_IGN_OUT:
//                         terminal_info.ignition_out_voltage = (int16_t)mv;
//                         break;

//                     case ADC_PWR_IN:
//                         terminal_info.power_in_voltag = (int16_t)mv;
//                         break;
//                 }
//             }
//         }
//         k_msleep(ADC_TASK_DATA_UPDATE_MS);
//     }
// }

// /* Define the thread statically; start immediately (delay 0) */
// K_THREAD_DEFINE(adc_task_tid,
//                 1024,                 /* stack size; tune per app */
//                 adc_task_entry,
//                 NULL, NULL, NULL,     /* no args */
//                 5,                    /* priority: lower number = higher prio */
//                 0,                    /* options */
//                 0);                   /* start immediately (no delay) */
