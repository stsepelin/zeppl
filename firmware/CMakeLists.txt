cmake_minimum_required(VERSION 3.5)

# The component manager's "newer version available" check reads every release in
# the registry, so a release we do not use can fail our build: component manager
# 3.0 did, on esp_hosted 3.1 ("Missing required kconfig option after retry").
# Versions come from the committed dependencies.lock; update that on purpose.
set(ENV{IDF_COMPONENT_CHECK_NEW_VERSION} 0)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

add_compile_options(-Wno-format)
project(vrod_gauge)

# LVGL 9.6's private headers pull in driver/ppa.h when the PPA is on, but
# esp_lv_decoder 0.5.1 builds its helper library without that include path.
cmake_policy(SET CMP0079 NEW)
target_link_libraries(lvgl_docoder_lib PRIVATE idf::esp_driver_ppa)
