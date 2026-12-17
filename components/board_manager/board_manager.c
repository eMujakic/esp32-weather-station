#include "board_manager.h"

#include "i2c_bus.h"
#include "esp_err.h"

// ************ Global Data ****************
static i2c_bus_handle_t i2c_bus_handle = NULL;

/**
 * @brief TODO
 *
 * @details
 * TODO
 *
 * @param[in]  TODO         TODO
 * @param[out] TODO         TODO
 * @param[in,out] TODO      TODO
 *
 * @return TODO Description of return value.
 * @retval TODO   TODO
 *
 * @pre  TODO Any preconditions required before calling.
 * @post TODO Any postconditions guaranteed after execution.
 * @note TODO
 * @warning TODO Optional warning about side effects or blocking behavior.
 */
esp_err_t board_manager_init(void)
{
    return ESP_FAIL;
}