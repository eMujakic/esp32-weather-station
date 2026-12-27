#pragma once

#include "esp_err.h"
#include "stdbool.h"

// snapshot of latest telemetry data for consumers (display, network, etc.)
typedef struct
{
    int64_t last_valid_read_us;
    float   temp_c;
    float   pressure_hpa;
    float   humidity_pct;
    bool    sensor_online; // true if most recent poll succeeded
    bool    has_valid_data; // true if at least one valid reading has been stored
} telemetry_snapshot_t;

/*********************************************************************************
 * 							APIs supported by this module
 * 					Check function definitions for more information
 *********************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************
 * @brief Initializes the telemetry manager and underlying sensor manager.
 *
 * @details
 * Initializes the sensor manager and prepares internal telemetry state.
 * This function is idempotent; calling it again after a successful
 * initialization returns ESP_OK immediately without reinitializing.
 *
 * @retval ESP_OK   Telemetry and sensor managers initialized successfully
 *                  (or already initialized).
 * @retval Other    Propagated error code from sensor_manager_init()
 *                  (e.g., ESP_ERR_INVALID_STATE if the I2C bus is not
 *                  initialized).
 *
 * @pre  board_manager_init() must have succeeded so the shared I2C bus
 *       is available.
 * @post On ESP_OK, the telemetry manager is marked initialized and ready
 *       for telemetry_manager_start().
 *
 * @note Does not spawn the background polling task or perform any sensor
 *       I2C transactions. Call telemetry_manager_start() to begin polling.
 *
 * @warning Not thread-safe. Call from a single context during startup
 *          before launching runtime tasks.
 *****************************************************************/
esp_err_t telemetry_manager_init(void);

/*****************************************************************
 * @brief Starts the background telemetry polling task.
 *
 * @details
 * Creates and schedules the FreeRTOS task responsible for periodically
 * reading sensor data and updating the cached telemetry snapshot.
 * This function is idempotent—if the task is already running, a warning
 * is logged and ESP_OK is returned without creating a duplicate task.
 *
 * @retval ESP_OK                Telemetry task created successfully
 *                               (or already running).
 * @retval ESP_ERR_INVALID_STATE telemetry_manager_init() has not been
 *                               called successfully.
 * @retval ESP_ERR_NO_MEM        Failed to allocate resources for the
 *                               FreeRTOS task.
 *
 * @pre  telemetry_manager_init() must have succeeded.
 * @post On ESP_OK, the telemetry polling task is active and scheduled.
 *
 * @note Task stack size and priority are configured via APP_STACK_TELEMETRY
 *       and APP_PRIORITY_TELEMETRY in app_tasks.h.
 *
 * @warning Not thread-safe. Call from a single startup context.
 *****************************************************************/
esp_err_t telemetry_manager_start(void);

#ifdef __cplusplus
}
#endif