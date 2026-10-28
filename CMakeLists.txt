# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    "../../Libraries/mm-iot-esp32/framework"
    "components/fpga_spi"
    "components/protocol"
    "components/halow"
    "tests"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(configuration_nodes)