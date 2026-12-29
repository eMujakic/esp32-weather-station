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
#include "esp_attr.h"

#define FILL_CHUNK_LINES 16

#if defined(CONFIG_DISPLAY_ORIENTATION_90) || defined(CONFIG_DISPLAY_ORIENTATION_270)
    #define DISPLAY_WIDTH   CONFIG_DISPLAY_HEIGHT
    #define DISPLAY_HEIGHT  CONFIG_DISPLAY_WIDTH
    #define DISPLAY_GAP_X   CONFIG_DISPLAY_GAP_Y
    #define DISPLAY_GAP_Y   CONFIG_DISPLAY_GAP_X
#else
    #define DISPLAY_WIDTH   CONFIG_DISPLAY_WIDTH
    #define DISPLAY_HEIGHT  CONFIG_DISPLAY_HEIGHT
    #define DISPLAY_GAP_X   CONFIG_DISPLAY_GAP_X
    #define DISPLAY_GAP_Y   CONFIG_DISPLAY_GAP_Y
#endif

// tag for logging
static const char *TAG = "DISPLAY_DRIVER";

// ************ Global Data ****************

static bool s_initialized = false;
static spi_host_device_t s_spi_host = SPI_HOST_MAX;

static esp_lcd_panel_io_handle_t s_io_handle = NULL;
static esp_lcd_panel_handle_t s_panel_handle = NULL;

static display_driver_rotation_t s_rotation;

// ************ End Global Data ****************

// ********************************************************************
// ********************* PRIVATE HELPER FUNCTIONS *********************
// ********************************************************************

static esp_err_t display_backlight_init(void)
{
#if CONFIG_DISPLAY_BL_GPIO >= 0

#ifdef CONFIG_DISPLAY_BL_ACTIVE_HIGH
    gpio_set_level(CONFIG_DISPLAY_BL_GPIO, 0);
#else
    gpio_set_level(CONFIG_DISPLAY_BL_GPIO, 1);
#endif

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
        return ret;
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

    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)s_spi_host, &io_cfg, &s_io_handle),
        err, TAG, "Failed to initialize panel IO.");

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

    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_st7735(s_io_handle, &panel_cfg, &s_panel_handle),
        err, TAG, "ST7735 driver init failed.");

    // ================== reset and initialize st7735 panel ==================
    ESP_GOTO_ON_ERROR(esp_lcd_panel_reset(s_panel_handle), err, TAG, "Failed to reset LCD panel.");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(s_panel_handle), err, TAG, "Failed to initialize LCD panel.");

    // ================== set gap ==================
    ESP_GOTO_ON_ERROR(esp_lcd_panel_set_gap(s_panel_handle, DISPLAY_GAP_X, DISPLAY_GAP_Y),
        err, TAG, "Failed to set panel gaps.");
    
    // ================== set color inversion ==================
#ifdef CONFIG_DISPLAY_INVERT_COLOR
    ESP_GOTO_ON_ERROR(esp_lcd_panel_invert_color(s_panel_handle, true),
        err, TAG, "Failed to set color inversion.");
#else
    ESP_GOTO_ON_ERROR(esp_lcd_panel_invert_color(s_panel_handle, false),
        err, TAG, "Failed to set color inversion.");
#endif

    // ================== configure orientation ==================
#if defined(CONFIG_DISPLAY_ORIENTATION_0)
    s_rotation.swap_xy = false, s_rotation.mirror_x = false, s_rotation.mirror_y = false;
#elif defined(CONFIG_DISPLAY_ORIENTATION_90)
    s_rotation.swap_xy = true, s_rotation.mirror_x = true, s_rotation.mirror_y = false;
#elif defined(CONFIG_DISPLAY_ORIENTATION_180)
    s_rotation.swap_xy = false, s_rotation.mirror_x = true, s_rotation.mirror_y = true;
#elif defined(CONFIG_DISPLAY_ORIENTATION_270)
    s_rotation.swap_xy = true, s_rotation.mirror_x = false, s_rotation.mirror_y = true;
#endif

    ESP_GOTO_ON_ERROR(esp_lcd_panel_swap_xy(s_panel_handle, s_rotation.swap_xy),
        err, TAG, "Failed to set panel swap_xy.");

    ESP_GOTO_ON_ERROR(esp_lcd_panel_mirror(s_panel_handle, s_rotation.mirror_x, s_rotation.mirror_y),
        err, TAG, "Failed to set panel mirror_x/mirror_y.");

    // ================== turn on display ==================
    ESP_GOTO_ON_ERROR(esp_lcd_panel_disp_on_off(s_panel_handle, true),
        err, TAG, "Failed to turn on display.");
    
    // ================== turn on backlight ==================
    vTaskDelay(500 / portTICK_PERIOD_MS);
    s_initialized = true;
    display_driver_fill_screen(0x0000); // set screen to black
    display_driver_set_backlight(true);

    ESP_LOGI(TAG, "Successfully initialized ST7735 LCD.");
    return ESP_OK;

    err:
        if(s_panel_handle)
        {
            esp_lcd_panel_del(s_panel_handle);
            s_panel_handle = NULL;
        }
        if(s_io_handle)
        {
            esp_lcd_panel_io_del(s_io_handle);
            s_io_handle = NULL;
        }
        s_initialized = false;
        s_spi_host = SPI_HOST_MAX;
    return ret;
}

esp_err_t display_driver_fill_screen(uint16_t color)
{
    if (!s_initialized)
    {
        ESP_LOGW(TAG, "Display driver not initialized in display_driver_fill_screen().");
        return ESP_ERR_INVALID_STATE;
    }

    // dma capable buffer
    static DMA_ATTR uint16_t s_buf[DISPLAY_WIDTH * FILL_CHUNK_LINES];

    // make bytes big-endian
    uint16_t swapped_color = (uint16_t) ((color >> 8) | (color << 8));

    // fill buffer
    for (size_t i = 0; i < (DISPLAY_WIDTH * FILL_CHUNK_LINES); i++)
    {
        s_buf[i] = swapped_color;
    }

    // draw screen
    for (int i = 0; i < DISPLAY_HEIGHT; i+= FILL_CHUNK_LINES)
    {
        int lines = DISPLAY_HEIGHT - i;

        if (lines > FILL_CHUNK_LINES)
            lines = FILL_CHUNK_LINES;
        
        ESP_RETURN_ON_ERROR(esp_lcd_panel_draw_bitmap(s_panel_handle, 0, i, DISPLAY_WIDTH,
            i + lines, s_buf), TAG, "Failed to draw bitmap.");
    }

    return ESP_OK;
}

esp_err_t display_driver_get_panel_handle(esp_lcd_panel_handle_t *panel_handle)
{
    ESP_RETURN_ON_FALSE(panel_handle != NULL, ESP_ERR_INVALID_ARG,
        TAG, "panel_handle pointer is NULL.");

    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE,
        TAG, "Display driver not initialized.");

    *panel_handle = s_panel_handle;

    return ESP_OK;
}


esp_err_t display_driver_get_io_handle(esp_lcd_panel_io_handle_t *io_handle)
{
    ESP_RETURN_ON_FALSE(io_handle != NULL, ESP_ERR_INVALID_ARG,
        TAG, "io_handle pointer is NULL.");

    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE,
        TAG, "Display driver not initialized.");

    *io_handle = s_io_handle;

    return ESP_OK;
}


uint16_t display_driver_get_width(void)
{
    return DISPLAY_WIDTH;
}

uint16_t display_driver_get_height(void)
{
    return DISPLAY_HEIGHT;
}

esp_err_t display_driver_set_power(bool on)
{
    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE,
        TAG, "Display driver not initialized.");

    if (on)
    {
        ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(s_panel_handle, true),
        TAG, "Failed to enable LCD power.");
        ESP_RETURN_ON_ERROR(display_driver_set_backlight(true), TAG,
        "Failed to enable backlight.");
    }
    else
    {
        ESP_RETURN_ON_ERROR(display_driver_set_backlight(false), TAG,
        "Failed to disable backlight.");
        ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(s_panel_handle, false),
        TAG, "Failed to disable LCD power.");
    }
    return ESP_OK;
}

esp_err_t display_driver_deinit(void)
{
    if (!s_initialized)
    {
        return ESP_OK;
    }

    esp_err_t ret = ESP_OK;
    esp_err_t err;

    // turn off backlight and panel
    err = display_driver_set_power(false);
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "Failed to power off display during deinit: (%s)", esp_err_to_name(err));
        ret = err;
    }

    // delete panel handle
    if (s_panel_handle != NULL)
    {
        err = esp_lcd_panel_del(s_panel_handle);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to delete LCD panel handle: (%s)", esp_err_to_name(err));
            if (ret == ESP_OK) ret = err;
        }
        s_panel_handle = NULL;
    }
    
    // delete IO handle
    if (s_io_handle != NULL)
    {
        err = esp_lcd_panel_io_del(s_io_handle);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to delete LCD IO handle: (%s)", esp_err_to_name(err));
            if (ret == ESP_OK) ret = err;
        }
        s_io_handle = NULL;
    }

    s_initialized = false;
    s_spi_host = SPI_HOST_MAX;

    ESP_LOGI(TAG, "Display driver deinitialized.");
    return ret;
}

esp_err_t display_driver_get_rotation(display_driver_rotation_t *rotation)
{
    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE,
        TAG, "Display driver not initialized.");

    ESP_RETURN_ON_FALSE(rotation != NULL, ESP_ERR_INVALID_ARG,
        TAG, "NULL pointer passed to display_driver_get_rotation().");

    *rotation = s_rotation;

    return ESP_OK;
}