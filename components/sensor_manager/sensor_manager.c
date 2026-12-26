#include "sensor_manager.h"

#include "bme280.h"
#include "i2c_bus.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_check.h"

// tag for logging
static const char *TAG = "SENSOR_MANAGER";

// ************ Global Data ****************

static bme280_handle_t bme280 = NULL;
static i2c_bus_handle_t s_i2c_bus = NULL;

// ************ End Global Data ****************

// ********************************************************************
// ********************* PRIVATE HELPER FUNCTIONS *********************
// ********************************************************************

// initializes bme280 sensor
static esp_err_t sensor_bme280_init(void)
{
    // guard multiple inits
    if (bme280 != NULL)
    {
        ESP_LOGW(TAG, "BME280 already initialized.");
        return ESP_OK;
    }

    // create bme280 handle
    bme280 = bme280_create(s_i2c_bus, CONFIG_SENSOR_BME280_ADDR);

    if (bme280 == NULL)
    {
        ESP_LOGE(TAG, "Failed to create BME280 handle.");
        return ESP_FAIL;
    }

    // initialize sensor
    esp_err_t err = bme280_default_init(bme280);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize BME280 sensor.");
        bme280_delete(&bme280);
        return ESP_FAIL;
    }

    // configure sensor
    err = bme280_set_sampling(bme280, BME280_MODE_FORCED,
        BME280_SAMPLING_X1, BME280_SAMPLING_X1, BME280_SAMPLING_X1,
        BME280_FILTER_OFF, BME280_STANDBY_MS_0_5); // standby time is "don't care" when using forced mode
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to configure BME280 sensor.");
        bme280_delete(&bme280);
        return ESP_FAIL;
    }

    // log success
    ESP_LOGI(TAG, "BME280 Sensor initialized and configured.");

    return ESP_OK;
}

// ***************************************************************
// ********************* API IMPLEMENTATIONS *********************
// ***************************************************************

esp_err_t sensor_manager_init(i2c_bus_handle_t i2c_bus)
{
    if (i2c_bus == NULL)
    {
        ESP_LOGE(TAG, "Null I2C bus in init.");
        return ESP_ERR_INVALID_ARG;
    }

    // save i2c bus handle
    s_i2c_bus = i2c_bus;

    // value to return to caller
    esp_err_t ret = ESP_OK;

    // initialize BME280
    esp_err_t err = sensor_bme280_init();
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "Failed to initialize BME280: (%s)", esp_err_to_name(err));
        ret = err;
    }

    return ret;
}