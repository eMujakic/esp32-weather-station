#pragma once

#include "esp_err.h"
#include "i2c_bus.h"
#include "driver/spi_master.h"

/*********************************************************************************
 * 							APIs supported by this module
 * 					Check function definitions for more information
 *********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************
 * @brief Initializes all hardware buses according to Kconfig.
 *
 * @details
 * Configures and initializes the board's I2C master bus and SPI
 * host (with automatic DMA channel allocation) using the values
 * defined in Kconfig.
 *
 * @return Status of bus initializations.
 * @retval ESP_OK   All buses successfully initialized (or 
 *                  already initialized).
 * @retval ESP_FAIL Failed to create I2C bus handle.
 * @retval Other error codes propagated from
 *         spi_bus_initialize().
 *
 * @pre  Must be called before any driver or task accesses the
 *      buses via board_manager_get_i2c_bus() or
 *      board_manager_get_spi_bus().
 * 
 * @warning Not thread-safe: multiple-init guards are not mutex-
 *          protected. Call once from a single context during
 *          startup before spawning tasks that access buses.
 *****************************************************************/
esp_err_t board_manager_init(void);

/*****************************************************************
 * @brief Returns the I2C bus handle for the configured I2C
 *        master bus.
 *
 * @return Handle to the board's I2C master bus.
 * @retval Non-NULL Valid handle ready for registering devices.
 * @retval NULL     The I2C bus has not been initialized.
 *
 * @pre  board_manager_init() should be called first.
 *
 * @note Is thread-safe. The underlying i2c_bus component handles
 *       bus-arbitration between devices.
 *
 * @warning Do not delete or deinitialize the returned handle. Its
 *          lifecycle is owned by board_manager and shared across
 *          all drivers on the bus.
 *****************************************************************/
i2c_bus_handle_t board_manager_get_i2c_bus(void);

/*****************************************************************
 * @brief Returns the SPI host device for the configured SPI host.
 * 
 * @return Configured SPI host device identifier.
 * @retval SPI2_HOST   Returned when CONFIG_BOARD_SPI_NUM is 2.
 * @retval SPI3_HOST   Returned when CONFIG_BOARD_SPI_NUM is 3.
 *
 * @pre  board_manager_init() should be called first.
 *
 * @note Returns a compile-time constant and is safe to call
 *      from any task.
 *
 * @warning Do not delete or deinitialize the returned host. Its
 *          lifecycle is owned by board_manager and shared across
 *          all drivers on the bus.
 *****************************************************************/
spi_host_device_t board_manager_get_spi_bus(void);

// TODO: add deinit API

#ifdef __cplusplus
}
#endif