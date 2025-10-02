#include <zephyr/logging/log.h>
#include <zephyr/drivers/pwm.h>

#include "pwm.h"


LOG_MODULE_REGISTER(pwm, LOG_LEVEL_DBG);

#define AG_BOOST        DT_NODELABEL(boost)
static const struct pwm_dt_spec pwm_boost = PWM_DT_SPEC_GET(AG_BOOST);

int pwm_init()
{
    if (!pwm_is_ready_dt(&pwm_boost)) {
    LOG_ERR("Error: PWM device %s is not ready", pwm_boost.dev->name);
    return -1;
    }
    return 0;
}

int set_pwm_dutycycle(uint8_t duty_cycle)
{
    int err;
    if (duty_cycle < 0 || duty_cycle > 100) {
        return -1;
    }

    uint32_t pulse;
    pulse = (uint32_t)(duty_cycle * PWM_PERIOD / 100);

    LOG_INF("pwm Duty_Cycle:%u Pulse_width:%u", duty_cycle, pulse);

    err = pwm_set_dt(&pwm_boost, PWM_PERIOD, pulse);
    if(err < 0) {
        LOG_ERR("pwm_set_dt error:%x", err);
        return err;
    }
    
    return 0;
}