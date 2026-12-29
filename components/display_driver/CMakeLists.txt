idf_component_register(
    SRCS "display_driver.c"
    INCLUDE_DIRS "./include"
    REQUIRES esp_lcd
    PRIV_REQUIRES board_manager driver esp_lcd_st7735
)