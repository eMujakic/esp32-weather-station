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

/*****************************************************************
 * @brief Retrieve a thread-safe copy of the latest telemetry snapshot.
 *
 * @details
 * Copies the internal telemetry snapshot into the caller-provided
 * structure inside a critical section to guarantee a consistent,
 * tear-free read while the background telemetry task updates it.
 *
 * @param[out] snapshot  Pointer to a caller-allocated
 *                       telemetry_snapshot_t structure to populate.
 *
 * @retval ESP_OK                Snapshot successfully copied.
 * @retval ESP_ERR_INVALID_STATE Telemetry manager is not initialized.
 * @retval ESP_ERR_INVALID_ARG   @p snapshot is NULL.
 *
 * @pre  telemetry_manager_init() must have been called successfully.
 * @post On ESP_OK, @p *snapshot holds a consistent copy of the
 *       latest telemetry state.
 *
 * @note Thread-safe; may be called concurrently from multiple tasks.
 *       Callers should inspect @c has_valid_data and @c sensor_online
 *       before using the sensor readings.
 * 
 * @note This function returns cached data and does not perform any I2C
 *       transactions.
 *
 * @warning Not safe to call from an ISR.
 *****************************************************************/
esp_err_t telemetry_manager_get_snapshot(telemetry_snapshot_t *snapshot);

// TODO: add stop/deinit APIs

#ifdef __cplusplus
}
#endif