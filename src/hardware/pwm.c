#include <zephyr/logging/log.h>
#include <zephyr/drivers/pwm.h>

#include "hardware/pwm.h"

LOG_MODULE_REGISTER(pwm, LOG_LEVEL_INF);

// ============================================================================
// PWM STATIC DATA
// ============================================================================

#define AG_BOOST DT_NODELABEL(boost)
static const struct pwm_dt_spec pwm_boost = PWM_DT_SPEC_GET(AG_BOOST);

/* PWM initialization status */
static bool pwm_initialized = false;

// ============================================================================
// PWM HELPER FUNCTIONS
// ============================================================================

bool pwm_is_initialized(void)
{
    return pwm_initialized;
}

bool pwm_is_duty_cycle_valid(uint8_t duty_cycle)
{
    return (duty_cycle >= PWM_DUTY_CYCLE_MIN && duty_cycle <= PWM_DUTY_CYCLE_MAX);
}

// ============================================================================
// PWM MAIN FUNCTIONS
// ============================================================================

int pwm_init(void)
{
    if (pwm_initialized) {
        LOG_DBG("PWM already initialized");
        return 0;
    }

    if (!pwm_is_ready_dt(&pwm_boost)) {
        LOG_ERR("PWM device %s is not ready", pwm_boost.dev->name);
        return PWM_ERROR_NOT_INITIALIZED;
    }

    pwm_initialized = true;
    LOG_INF("PWM initialized successfully (period: %dus, frequency: %dHz)", 
            PWM_PERIOD_US, 1000000 / PWM_PERIOD_US);

    pwm_set_duty_cycle(10);
    
    return 0;
}

int pwm_set_duty_cycle(uint8_t duty_cycle)
{
    int err;
    uint32_t pulse_width;

    if (!pwm_initialized) {
        LOG_ERR("PWM not initialized");
        return PWM_ERROR_NOT_INITIALIZED;
    }

    if (!pwm_is_duty_cycle_valid(duty_cycle)) {
        LOG_ERR("Invalid duty cycle: %d (valid range: %d-%d)", 
                duty_cycle, PWM_DUTY_CYCLE_MIN, PWM_DUTY_CYCLE_MAX);
        return PWM_ERROR_INVALID_DUTY_CYCLE;
    }

    /* Calculate pulse width in microseconds */
    pulse_width = (uint32_t)(duty_cycle * PWM_PERIOD_US / 100);

    LOG_INF("Setting PWM duty cycle: %d%% (pulse width: %dus)", duty_cycle, pulse_width);

    err = pwm_set_dt(&pwm_boost, PWM_PERIOD, PWM_USEC(pulse_width));
    if (err < 0) {
        LOG_ERR("PWM set failed: %d", err);
        return PWM_ERROR_SET_FAILED;
    }

    LOG_DBG("PWM duty cycle set to %d%%", duty_cycle);
    return 0;
}