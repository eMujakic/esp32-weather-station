#pragma once

#include "i2c_bus.h"
#include "esp_err.h"

#define BME280_MAX_FAILURES 3U

// struct for reading BME280 sensor data
typedef struct
{
    float temp_c;
    float pres_hpa;
    float humidity_pct;
} bme280_reading_t;

/*********************************************************************************
 * 							APIs supported by this module
 * 					Check function definitions for more information
 *********************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************
 * @brief Initializes the sensor manager and all managed sensors.
 *
 * @details
 * Stores the passed I2C bus handle for runtime operations and
 * recovery, then initializes and configures each managed sensor.
 * If a sensor fails to initialize, the bus handle remains saved
 * for future re-initialization attempts.
 *
 * @param[in] i2c_bus   Handle to I2C bus where sensors are
 *                      connected.
 *
 * @return ESP_OK               All sensors were initialized sucessfully.
 * @retval ESP_ERR_INVALID_ARG  A null I2C bus handle was passed.
 *         ESP_FAIL             One or more sensors failed to initialize
 *                              or configure.
 *
 * @pre     i2c_bus must be a valid, initialized i2c bus handle.
 *
 * @warning Not thread-safe: multiple-init guards are not mutex-
 *          protected. Call once from a single context during
 *          startup
 *****************************************************************/
esp_err_t sensor_manager_init(i2c_bus_handle_t i2c_bus);

/*****************************************************************
 * @brief Deinitializes the sensor manager.
 *
 * @details
 * Deletes owned sensor handles, sets the internal I2C bus handle 
 * copy to NULL, and resets any consecutive failure counters.
 *
 * @retval ESP_OK   All persistent state successfully de-initialized.
 * @retval ESP_FAIL Failed to delete an owned sensor handle.
 *
 * @post Internal sensor handles are released, failure counters are reset
 *       to zero, and sensor_manager_init() must be called again before
 *       performing any sensor reads.
 *
 * @warning Not thread-safe. Ensure no other tasks are actively reading
 *          from the sensor manager when calling this function.
 *****************************************************************/
esp_err_t sensor_manager_deinit(void);

/*****************************************************************
 * @brief Reads temperature, pressure, and humidity data from BME280.
 *
 * @details
 * Triggers a forced measurement on the BME280 and reads data.
 * 
 * If the sensor is offline, this function attempts reinitialization
 * before taking a measurement. After BME280_MAX_FAILURES consecutive
 * read errors, the sensor handle is deleted and marked offline for 
 * recovery on subsequent calls.
 *
 * @param[out] data Pointer to struct to store weather data.
 *
 * @retval ESP_OK                   Measurement succeeded and @p data was updated.
 * @retval ESP_ERR_INVALID_ARG      @p data is NULL.
 * @retval ESP_ERR_INVALID_STATE    sensor_manager_init() has not been called.
 * @retval ESP_ERR_NOT_FOUND        Sensor is offline and recovery failed.
 *
 * @pre     I2C bus and bme280 sensor must be initialized first.
 * @post    On ESP_OK, @p data holds fresh measurements and the internal
 *          failure count is reset to 0. On any error, @p data is left
 *          unmodified.
 *
 * @note Blocks for the duration of the BME280 forced measurement and
 *       I2C transactions.
 *
 * @warning Not thread-safe. The global bme280 handle and failure
 *          count are not accessed atomically/mutually-exclusively.
 *****************************************************************/
esp_err_t sensor_manager_read_bme280(bme280_reading_t *data);

#ifdef __cplusplus
}
#endif