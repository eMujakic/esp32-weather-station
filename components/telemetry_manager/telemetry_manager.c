#include "telemetry_manager.h"

#include "sensor_manager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "esp_log.h"
#include "stdbool.h"
#include "app_tasks.h"    
#include "esp_timer.h"
#include "sdkconfig.h"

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



// ********************************************************************
// ************************** FreeRTOS TASKS **************************
// ********************************************************************

static void telemetry_task(void *arg)
{
    (void)arg;

    bme280_reading_t reading = {0};
    TickType_t last_wake = xTaskGetTickCount();
    bool was_online = false;

    while(1)
    {
        esp_err_t ret = sensor_manager_read_bme280(&reading);
        int64_t timestamp = esp_timer_get_time();

        taskENTER_CRITICAL(&s_snapshot_lock);

        if (ret != ESP_OK)
        {
            s_snapshot.sensor_online = false;
        }
        else
        {
            s_snapshot.temp_c = reading.temp_c;
            s_snapshot.pressure_hpa = reading.pres_hpa;
            s_snapshot.humidity_pct = reading.humidity_pct;
            s_snapshot.has_valid_data = true;
            s_snapshot.last_valid_read_us = timestamp;
            s_snapshot.sensor_online = true;
        }

        taskEXIT_CRITICAL(&s_snapshot_lock);

        // log online-to-offline state transition
        if (ret != ESP_OK && was_online)
        {
            ESP_LOGW(TAG, "BME280 went offline: (%s)", esp_err_to_name(ret));
            was_online = false;
        }

        // log offline-to-online state transition
        if (ret == ESP_OK && !was_online)
        {
            ESP_LOGI(TAG, "BME280 online.");
            was_online = true;
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(CONFIG_TELEMETRY_POLL_PERIOD_MS));
    }
}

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

esp_err_t telemetry_manager_get_snapshot(telemetry_snapshot_t *snapshot)
{
    if (!s_initialized)
    {
        ESP_LOGE(TAG, "Telemetry manager not initialized before calling telemetry_manager_get_snapshot().");
        return ESP_ERR_INVALID_STATE;
    }

    if(snapshot == NULL)
    {
        ESP_LOGW(TAG, "NULL pointer passed to telemetry_manager_get_snapshot().");
        return ESP_ERR_INVALID_ARG;
    }

    taskENTER_CRITICAL(&s_snapshot_lock);
    *snapshot = s_snapshot;
    taskEXIT_CRITICAL(&s_snapshot_lock);

    return ESP_OK;
}