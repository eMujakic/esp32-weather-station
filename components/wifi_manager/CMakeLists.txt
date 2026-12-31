idf_component_register(
    SRCS "wifi_manager.c"
    INCLUDE_DIRS "./include"
    REQUIRES
    PRIV_REQUIRES esp_wifi esp_driver_gpio app_common
)