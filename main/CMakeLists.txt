idf_component_register(SRCS "app_main.c" "clock_tasks.c" "boot_check.c"
                       PRIV_REQUIRES board clock_core clock_io clock_types freertos sensors connectivity
                                     esp_app_format app_update esp_timer esp_driver_ledc log)
