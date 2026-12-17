idf_component_register(
    SRCS "board_manager.c"
    INCLUDE_DIRS "./include"
    REQUIRES i2c_bus esp_driver_spi
    PRIV_REQUIRES esp_driver_gpio
)