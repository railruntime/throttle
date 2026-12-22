# SPDX-License-Identifier: GPL-3.0-only
cmake_minimum_required(VERSION 3.22)
set(RAILRUNTIME_PROTOCOL "${CMAKE_CURRENT_LIST_DIR}/../protocol" CACHE PATH
    "Path to the RailRuntime protocol checkout")
set(EXTRA_COMPONENT_DIRS "${RAILRUNTIME_PROTOCOL}/reference/esp-idf/railruntime_protocol")
if(NOT EXISTS "${EXTRA_COMPONENT_DIRS}/CMakeLists.txt")
    message(FATAL_ERROR "Missing protocol component. See README.md and protocol.rev.")
endif()
if(NOT DEFINED IDF_TARGET AND NOT DEFINED ENV{IDF_TARGET})
    set(IDF_TARGET esp32s3)
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(railruntime_throttle)
