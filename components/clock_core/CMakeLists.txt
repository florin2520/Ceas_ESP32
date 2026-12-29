idf_component_register(SRCS "controller.c" "brightness.c" "buttons.c" "menu.c" "alarm.c" "hardware_test.c"
                       INCLUDE_DIRS "include"
                       REQUIRES clock_types settings)
