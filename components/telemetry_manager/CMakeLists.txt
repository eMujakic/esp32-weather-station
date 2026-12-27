idf_component_register(
    SRCS "telemetry_manager.c"
    INCLUDE_DIRS "./include"
    REQUIRES
    PRIV_REQUIRES sensor_manager app_common esp_timer
)