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

static uint32_t s_bme280_fail_count = 0U;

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

esp_err_t sensor_manager_deinit(void)
{
    esp_err_t ret = ESP_OK;

    if (bme280 != NULL)
    {
        ret = bme280_delete(&bme280);
    }

    s_i2c_bus = NULL;
    s_bme280_fail_count = 0U;

    return ret;
}

esp_err_t sensor_manager_read_bme280(bme280_reading_t *data)
{
    if (data == NULL)
    {
        ESP_LOGE(TAG, "Null data pointer in sensor_manager_read_bme280().");
        return ESP_ERR_INVALID_ARG;
    }

    if (s_i2c_bus == NULL)
    {
        ESP_LOGE(TAG, "Null I2C bus on sensor_manager_read_bme280().");
        return ESP_ERR_INVALID_STATE;
    }

    // try to recover sensor
    if (bme280 == NULL)
    {
        if (sensor_bme280_init() != ESP_OK)
        {
            ESP_LOGW(TAG, "Failed to recover BME280 sensor on read.");
            return ESP_ERR_NOT_FOUND;
        }
        s_bme280_fail_count = 0U;
    }

    float temp;
    float pressure;
    float humidity;

    // take measurement
    esp_err_t err = bme280_take_forced_measurement(bme280);
    if (err == ESP_OK) err = bme280_read_temperature(bme280, &temp);
    if (err == ESP_OK) err = bme280_read_pressure(bme280, &pressure);
    if (err == ESP_OK) err = bme280_read_humidity(bme280, &humidity);

    // handle measurement errors
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "Failed to read BME280 data: (%s)", esp_err_to_name(err));

        if(++s_bme280_fail_count >= BME280_MAX_FAILURES)
        {
            ESP_LOGE(TAG, "BME280 presumed disconnected. marking offline for re-init.");
            bme280_delete(&bme280);
            s_bme280_fail_count = 0U;
        }

        return err;
    }

    // update pointer
    data->temp_c        = temp;
    data->pres_hpa      = pressure / 100.0f;
    data->humidity_pct  = humidity;
    
    s_bme280_fail_count = 0U;
    return ESP_OK;
}