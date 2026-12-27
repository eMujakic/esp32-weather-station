#pragma once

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
 * @brief Initializes the sensor manager.
 *
 * @details
 * Retrieves and stores the shared I2C bus handle from the board
 * manager for runtime operations and recovery. Individual sensors
 * are lazily initialized on their first read.
 *
 * @retval ESP_OK                Sensor manager initialized successfully.
 * @retval ESP_ERR_INVALID_STATE Failed to obtain a valid I2C bus handle
 *                               from the board manager.
 *
 * @pre     board_manager_init() must be called prior to calling this
 *          function.
 *
 * @warning Not thread-safe. Call once from a single context during
 *          startup before any runtime read operations begin.
 *****************************************************************/
esp_err_t sensor_manager_init(void);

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
 * If the sensor has not been initialized yet or is offline, this
 * function attempts initialization/recovery before taking a
 * measurement. After BME280_MAX_FAILURES consecutive read errors,
 * the sensor handle is deleted and marked offline for recovery on
 * subsequent calls.
 *
 * @param[out] data Pointer to struct to store weather data.
 *
 * @retval ESP_OK                   Measurement succeeded and @p data was updated.
 * @retval ESP_ERR_INVALID_ARG      @p data is NULL.
 * @retval ESP_ERR_INVALID_STATE    sensor_manager_init() has not been called.
 * @retval ESP_ERR_NOT_FOUND        Sensor is offline and recovery failed.
 * @retval Other                    Propagated ESP-IDF / I2C driver error code
 *                                  from the BME280 measurement or read calls.
 *
 * @pre     sensor_manager_init() must have succeeded.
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