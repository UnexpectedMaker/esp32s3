/* SPDX-FileCopyrightText: 2026 Unexpected Maker board package contributors */
/* SPDX-License-Identifier: MIT */

#include "sdkconfig.h"

#if CONFIG_ESP_BOARD_DEV_CUSTOM_SUPPORT && __has_include("gen_board_device_custom.h") && __has_include("um_max17048.h")
#include <stddef.h>
#include "esp_board_entry.h"
#include "gen_board_device_custom.h"
#include "um_max17048.h"

static int fuel_gauge_init(void *config, int config_size, void **device_handle)
{
    const dev_custom_fuel_gauge_config_t *cfg = config;
    if (cfg == NULL || config_size != (int)sizeof(*cfg) || cfg->peripheral_count != 1 ||
        cfg->i2c_addr != (uint8_t)cfg->i2c_addr) {
        return ESP_ERR_INVALID_ARG;
    }
    return um_max17048_bmgr_init(cfg->peripheral_name, cfg->i2c_addr, cfg->scl_speed_hz, device_handle);
}

CUSTOM_DEVICE_IMPLEMENT(fuel_gauge, fuel_gauge_init, um_max17048_bmgr_deinit);
#endif
