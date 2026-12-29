#include "board_manager.h"

#include "i2c_bus.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_check.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

#ifdef CONFIG_BOARD_I2C_INTERNAL_PULLUPS
    #define BOARD_I2C_PULLUP_MODE GPIO_PULLUP_ENABLE
#else
    #define BOARD_I2C_PULLUP_MODE GPIO_PULLUP_DISABLE
#endif

#if CONFIG_BOARD_SPI_NUM == 2
    #define BOARD_SPI_HOST SPI2_HOST
#elif CONFIG_BOARD_SPI_NUM == 3
    #define BOARD_SPI_HOST SPI3_HOST
#else
    #error "Unsupported CONFIG_BOARD_SPI_NUM!"
#endif

// validate I2C pin configurations
_Static_assert(GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_BOARD_I2C_SDA_PIN),
    "CONFIG_BOARD_I2C_SDA_PIN is not a valid output GPIO.");
_Static_assert(GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_BOARD_I2C_SCL_PIN),
    "CONFIG_BOARD_I2C_SCL_PIN is not a valid output GPIO.");
_Static_assert(CONFIG_BOARD_I2C_SCL_PIN != CONFIG_BOARD_I2C_SDA_PIN,
    "I2C SDA and SCL pins must be different!");

// validate SPI pin configurations
_Static_assert(GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_BOARD_SPI_SCLK_PIN),
    "CONFIG_BOARD_SPI_SCLK_PIN is not a valid output GPIO.");
_Static_assert(GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_BOARD_SPI_MOSI_PIN),
    "CONFIG_BOARD_SPI_MOSI_PIN is not a valid output GPIO.");
_Static_assert(CONFIG_BOARD_SPI_MISO_PIN == -1 || GPIO_IS_VALID_GPIO(CONFIG_BOARD_SPI_MISO_PIN), 
    "CONFIG_BOARD_SPI_MISO_PIN is not a valid input GPIO.");
_Static_assert( (CONFIG_BOARD_SPI_MOSI_PIN != CONFIG_BOARD_SPI_MISO_PIN) &&
                (CONFIG_BOARD_SPI_MOSI_PIN != CONFIG_BOARD_SPI_SCLK_PIN) &&
                (CONFIG_BOARD_SPI_MISO_PIN != CONFIG_BOARD_SPI_SCLK_PIN),
    "SPI SCLK, MOSI, and MISO pins must be different!" );

// tag for logs
static const char *TAG = "BOARD_MANAGER";

// ************ Global Data ****************

static i2c_bus_handle_t i2c_bus_handle = NULL;
static bool spi_bus_initialized = false;

// ************ End Global Data ****************

// ********************************************************************
// ********************* PRIVATE HELPER FUNCTIONS *********************
// ********************************************************************

// initializes i2c bus
static esp_err_t board_init_i2c_bus(void)
{
    // guard multiple inits
    if (i2c_bus_handle != NULL)
        return ESP_OK;

    i2c_config_t cfg =
    {
        .mode = I2C_MODE_MASTER,
        .master.clk_speed = CONFIG_BOARD_I2C_FREQ_HZ,
        .scl_io_num = CONFIG_BOARD_I2C_SCL_PIN,
        .sda_io_num = CONFIG_BOARD_I2C_SDA_PIN,
        .scl_pullup_en = BOARD_I2C_PULLUP_MODE,
        .sda_pullup_en = BOARD_I2C_PULLUP_MODE,
    };

    // create configured i2c bus and store handle
    i2c_bus_handle = i2c_bus_create(CONFIG_BOARD_I2C_PORT, &cfg);

    // check and log error
    if(i2c_bus_handle == NULL)
    {
        ESP_LOGE(TAG, "Failed to create I2C bus handle.");
        return ESP_FAIL;
    }

    // log success
    ESP_LOGI(TAG, "I2C bus initialized (port=%d, speed=%d, scl=%d, sda=%d, pullups=%d)",
        CONFIG_BOARD_I2C_PORT, CONFIG_BOARD_I2C_FREQ_HZ,
        CONFIG_BOARD_I2C_SCL_PIN, CONFIG_BOARD_I2C_SDA_PIN, BOARD_I2C_PULLUP_MODE);

    return ESP_OK;
}

// initializes SPI bus
static esp_err_t board_init_spi_bus(void)
{
    // guard multiple inits
    if(spi_bus_initialized)
    {
        return ESP_OK;
    }

    spi_bus_config_t cfg =
    {
        .sclk_io_num        = CONFIG_BOARD_SPI_SCLK_PIN,
        .mosi_io_num        = CONFIG_BOARD_SPI_MOSI_PIN,
        .miso_io_num        = CONFIG_BOARD_SPI_MISO_PIN, 
        .max_transfer_sz    = CONFIG_BOARD_SPI_MAX_TRANSFER,

        // not-connected
        .quadhd_io_num = GPIO_NUM_NC,
        .quadwp_io_num = GPIO_NUM_NC
    };

    // initialize SPI bus
    esp_err_t err = spi_bus_initialize(BOARD_SPI_HOST, &cfg, SPI_DMA_CH_AUTO);

    // check and log error
    if(err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize SPI bus: %s", esp_err_to_name(err));
    }
    else
    {
        // log success
        ESP_LOGI(TAG, "SPI bus initialized (host=SPI%d, sclk=%d, MOSI=%d, MISO=%d, transferSize=%d)",
            CONFIG_BOARD_SPI_NUM, CONFIG_BOARD_SPI_SCLK_PIN, CONFIG_BOARD_SPI_MOSI_PIN,
            CONFIG_BOARD_SPI_MISO_PIN, CONFIG_BOARD_SPI_MAX_TRANSFER);
        spi_bus_initialized = true;
    }

    return err;
}

// ***************************************************************
// ********************* API IMPLEMENTATIONS *********************
// ***************************************************************

esp_err_t board_manager_init(void)
{
    // initialize I2C bus
    ESP_RETURN_ON_ERROR(board_init_i2c_bus(), TAG, "I2C bus init failed.");

    // initialize SPI bus
    ESP_RETURN_ON_ERROR(board_init_spi_bus(), TAG, "SPI bus init failed.");

    return ESP_OK;
}

// todo, return esp_err_t and take pointer
i2c_bus_handle_t board_manager_get_i2c_bus(void)
{
    return i2c_bus_handle;
}

spi_host_device_t board_manager_get_spi_bus(void)
{
    return BOARD_SPI_HOST;
}