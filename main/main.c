#include "nvs_flash.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "esp_event.h"
#include <stdint.h>
#include "esp_netif.h"

#include "board_manager.h"
#include "telemetry_manager.h"
#include "display_driver.h"
#include "input_manager.h"
#include "wifi_manager.h"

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

static void on_input(void *arg,
                     esp_event_base_t base,
                     int32_t id,
                     void *data)
{
    (void)arg;
    (void)base;
    (void)data;

    switch((input_event_id_t)id)
    {
        case INPUT_EVENT_ENC_CW:
            ESP_LOGI(TAG, "Encoder: CW");
            break;
        case INPUT_EVENT_ENC_CCW:
            ESP_LOGI(TAG, "Encoder: CCW");
            break;
    }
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

    // create default event loop
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // register callback and initialize input manager
    ESP_ERROR_CHECK(esp_event_handler_register(INPUT_EVENT, ESP_EVENT_ANY_ID, on_input, NULL));
    ESP_ERROR_CHECK(input_manager_init());

    // initialize network interface
    ESP_ERROR_CHECK(esp_netif_init());

    // initialize wifi_manager
    ESP_ERROR_CHECK(wifi_manager_init());

    // spawn telemetry polling task
    ESP_ERROR_CHECK(telemetry_manager_start());
}
