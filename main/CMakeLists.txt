idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES 
    PRIV_REQUIRES nvs_flash board_manager telemetry_manager display_driver input_manager esp_event esp_netif wifi_manager
    )
