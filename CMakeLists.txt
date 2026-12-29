cmake_minimum_required(VERSION 3.22)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

if(NOT IDF_TARGET STREQUAL "esp32c3")
    message(FATAL_ERROR "Ceas_ESP32 necesită ținta esp32c3.")
endif()

# Versiunea aplicației este independentă de etichetele Git ale documentației.
set(PROJECT_VER "v1.1.0-dev.3")
idf_build_set_property(MINIMAL_BUILD ON)
project(Ceas_ESP32)
