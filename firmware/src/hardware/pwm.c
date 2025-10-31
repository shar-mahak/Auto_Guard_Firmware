#include <zephyr/logging/log.h>
#include <zephyr/drivers/pwm.h>
#include "hardware/pwm.h"

LOG_MODULE_REGISTER(pwm, LOG_LEVEL_INF);

#define AG_BOOST DT_NODELABEL(boost)
static const struct pwm_dt_spec pwm_boost = PWM_DT_SPEC_GET(AG_BOOST);
static bool pwm_initialized = false;

static bool pwm_is_duty_cycle_valid(uint8_t duty_cycle)
{
    return (duty_cycle >= PWM_DUTY_CYCLE_MIN && duty_cycle <= PWM_DUTY_CYCLE_MAX);
}

int pwm_init(void)
{
    if (pwm_initialized) {
        return 0;
    }

    if (!pwm_is_ready_dt(&pwm_boost)) {
        LOG_ERR("PWM: Device not ready");
        return PWM_ERROR_NOT_INITIALIZED;
    }

    pwm_initialized = true;
    pwm_set_duty_cycle(10);
    LOG_INF("PWM: OK");
    return 0;
}

int pwm_set_duty_cycle(uint8_t duty_cycle)
{
    if (!pwm_initialized) {
        LOG_ERR("PWM: Not initialized");
        return PWM_ERROR_NOT_INITIALIZED;
    }

    if (!pwm_is_duty_cycle_valid(duty_cycle)) {
        LOG_ERR("PWM: Invalid duty cycle: %d", duty_cycle);
        return PWM_ERROR_INVALID_DUTY_CYCLE;
    }

    uint32_t pulse_width = (uint32_t)(duty_cycle * PWM_PERIOD_US / 100);
    int err = pwm_set_dt(&pwm_boost, PWM_PERIOD, PWM_USEC(pulse_width));
    if (err < 0) {
        LOG_ERR("PWM: Set failed: %d", err);
        return PWM_ERROR_SET_FAILED;
    }

    return 0;
}