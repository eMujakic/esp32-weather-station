#include "telemetry_manager.h"

#include "sensor_manager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "esp_log.h"
#include "stdbool.h"
#include "app_tasks.h"    

// tag for logging
static const char *TAG = "TELEMETRY_MANAGER";

// ************ Global Data ****************

static portMUX_TYPE s_snapshot_lock = portMUX_INITIALIZER_UNLOCKED;
static telemetry_snapshot_t s_snapshot = {0};

static bool s_initialized = false;
static TaskHandle_t s_task_handle = NULL;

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

void telemetry_task(void *arg)
{
    return;
}

esp_err_t telemetry_manager_start(void)
{
    if (!s_initialized)
    {
        ESP_LOGE(TAG, "Telemetry manager must be initialized before telemetry_manager_start!");
        return ESP_ERR_INVALID_STATE;
    }

    if (s_task_handle != NULL)
    {
        ESP_LOGW(TAG, "Telemetry task already running.");
        return ESP_OK;
    }

    BaseType_t ret = xTaskCreate(
        telemetry_task,
        "telemetry_task",
        APP_STACK_TELEMETRY,
        NULL,
        APP_PRIORITY_TELEMETRY,
        &s_task_handle
    );

    if (ret != pdPASS)
    {
        ESP_LOGE(TAG, "Failed to create telemetry task.");
        return ESP_ERR_NO_MEM;
    }

    // log success
    ESP_LOGI(TAG, "Successfully created telemetry task.");
    return ESP_OK;
}