idf_component_register(SRCS "one_wire.c" "board.c" "board_light.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_i2c
                       PRIV_REQUIRES esp_driver_gpio esp_rom freertos esp_adc)
