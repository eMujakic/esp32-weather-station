#pragma once

#include "esp_err.h"
#include "esp_event.h"

/*********************************************************************************
 * 							APIs supported by this module
 * 					Check function definitions for more information
 *********************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

// event base for all input_manager events
ESP_EVENT_DECLARE_BASE(INPUT_EVENT);

typedef enum
{
    INPUT_EVENT_ENC_CW,
    INPUT_EVENT_ENC_CCW,
} input_event_id_t;

/*****************************************************************
 * @brief Initialize the input manager and start the rotary encoder.
 *
 * @details
 * Configures the ESP32 pulse-counter (PCNT) peripheral for 4x
 * quadrature decoding on the GPIOs specified in Kconfig, enables
 * the hardware glitch filter and optional internal pull-ups, and
 * registers watchpoints at +/- CONFIG_INPUT_COUNTS_PER_DETENT to
 * post INPUT_EVENT_ENC_CW and INPUT_EVENT_ENC_CCW events to the
 * default ESP event loop.
 *
 * Calling this function when the module is already initialized is
 * a no-op and returns ESP_OK.
 *
 * @retval ESP_OK               Input manager initialized (or already initialized).
 * @retval ESP_ERR_INVALID_ARG  Invalid GPIO or PCNT configuration.
 * @retval ESP_ERR_NO_MEM       Insufficient memory to allocate PCNT resources.
 * @retval ESP_ERR_NOT_FOUND    No free PCNT units or channels available.
 *
 * @pre  The default event loop must be created via
 *       esp_event_loop_create_default() before calling this function.
 * @post Hardware quadrature decoding is active and encoder detent
 *       events are posted under the INPUT_EVENT base.
 *
 * @note Event handlers can be registered before or after calling
 *       this function using esp_event_handler_register() with
 *       INPUT_EVENT.
 *****************************************************************/
esp_err_t input_manager_init(void);

/*****************************************************************
 * @brief Deinitialize the input manager and release encoder resources.
 *
 * @details
 * Stops and disables the ESP32 pulse-counter (PCNT) unit, deletes
 * both quadrature channels and the PCNT unit itself, and resets the
 * module's initialized state. Teardown is best-effort: if an
 * intermediate step fails, remaining resources are still released
 * and the first error encountered is returned.
 *
 * Calling this function when the module is not initialized is a
 * no-op and returns ESP_OK.
 *
 * @retval ESP_OK                 Input manager deinitialized (or not initialized).
 * @retval ESP_ERR_INVALID_STATE  PCNT unit was not in the expected state.
 * @retval ESP_ERR_INVALID_ARG    Invalid PCNT unit or channel handle.
 *
 * @post Hardware quadrature decoding is stopped, all PCNT resources
 *       are freed, and no further INPUT_EVENT events will be posted
 *       until input_manager_init() is called again.
 *
 * @note This function does not unregister application event handlers
 *       registered with esp_event_handler_register().
 *****************************************************************/
esp_err_t input_manager_deinit(void);

#ifdef __cplusplus
}
#endif