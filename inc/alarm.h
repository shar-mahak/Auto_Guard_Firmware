#pragma once

#include <stdint.h>

/**
 * @brief alarm handler
 * 
 */
// static void test_counter_interrupt_fn(const struct device *counter_dev,
// 				      uint8_t chan_id, uint32_t ticks,
// 				      void *user_data);

/**
 * @brief
 * 
 * @param[in] delay time in sec, for which alarm has to be set
 * 
 * @return 
 */
uint8_t init_alarm_counter(uint8_t delay);

/**
 * @brief
 */
void set_alarm(void);