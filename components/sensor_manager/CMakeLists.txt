idf_component_register(
    SRCS "sensor_manager.c"
    INCLUDE_DIRS "./include"
    REQUIRES i2c_bus
    PRIV_REQUIRES
)