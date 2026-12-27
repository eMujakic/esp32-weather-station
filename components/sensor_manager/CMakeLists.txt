idf_component_register(
    SRCS "sensor_manager.c"
    INCLUDE_DIRS "./include"
    REQUIRES 
    PRIV_REQUIRES board_manager i2c_bus
)