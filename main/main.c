#include "nvs_flash.h"
#include "esp_err.h"
#include "board_manager.h"
#include "esp_log.h"
#include "telemetry_manager.h"
#include "freertos/FreeRTOS.h"
#include "display_driver.h"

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

    // initialize telemetry manager component
    ESP_ERROR_CHECK(telemetry_manager_init());

    // initialize LCD
    ESP_ERROR_CHECK(display_driver_init());

    // spawn telemetry polling task
    ESP_ERROR_CHECK(telemetry_manager_start());
}
