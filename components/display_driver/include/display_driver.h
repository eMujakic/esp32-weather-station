#pragma once

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>
#include "esp_lcd_types.h"

typedef struct
{
    bool swap_xy;
    bool mirror_x;
    bool mirror_y;
} display_driver_rotation_t;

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
 * driver, applies Kconfig panel settings (gap offsets, color order, inversion,
 * orientation), turns the display on, and enables the backlight.
 *
 * @retval ESP_OK   Display driver initialized successfully (or already initialized).
 * @retval ESP_FAIL Failed to configure GPIO, acquire SPI bus, or install panel IO/driver.
 * @retval other    Error code propagated from esp_lcd panel/driver APIs.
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
 * @brief Get the underlying esp_lcd panel handle.
 *
 * @param[out] panel_handle  Pointer to store the panel handle.
 *
 * @retval ESP_OK                 Handle retrieved successfully.
 * @retval ESP_ERR_INVALID_ARG    panel_handle is NULL.
 * @retval ESP_ERR_INVALID_STATE  Display driver has not been initialized.
 *
 * @pre  display_driver_init() must have been called successfully.
 * @post *panel_handle contains the active esp_lcd panel handle on ESP_OK.
 *
 * @note Intended for graphics middleware (e.g., esp_lvgl_port). Callers
 *       must not delete or free the returned handle.
 *****************************************************************/
esp_err_t display_driver_get_panel_handle(esp_lcd_panel_handle_t *panel_handle);

/*****************************************************************
 * @brief Get the underlying esp_lcd panel IO handle.
 *
 * @param[out] io_handle  Pointer to store the panel IO handle.
 *
 * @retval ESP_OK                 Handle retrieved successfully.
 * @retval ESP_ERR_INVALID_ARG    io_handle is NULL.
 * @retval ESP_ERR_INVALID_STATE  Display driver has not been initialized.
 *
 * @pre  display_driver_init() must have been called successfully.
 * @post *io_handle contains the active esp_lcd panel IO handle on ESP_OK.
 *
 * @note Intended for graphics middleware (e.g., esp_lvgl_port). Callers
 *       must not delete or free the returned handle.
 *****************************************************************/
esp_err_t display_driver_get_io_handle(esp_lcd_panel_io_handle_t *io_handle);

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
 * @pre  display_driver_init() must be called first to configure the backlight GPIO.
 * @post Backlight GPIO output level reflects the requested state.
 *****************************************************************/
esp_err_t display_driver_set_backlight(bool on);

/*****************************************************************
 * @brief Fill the entire display with a solid RGB565 color.
 *
 * @details
 * Converts the given 16-bit RGB565 color to big-endian byte order for SPI
 * transmission and draws the full screen in horizontal strips using a static
 * DMA-capable buffer via esp_lcd_panel_draw_bitmap().
 *
 * @param[in]  color  16-bit RGB565 color in native host endianness
 *                    (e.g., 0xF800 for red, 0x07E0 for green, 0x001F for blue).
 *
 * @retval ESP_OK                 Screen fill transfers queued successfully.
 * @retval ESP_ERR_INVALID_STATE  Display driver has not been initialized.
 * @retval ESP_FAIL               Failed to draw one or more bitmap chunks.
 *
 * @pre  display_driver_init() must have been called successfully.
 * @post Display framebuffer is updated with the specified solid color.
 *
 * @note Intended primarily for hardware bring-up, screen clearing, and diagnostics.
 *       Byte-swapping for the ST7735 SPI bus is handled internally.
 *
 * @warning Not thread-safe; uses a shared static DMA buffer. Calling this
 *          function concurrently or back-to-back before prior SPI DMA transfers
 *          complete may cause visual tearing or color artifacts.
 *****************************************************************/
esp_err_t display_driver_fill_screen(uint16_t color);

/*****************************************************************
 * @brief Returns the logical width of the display in pixels.
 *
 * @return Display width in pixels, accounting for the configured
 *         screen orientation.
 *
 * @pre  None. Safe to call before display_driver_init().
 * @post None. Display driver state is unchanged.
 *
 * @note Returns a compile-time constant derived from Kconfig. For
 *       90° and 270° orientations, this returns CONFIG_DISPLAY_HEIGHT;
 *       otherwise, it returns CONFIG_DISPLAY_WIDTH.
 *****************************************************************/
uint16_t display_driver_get_width(void);

/*****************************************************************
 * @brief Returns the logical height of the display in pixels.
 *
 * @return Display height in pixels, accounting for the configured
 *         screen orientation.
 *
 * @pre  None. Safe to call before display_driver_init().
 * @post None. Display driver state is unchanged.
 *
 * @note Returns a compile-time constant derived from Kconfig. For
 *       90° and 270° orientations, this returns CONFIG_DISPLAY_WIDTH;
 *       otherwise, it returns CONFIG_DISPLAY_HEIGHT.
 *****************************************************************/
uint16_t display_driver_get_height(void);

/*****************************************************************
 * @brief Turn the display panel and backlight on or off.
 *
 * @details
 * Sequences the panel display state and backlight to avoid visual artifacts:
 * when turning on, the LCD panel is enabled before the backlight; when turning
 * off, the backlight is disabled before the LCD panel.
 *
 * @param[in] on  true to turn the display and backlight on; false to turn them off.
 *
 * @retval ESP_OK                 Display power state updated successfully.
 * @retval ESP_ERR_INVALID_STATE  Display driver has not been initialized.
 * @retval other                  Error code propagated from esp_lcd or GPIO APIs.
 *
 * @pre  display_driver_init() must have been called successfully.
 * @post Display panel and backlight (if configured) reflect the requested state on ESP_OK.
 *
 * @note If the backlight GPIO is disabled in Kconfig (CONFIG_DISPLAY_BL_GPIO < 0),
 *       only the LCD panel display state is changed.
 *****************************************************************/
esp_err_t display_driver_set_power(bool on);

/*****************************************************************
 * @brief Deinitialize the display driver and release panel resources.
 *
 * @details
 * Turns off the backlight and LCD panel, deletes the esp_lcd panel and panel IO
 * handles, and resets internal driver state. Performs best-effort cleanup so all
 * resources are released even if an intermediate step fails.
 *
 * @retval ESP_OK  Display driver deinitialized successfully (or was not initialized).
 * @retval other   First error code encountered from power-off or esp_lcd APIs.
 *
 * @pre  Any graphics middleware using the panel or IO handles (e.g., esp_lvgl_port)
 *       must be deinitialized before calling this function.
 * @post Display is powered off, internal handles are released, and the driver
 *       is marked uninitialized.
 *
 * @note Safe to call multiple times or when uninitialized. Does not deinitialize
 *       the shared SPI bus managed by board_manager, and leaves the backlight GPIO
 *       driven in its off state.
 *
 * @warning Any handles previously obtained via display_driver_get_panel_handle()
 *          or display_driver_get_io_handle() become invalid after this call.
 *****************************************************************/
esp_err_t display_driver_deinit(void);

/*****************************************************************
 * @brief Get the active display rotation configuration.
 *
 * @details
 * Retrieves the display orientation flags (swap_xy, mirror_x, and
 * mirror_y) that were configured during display_driver_init() based
 * on the Kconfig orientation setting.
 *
 * @param[out] rotation     Pointer to a display_driver_rotation_t struct
 *                          to populate with the current rotation settings.
 *
 * @retval ESP_OK                  Rotation settings retrieved successfully.
 * @retval ESP_ERR_INVALID_STATE   Display driver is not initialized.
 * @retval ESP_ERR_INVALID_ARG     rotation is NULL.
 *
 * @pre  display_driver_init() must have completed successfully, and
 *       rotation must point to a valid display_driver_rotation_t object.
 * @post On ESP_OK, *rotation holds the active swap_xy, mirror_x,
 *       and mirror_y values. On error, *rotation is left unmodified.
 *****************************************************************/
esp_err_t display_driver_get_rotation(display_driver_rotation_t *rotation);

#ifdef __cplusplus
}
#endif