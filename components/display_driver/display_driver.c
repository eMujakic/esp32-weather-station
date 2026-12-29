#include "display_driver.h"

#include <stdbool.h>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "board_manager.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_dev.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st7735.h"
#include "esp_log.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// tag for logging
static const char *TAG = "DISPLAY_DRIVER";

// ************ Global Data ****************

static bool s_initialized = false;
static spi_host_device_t s_spi_host = SPI_HOST_MAX;

static esp_lcd_panel_io_handle_t s_io_handle = NULL;
static esp_lcd_panel_handle_t s_panel_handle = NULL;

// ************ End Global Data ****************

// ********************************************************************
// ********************* PRIVATE HELPER FUNCTIONS *********************
// ********************************************************************

static esp_err_t display_backlight_init(void)
{
#if CONFIG_DISPLAY_BL_GPIO >= 0
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << CONFIG_DISPLAY_BL_GPIO
    };
    return gpio_config(&bk_gpio_config);
#else
    return ESP_OK;
#endif
}

// ***************************************************************
// ********************* API IMPLEMENTATIONS *********************
// ***************************************************************

esp_err_t display_driver_set_backlight(bool on)
{
    if (!s_initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

#if CONFIG_DISPLAY_BL_GPIO >= 0

#ifdef CONFIG_DISPLAY_BL_ACTIVE_HIGH
    return gpio_set_level(CONFIG_DISPLAY_BL_GPIO, on ? 1 : 0);
#else
    return gpio_set_level(CONFIG_DISPLAY_BL_GPIO, on ? 0 : 1);
#endif

#else
    return ESP_OK;
#endif
}

esp_err_t display_driver_init(void)
{
    // block multi inits
    if (s_initialized)
    {
        ESP_LOGW(TAG, "Display driver already initialized.");
        return ESP_OK;
    }

    // ================== configure backlight GPIO ==================
    esp_err_t ret = display_backlight_init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize backlight GPIO.");
        return ESP_FAIL;
    }

    // ================== get SPI bus from board_manager ==================
    s_spi_host = board_manager_get_spi_bus();

    if (s_spi_host == SPI_HOST_MAX)
    {
        ESP_LOGE(TAG, "Failed to get SPI bus from board_manager.");
        return ESP_FAIL;
    }

    // ================== install LCD panel IO ==================
    const esp_lcd_panel_io_spi_config_t io_cfg = 
    {
        .dc_gpio_num        = CONFIG_DISPLAY_DC_GPIO,
        .cs_gpio_num        = CONFIG_DISPLAY_CS_GPIO,
        .pclk_hz            = (CONFIG_DISPLAY_SPI_CLOCK_MHZ * 1000000),
        .lcd_cmd_bits       = 8,
        .lcd_param_bits     = 8,
        .spi_mode           = 0,
        .trans_queue_depth  = 10,
    };

    ret = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)s_spi_host,
        &io_cfg, &s_io_handle);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize panel IO.");
        return ESP_FAIL;
    }

    // ================== install ST7735 driver ==================
    const esp_lcd_panel_dev_config_t panel_cfg = 
    {
        .reset_gpio_num = CONFIG_DISPLAY_RST_GPIO,

#ifdef CONFIG_DISPLAY_COLOR_ORDER_BGR
        .rgb_ele_order  = LCD_RGB_ELEMENT_ORDER_BGR,
#else
        .rgb_ele_order  = LCD_RGB_ELEMENT_ORDER_RGB,
#endif
        .bits_per_pixel = 16,
    };

    ret = esp_lcd_new_panel_st7735(s_io_handle, &panel_cfg, &s_panel_handle);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "ST7735 driver init failed.");

        esp_lcd_panel_io_del(s_io_handle);
        s_io_handle = NULL;

        return ESP_FAIL;
    }

    // ================== reset and initialize st7735 panel ==================
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(s_panel_handle), TAG, "Failed to reset LCD panel.");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(s_panel_handle), TAG, "Failed to initialize LCD panel.");

    // ================== set gap ==================
    ESP_RETURN_ON_ERROR(esp_lcd_panel_set_gap(s_panel_handle, CONFIG_DISPLAY_GAP_X, CONFIG_DISPLAY_GAP_Y),
        TAG, "Failed to set panel gaps.");
    
    // ================== set color inversion ==================
#ifdef CONFIG_DISPLAY_INVERT_COLOR
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(s_panel_handle, true),
        TAG, "Failed to set color inversion.");
#else
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(s_panel_handle, false),
        TAG, "Failed to set color inversion.");
#endif

    // ================== turn on display ==================
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(s_panel_handle, true),
        TAG, "Failed to turn on display.");
    
    // ================== turn on backlight ==================
    vTaskDelay(500 / portTICK_PERIOD_MS);
    s_initialized = true;
    display_driver_set_backlight(1);

    ESP_LOGI(TAG, "Successfully initialized ST7735 LCD.");
    return ESP_OK;
}