idf_component_register(SRCS "ht16k33.c" "outputs.c" "separator.c"
                       INCLUDE_DIRS "include"
                       REQUIRES clock_types
                       PRIV_REQUIRES board esp_driver_i2c esp_driver_ledc esp_timer freertos log)
