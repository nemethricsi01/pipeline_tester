# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

set(EXCLUDE_COMPONENTS "lsm6dsr_stm" "i2cdev" "esp_idf_lib_helpers" "ads1115")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(hello_world)
