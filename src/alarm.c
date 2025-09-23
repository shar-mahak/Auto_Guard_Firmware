#include <zephyr/drivers/counter.h>
#include <zephyr/device.h>

#include "alarm.h"

struct counter_alarm_cfg alarm_cfg; // Configuration for alarm 
// #if defined(CONFIG_COUNTER_NRF_RTC)
#define TIMER DT_NODELABEL(rtc0)
// #endif
const struct device *const counter_dev = DEVICE_DT_GET(TIMER);
#define ALARM_CHANNEL_ID 0


static void test_counter_interrupt_fn(const struct device *counter_dev,
				      uint8_t chan_id, uint32_t ticks,
				      void *user_data)
{
    int err;
    uint32_t now_ticks;

    err = counter_get_value(counter_dev, &now_ticks);
	if (err) {
		printk("Failed to read counter value (err %d)", err);
		return;
	}

    // perform action on alarm trigger
    printk("\n\n!!! Alarm triggered !!!\n\n");
}

uint8_t init_alarm_counter(uint8_t delay)
{
    const struct device *const counter_dev = DEVICE_DT_GET(TIMER);
	int err;
    #define DELAY delay*1000000 // converting delay
	printk("Init alarm\n\n");

	if (!device_is_ready(counter_dev)) {
		printk("device not ready.\n");
		return -1;
	}

    err = counter_start(counter_dev);

	alarm_cfg.flags = 0;
	alarm_cfg.ticks = counter_us_to_ticks(counter_dev, DELAY);
	alarm_cfg.callback = test_counter_interrupt_fn;
	alarm_cfg.user_data = &alarm_cfg;

    return err;
}

void set_alarm(void)
{
    int err;
    err = counter_set_channel_alarm(counter_dev, ALARM_CHANNEL_ID, &alarm_cfg);
	printk("Set alarm in %u sec (%u ticks)\n",
	       (uint32_t)(counter_ticks_to_us(counter_dev,
					   alarm_cfg.ticks) / USEC_PER_SEC),
	       alarm_cfg.ticks);

	if (-EINVAL == err) {
		printk("Alarm settings invalid\n");
	} else if (-ENOTSUP == err) {
		printk("Alarm setting request not supported\n");
	} else if (err != 0) {
		printk("Error\n");
	}
}