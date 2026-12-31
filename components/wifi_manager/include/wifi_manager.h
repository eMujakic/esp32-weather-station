#pragma once

#include "esp_err.h"
#include <stdint.h>

typedef enum
{
    WIFI_MGR_STATE_STOPPED,
    WIFI_MGR_STATE_DISCONNECTING,
    WIFI_MGR_STATE_CONNECTING,
    WIFI_MGR_STATE_CONNECTED,
} wifi_manager_state_t;

// status struct
typedef struct
{
    wifi_manager_state_t    state;
    int8_t                  rssi;
    char                    ip_addr[16]; // IPv4
    uint8_t                 last_disconnect_reason;
    uint32_t                reconnect_count;
} wifi_manager_status_t;

/*********************************************************************************
 * 							APIs supported by this module
 * 					Check function definitions for more information
 *********************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************
 * @brief Initializes the WiFi manager and starts the WiFi station.
 *
 * @details
 * Configures the optional WiFi status LED, allocates the internal
 * FreeRTOS event group and default STA network interface, initializes
 * the ESP-IDF WiFi driver, registers WiFi/IP event handlers, applies
 * STA credentials from `secrets.h` (WPA2-PSK / WPA3-SAE), and starts
 * the WiFi driver. If any step fails, all allocated resources are
 * cleaned up before returning.
 *
 * @retval ESP_OK           Initialization succeeded, or already initialized.
 * @retval ESP_ERR_NO_MEM   Failed to allocate event group, netif, or driver memory.
 * @retval ESP_ERR_WIFI_*   Error propagated from the ESP-IDF WiFi driver.
 * @retval ESP_FAIL         Failed to register event handlers.
 *
 * @pre  `nvs_flash_init()`, `esp_netif_init()`, and
 *       `esp_event_loop_create_default()` must be called prior to this function.
 * @post On `ESP_OK`, the WiFi station is started and connecting asynchronously,
 *       and the status LED (if enabled) is driven high. On error, all partially
 *       allocated resources are freed and the manager remains uninitialized.
 *
 * @note Safe to call multiple times; subsequent calls return `ESP_OK` without
 *       reinitializing. Status LED configuration failures are logged as warnings
 *       and do not abort WiFi initialization.
 *
 * @warning Not thread-safe. Call from a single initialization context (e.g., `app_main()`).
 *          Does not block until a WiFi connection or IP address is obtained.
 *****************************************************************/
esp_err_t wifi_manager_init(void);

/*****************************************************************
 * @brief Stops the WiFi station and releases all WiFi manager resources.
 *
 * @details
 * Performs a best-effort teardown of the WiFi manager: unregisters the
 * WiFi and IP event handlers, stops and deinitializes the ESP-IDF WiFi
 * driver, destroys the default STA network interface, deletes the
 * internal FreeRTOS event group, and drives the optional status LED low.
 * All cleanup steps are attempted even if an earlier step fails, and
 * the first error encountered is returned.
 *
 * @retval ESP_OK               Deinitialization succeeded, or not initialized.
 * @retval ESP_ERR_WIFI_*       Error propagated from `esp_wifi_stop()` or `esp_wifi_deinit()`.
 * @retval ESP_ERR_INVALID_ARG  Failed to unregister an event handler instance.
 *
 * @pre  No tasks should be actively waiting on the WiFi manager's internal
 *       event group or calling other WiFi manager APIs concurrently.
 * @post The manager is marked uninitialized, all internal handles and
 *       resources are freed, and the status LED (if enabled) is driven low.
 *       `wifi_manager_init()` may be called again afterward.
 *
 * @note Safe to call multiple times or when not initialized; logs a warning
 *       and returns `ESP_OK`. Does not deinitialize NVS flash, `esp_netif`,
 *       or the default system event loop.
 *
 * @warning Not thread-safe. Deleting the internal event group while another
 *          task is blocked on it results in undefined FreeRTOS behavior.
 *****************************************************************/
esp_err_t wifi_manager_deinit(void);

// doxy
esp_err_t wifi_manager_get_status(wifi_manager_status_t *status);

#ifdef __cplusplus
}
#endif