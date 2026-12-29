#pragma once

#include "esp_err.h"
#include <stdbool.h>

/*********************************************************************************
 * 							APIs supported by this module
 * 					Check function definitions for more information
 *********************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************
 * @brief Initialize the ST7735 display driver and panel hardware.
 *
 * @details
 * Configures the backlight GPIO (if enabled in Kconfig), acquires the shared
 * SPI bus from board_manager, installs the esp_lcd SPI panel IO and ST7735
 * driver, applies Kconfig panel settings (gap offsets, color order, inversion),
 * turns the display on, and enables the backlight.
 *
 * @retval ESP_OK   Display driver initialized successfully (or already initialized).
 * @retval ESP_FAIL Failed to configure GPIO, acquire SPI bus, or install panel IO/driver.
 *
 * @pre  board_manager_init() must have been called successfully to initialize the SPI bus.
 * @post Display panel is initialized, turned on, and backlight is enabled.
 *
 * @note Safe to call multiple times; subsequent calls return ESP_OK with a warning log.
 *
 * @warning Blocks for 500 ms via vTaskDelay() before enabling the backlight.
 *****************************************************************/
esp_err_t display_driver_init(void);

/*****************************************************************
 * @brief Turn the display backlight on or off.
 *
 * @details
 * Drives the configured backlight GPIO according to the active-high/active-low
 * polarity set in Kconfig. If CONFIG_DISPLAY_BL_GPIO is negative (unused),
 * this function is a no-op and returns ESP_OK.
 *
 * @param[in]  on  true to turn the backlight on, false to turn it off.
 *
 * @retval ESP_OK                   Backlight state updated (or backlight GPIO disabled).
 * @retval ESP_ERR_INVALID_ARG      Invalid GPIO number.
 * @retval ESP_ERR_INVALID_STATE    Display driver has not been initialized.
 *
 * @pre  display_driver_init() should be called first to configure the backlight GPIO.
 * @post Backlight GPIO output level reflects the requested state.
 *****************************************************************/

esp_err_t display_driver_set_backlight(bool on);

#ifdef __cplusplus
}
#endif