#include "telemetry_manager.h"

#include "sensor_manager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "esp_log.h"
#include "stdbool.h"

// tag for logging
static const char *TAG = "TELEMETRY_MANAGER";

// ************ Global Data ****************

static portMUX_TYPE s_snapshot_lock = portMUX_INITIALIZER_UNLOCKED;
static telemetry_snapshot_t s_snapshot = {0};

static bool s_initialized = false;

// ************ End Global Data ****************

// ********************************************************************
// ********************* PRIVATE HELPER FUNCTIONS *********************
// ********************************************************************



// ***************************************************************
// ********************* API IMPLEMENTATIONS *********************
// ***************************************************************

esp_err_t telemetry_manager_init(void)
{
    if (s_initialized)
    {
        return ESP_OK;
    }

    esp_err_t ret = ESP_OK;

    // initialize sensor_manager
    ret = sensor_manager_init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize sensor manager.");
        return ret;
    }

    // log success
    ESP_LOGI(TAG, "Telemetry manager initialized.");

    s_initialized = true;
    return ESP_OK;
}