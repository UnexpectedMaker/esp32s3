/* SPDX-FileCopyrightText: 2026 Unexpected Maker board package contributors */
/* SPDX-License-Identifier: MIT */

#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_board_periph.h"
#include "um_max17048.h"

#define MAX17048_I2C_ADDR        0x36
#define MAX17048_MAX_SCL_HZ      400000
#define MAX17048_I2C_TIMEOUT_MS  100

/* MAX17048/MAX17049 datasheet register map. Words are transferred MSB first. */
#define MAX17048_REG_VCELL    0x02
#define MAX17048_REG_SOC      0x04
#define MAX17048_REG_MODE     0x06
#define MAX17048_REG_VERSION  0x08
#define MAX17048_REG_CONFIG   0x0c
#define MAX17048_REG_CRATE    0x16

#define MAX17048_MODE_QUICK_START  (1U << 14)
#define MAX17048_MODE_EN_SLEEP     (1U << 13)
#define MAX17048_CONFIG_SLEEP      (1U << 7)
#define MAX17048_CONFIG_ALRT       (1U << 5)
#define MAX17048_CONFIG_ATHD_MASK  0x1fU

struct um_max17048 {
    i2c_master_dev_handle_t  dev;
    const char              *peripheral_name;
    SemaphoreHandle_t        lock;
};

static esp_err_t max17048_lock(um_max17048_handle_t handle)
{
    if (handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (handle->dev == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    return xSemaphoreTake(handle->lock, portMAX_DELAY) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT;
}

static esp_err_t max17048_read_word(um_max17048_handle_t handle, uint8_t reg, uint16_t *value)
{
    uint8_t data[2];
    esp_err_t ret = i2c_master_transmit_receive(handle->dev, &reg, sizeof(reg), data, sizeof(data),
                                               MAX17048_I2C_TIMEOUT_MS);
    if (ret == ESP_OK) {
        *value = ((uint16_t)data[0] << 8) | data[1];
    }
    return ret;
}

static esp_err_t max17048_write_word(um_max17048_handle_t handle, uint8_t reg, uint16_t value)
{
    const uint8_t data[] = {reg, (uint8_t)(value >> 8), (uint8_t)value};
    return i2c_master_transmit(handle->dev, data, sizeof(data), MAX17048_I2C_TIMEOUT_MS);
}

static esp_err_t max17048_read(um_max17048_handle_t handle, uint8_t reg, uint16_t *value)
{
    if (value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = max17048_lock(handle);
    if (ret == ESP_OK) {
        ret = max17048_read_word(handle, reg, value);
        xSemaphoreGive(handle->lock);
    }
    return ret;
}

static esp_err_t max17048_update_config_locked(um_max17048_handle_t handle, uint16_t mask, uint16_t bits)
{
    uint16_t config;
    esp_err_t ret = max17048_read_word(handle, MAX17048_REG_CONFIG, &config);
    if (ret == ESP_OK) {
        ret = max17048_write_word(handle, MAX17048_REG_CONFIG, (config & ~mask) | bits);
    }
    return ret;
}

static esp_err_t max17048_update_config(um_max17048_handle_t handle, uint16_t mask, uint16_t bits)
{
    esp_err_t ret = max17048_lock(handle);
    if (ret == ESP_OK) {
        ret = max17048_update_config_locked(handle, mask, bits);
        xSemaphoreGive(handle->lock);
    }
    return ret;
}

esp_err_t um_max17048_get_cell_voltage(um_max17048_handle_t handle, float *volts)
{
    if (volts == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint16_t raw;
    esp_err_t ret = max17048_read(handle, MAX17048_REG_VCELL, &raw);
    if (ret == ESP_OK) {
        *volts = raw * 78.125e-6f;
    }
    return ret;
}

esp_err_t um_max17048_get_cell_percent(um_max17048_handle_t handle, float *percent)
{
    if (percent == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint16_t raw;
    esp_err_t ret = max17048_read(handle, MAX17048_REG_SOC, &raw);
    if (ret == ESP_OK) {
        *percent = raw / 256.0f;
    }
    return ret;
}

esp_err_t um_max17048_get_charge_rate(um_max17048_handle_t handle, float *pct_per_hr)
{
    if (pct_per_hr == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint16_t raw;
    esp_err_t ret = max17048_read(handle, MAX17048_REG_CRATE, &raw);
    if (ret == ESP_OK) {
        const int32_t signed_raw = (raw & 0x8000U) ? (int32_t)raw - 0x10000 : raw;
        *pct_per_hr = signed_raw * 0.208f;
    }
    return ret;
}

esp_err_t um_max17048_get_ic_version(um_max17048_handle_t handle, uint16_t *version)
{
    return max17048_read(handle, MAX17048_REG_VERSION, version);
}

esp_err_t um_max17048_quick_start(um_max17048_handle_t handle)
{
    esp_err_t ret = max17048_lock(handle);
    if (ret != ESP_OK) {
        return ret;
    }

    uint16_t mode;
    ret = max17048_read_word(handle, MAX17048_REG_MODE, &mode);
    if (ret == ESP_OK) {
        mode = (mode & MAX17048_MODE_EN_SLEEP) | MAX17048_MODE_QUICK_START;
        ret = max17048_write_word(handle, MAX17048_REG_MODE, mode);
    }
    xSemaphoreGive(handle->lock);
    return ret;
}

esp_err_t um_max17048_set_alert_threshold(um_max17048_handle_t handle, uint8_t pct_1_to_32)
{
    if (pct_1_to_32 < 1 || pct_1_to_32 > 32) {
        return ESP_ERR_INVALID_ARG;
    }
    return max17048_update_config(handle, MAX17048_CONFIG_ATHD_MASK, 32 - pct_1_to_32);
}

esp_err_t um_max17048_is_alert_active(um_max17048_handle_t handle, bool *active)
{
    if (active == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint16_t config;
    esp_err_t ret = max17048_read(handle, MAX17048_REG_CONFIG, &config);
    if (ret == ESP_OK) {
        *active = (config & MAX17048_CONFIG_ALRT) != 0;
    }
    return ret;
}

esp_err_t um_max17048_clear_alert(um_max17048_handle_t handle)
{
    return max17048_update_config(handle, MAX17048_CONFIG_ALRT, 0);
}

esp_err_t um_max17048_set_sleep(um_max17048_handle_t handle, bool sleep)
{
    esp_err_t ret = max17048_lock(handle);
    if (ret != ESP_OK) {
        return ret;
    }

    if (sleep) {
        ret = max17048_write_word(handle, MAX17048_REG_MODE, MAX17048_MODE_EN_SLEEP);
    }
    if (ret == ESP_OK) {
        ret = max17048_update_config_locked(handle, MAX17048_CONFIG_SLEEP, sleep ? MAX17048_CONFIG_SLEEP : 0);
    }
    xSemaphoreGive(handle->lock);
    return ret;
}

int um_max17048_bmgr_init(const char *peripheral_name, uint8_t i2c_addr, int scl_speed_hz, void **device_handle)
{
    if (peripheral_name == NULL || device_handle == NULL || i2c_addr != MAX17048_I2C_ADDR ||
        scl_speed_hz <= 0 || scl_speed_hz > MAX17048_MAX_SCL_HZ) {
        return ESP_ERR_INVALID_ARG;
    }

    um_max17048_handle_t handle = calloc(1, sizeof(*handle));
    if (handle == NULL) {
        return ESP_ERR_NO_MEM;
    }

    handle->lock = xSemaphoreCreateMutex();
    if (handle->lock == NULL) {
        free(handle);
        return ESP_ERR_NO_MEM;
    }

    void *bus = NULL;
    esp_err_t ret = esp_board_periph_ref_handle(peripheral_name, &bus);
    if (ret == ESP_OK) {
        const i2c_device_config_t i2c_config = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = i2c_addr,
            .scl_speed_hz = scl_speed_hz,
        };
        /* Register the device without probing so the board can start with the gauge unpowered. */
        ret = i2c_master_bus_add_device(bus, &i2c_config, &handle->dev);
        if (ret == ESP_OK) {
            handle->peripheral_name = peripheral_name;
            *device_handle = handle;
            return ESP_OK;
        }

        esp_err_t unref_ret = esp_board_periph_unref_handle(peripheral_name);
        if (unref_ret != ESP_OK) {
            ESP_LOGE("UM_MAX17048", "Failed to release %s after device registration failed: %d",
                     peripheral_name, unref_ret);
        }
    }

    vSemaphoreDelete(handle->lock);
    free(handle);
    return ret;
}

int um_max17048_bmgr_deinit(void *device_handle)
{
    um_max17048_handle_t handle = device_handle;
    if (handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (handle->dev != NULL) {
        esp_err_t ret = i2c_master_bus_rm_device(handle->dev);
        if (ret != ESP_OK) {
            return ret;
        }
        handle->dev = NULL;
    }

    esp_err_t ret = esp_board_periph_unref_handle(handle->peripheral_name);
    if (ret != ESP_OK) {
        return ret;
    }

    vSemaphoreDelete(handle->lock);
    free(handle);
    return ESP_OK;
}
