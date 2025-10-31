#include "core/peripheral_info.h"
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_REGISTER(peripheral_info, LOG_LEVEL_INF);

peripheral_info_t peripheral_info = {0};

int peripheral_info_init(void)
{
    peripheral_info_t default_info = PERIPHERAL_INFO_DEFAULT;
    memcpy(&peripheral_info, &default_info, sizeof(peripheral_info_t));
    return 0;
}
