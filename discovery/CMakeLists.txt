# SPDX-License-Identifier: GPL-3.0-only
cmake_minimum_required(VERSION 3.22)
set(RAILRUNTIME_PROTOCOL "${CMAKE_CURRENT_LIST_DIR}/../../protocol" CACHE PATH
    "Path to the RailRuntime protocol checkout")
set(EXTRA_COMPONENT_DIRS "${RAILRUNTIME_PROTOCOL}/reference/esp-idf/railruntime_discovery")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(railruntime_throttle_discovery)
