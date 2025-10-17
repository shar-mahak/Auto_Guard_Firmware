#include "core/peripheral_info.h"
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_REGISTER(peripheral_info, LOG_LEVEL_INF);

peripheral_info_t peripheral_info = {0};

int peripheral_info_init(void)
{
    LOG_INF("PI: INITIALIZING");
    
    // Use the default macro defined in peripheral_info.h
    peripheral_info_t default_info = PERIPHERAL_INFO_DEFAULT;
    peripheral_info = default_info;
    
    LOG_INF("PI: INIT OK");
    
    return 0;
}
