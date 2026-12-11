/* SPDX-FileCopyrightText: 2026 Unexpected Maker board package contributors */
/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Opaque MAX17048 handle owned by ESP Board Manager.
 *
 * Obtain the handle for `fuel_gauge` after initialization. The gauge APIs
 * serialize access from FreeRTOS tasks. Finish all calls before deinitializing
 * the device or board.
 */
typedef struct um_max17048 *um_max17048_handle_t;

/**
 * @brief  Read the cell voltage in volts.
 *
 * @param[in]   handle  Fuel gauge handle.
 * @param[out]  volts   Cell voltage. Written on success.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null argument, or a driver error.
 */
esp_err_t um_max17048_get_cell_voltage(um_max17048_handle_t handle, float *volts);

/**
 * @brief  Read the state of charge as reported by the gauge, in percent.
 *
 * @param[in]   handle   Fuel gauge handle.
 * @param[out]  percent  State of charge. Written on success.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null argument, or a driver error.
 */
esp_err_t um_max17048_get_cell_percent(um_max17048_handle_t handle, float *percent);

/**
 * @brief  Read the rate of change in state of charge in percent per hour.
 *
 * @param[in]   handle      Fuel gauge handle.
 * @param[out]  pct_per_hr  Signed rate, with negative values for discharge. Written on success.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null argument, or a driver error.
 */
esp_err_t um_max17048_get_charge_rate(um_max17048_handle_t handle, float *pct_per_hr);

/**
 * @brief  Read the IC production version.
 *
 * @param[in]   handle   Fuel gauge handle.
 * @param[out]  version  Raw VERSION register. Written on success.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null argument, or a driver error.
 */
esp_err_t um_max17048_get_ic_version(um_max17048_handle_t handle, uint16_t *version);

/**
 * @brief  Restart the fuel gauge's state-of-charge calculation.
 *
 * @param[in]  handle  Fuel gauge handle.
 * @return  ESP_OK when the command is written, ESP_ERR_INVALID_ARG for a null handle,
 *          or a driver error.
 */
esp_err_t um_max17048_quick_start(um_max17048_handle_t handle);

/**
 * @brief  Set the low state-of-charge alert threshold.
 *
 * @param[in]  handle       Fuel gauge handle.
 * @param[in]  pct_1_to_32  Threshold in whole percent, from 1 through 32.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null handle or out-of-range
 *          threshold, or a driver error.
 */
esp_err_t um_max17048_set_alert_threshold(um_max17048_handle_t handle, uint8_t pct_1_to_32);

/**
 * @brief  Read the latched alert flag in CONFIG.
 *
 * @param[in]   handle  Fuel gauge handle.
 * @param[out]  active  True when CONFIG.ALRT is set. Written on success.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null argument, or a driver error.
 */
esp_err_t um_max17048_is_alert_active(um_max17048_handle_t handle, bool *active);

/**
 * @brief  Clear CONFIG.ALRT to deassert the active-low alert pin.
 *
 * @param[in]  handle  Fuel gauge handle.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null handle, or a driver error.
 */
esp_err_t um_max17048_clear_alert(um_max17048_handle_t handle);

/**
 * @brief  Enter or exit sleep mode. The gauge suspends measurements during sleep.
 *
 * @param[in]  handle  Fuel gauge handle.
 * @param[in]  sleep   True to enable and enter sleep, false to wake the gauge.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null handle, or a driver error.
 */
esp_err_t um_max17048_set_sleep(um_max17048_handle_t handle, bool sleep);

/**
 * @brief  Create the BMGR fuel gauge handle on a named I2C bus without probing.
 *
 * @param[in]   peripheral_name  BMGR I2C peripheral name. Keep it valid until deinitialization.
 * @param[in]   i2c_addr         Seven-bit MAX17048 address (0x36).
 * @param[in]   scl_speed_hz     I2C clock, from 1 through 400000 Hz.
 * @param[out]  device_handle    Fuel gauge handle. Written on success.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for invalid arguments, ESP_ERR_NO_MEM
 *          if allocation fails, or an error from BMGR or the I2C driver.
 */
int um_max17048_bmgr_init(const char *peripheral_name, uint8_t i2c_addr, int scl_speed_hz, void **device_handle);

/**
 * @brief  Remove the fuel gauge from the I2C bus and release its BMGR peripheral reference.
 *
 * @param[in]  device_handle  Fuel gauge handle. Finish all gauge calls before deinitialization.
 * @return  ESP_OK on success, ESP_ERR_INVALID_ARG for a null handle, or an error from BMGR
 *          or the I2C driver.
 */
int um_max17048_bmgr_deinit(void *device_handle);

#ifdef __cplusplus
}
#endif
