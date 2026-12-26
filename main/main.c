#include "nvs_flash.h"
#include "esp_err.h"
#include "board_manager.h"
#include "sensor_manager.h"
#include "esp_log.h"

static const char *TAG = "MAIN";

static void app_init_flash(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

void app_main(void)
{
    app_init_flash();
    
    // initialize hardware buses
    ESP_ERROR_CHECK(board_manager_init());

    // initialize sensors
    esp_err_t err = sensor_manager_init(board_manager_get_i2c_bus());
    if (err != ESP_OK) // handle sensor errors without exiting
    {
        ESP_LOGW(TAG, "Sensor init failed (%s); will retry during runtime", esp_err_to_name(err));
    }
}
