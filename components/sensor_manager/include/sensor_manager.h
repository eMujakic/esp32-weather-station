#pragma once

#include "i2c_bus.h"
#include "esp_err.h"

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

#ifdef __cplusplus
}
#endif