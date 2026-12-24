# SPDX-License-Identifier: GPL-3.0-only
idf_component_register(SRCS "app_main.cpp" "simulation.cpp"
                       PRIV_REQUIRES railruntime_protocol nvs_flash esp_hw_support)
