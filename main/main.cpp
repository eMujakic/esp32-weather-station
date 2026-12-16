#include <cstdio>
#include "nvs_flash.h"
#include "esp_err.h"

namespace
{
    constexpr char TAG[] = "MAIN";
}

static void app_init_flash()
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

extern "C" void app_main(void)
{
    app_init_flash();
}