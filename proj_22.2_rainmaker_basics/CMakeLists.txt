cmake_minimum_required(VERSION 3.5)

set(RMAKER_PATH "C:/Espressif/esp-rainmaker")

# Add RainMaker components
set(EXTRA_COMPONENT_DIRS ${RMAKER_PATH}/components)

set(PROJECT_VER "1.0")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(proj_22.2_rainmaker_basics)

