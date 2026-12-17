idf_component_register(
    SRCS "board_manager.c"
    INCLUDE_DIRS "./include"
    REQUIRES 
    PRIV_REQUIRES esp_driver_i2c 
)