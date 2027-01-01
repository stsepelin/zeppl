cmake_minimum_required(VERSION 3.16)
project(vrod_host_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(REPO_ROOT ${CMAKE_CURRENT_LIST_DIR}/../..)
set(MAIN_DIR  ${REPO_ROOT}/main)

# --- Coverage knob ---------------------------------------------------------
# Off by default so day-to-day runs stay fast. Turn on with -DCOVERAGE=ON,
# then `lcov` against ./CMakeFiles/<target>.dir.
option(COVERAGE "Enable gcov instrumentation" OFF)
if(COVERAGE)
    add_compile_options(-fprofile-arcs -ftest-coverage -O0 -g)
    add_link_options(-fprofile-arcs -ftest-coverage)
endif()

# --- Unity (vendored) ------------------------------------------------------
add_library(unity STATIC external/unity/unity.c)
target_include_directories(unity PUBLIC external/unity)
# The Unity in ESP-IDF brings in some target helpers via unity_config.h; we
# don't want any of that on host, so neuter the config include.
target_compile_definitions(unity PUBLIC UNITY_EXCLUDE_CONFIG_H)

# --- Modules under test ----------------------------------------------------
# Exactly the files extracted as pure-logic helpers. Adding anything else
# here should be a deliberate, reviewed choice — see tests/README.md.
add_library(vrod_pure STATIC
    ${MAIN_DIR}/engine/simulator/drive_model.c
    ${MAIN_DIR}/display/format.c
    ${MAIN_DIR}/display/gesture.c
    ${MAIN_DIR}/display/units.c
    ${MAIN_DIR}/display/widgets/smooth.c
    ${MAIN_DIR}/display/widgets/display_filter.c
    ${MAIN_DIR}/display/widgets/fuel_scale.c
    ${MAIN_DIR}/display/widgets/rpm_scale.c
    ${MAIN_DIR}/connectivity/phone/phone_data.c
    ${MAIN_DIR}/connectivity/phone/phone_protocol.c
    ${MAIN_DIR}/connectivity/phone/telemetry_codec.c
    ${MAIN_DIR}/connectivity/phone/raw_sniff_codec.c
    ${MAIN_DIR}/connectivity/phone/link_test.c
    ${MAIN_DIR}/contract/command.c
    ${MAIN_DIR}/display/settings/settings.c
    ${MAIN_DIR}/engine/vehicle/vehicle_data.c
    ${MAIN_DIR}/engine/vehicle/gear_calc.c
    ${MAIN_DIR}/engine/vehicle/trip_meter.c
    ${MAIN_DIR}/engine/vehicle/odo_meter.c
    ${MAIN_DIR}/engine/j1850/j1850_vpw.c
    ${MAIN_DIR}/engine/j1850/j1850_tx_logic.c
    ${MAIN_DIR}/engine/j1850/j1850_parse.c
    ${MAIN_DIR}/engine/j1850/dtc.c
    ${MAIN_DIR}/engine/j1850/j1850_driver.c
    ${MAIN_DIR}/engine/j1850/j1850_edge.c
    ${MAIN_DIR}/engine/j1850/frame_inject.c
    ${MAIN_DIR}/engine/j1850/ride_log_format.c
    ${MAIN_DIR}/engine/profile/bike_profile.c
    ${MAIN_DIR}/engine/profile/profile_vrscf_2009.c
    ${MAIN_DIR}/engine/profile/profile_registry.c
    ${MAIN_DIR}/connectivity/ble/ble_visibility.c
    ${MAIN_DIR}/display/gps/nmea.c
    ${MAIN_DIR}/display/gps/gps_source.c
    ${MAIN_DIR}/display/map/map_cells.c
    ${MAIN_DIR}/display/map/map_tile_msg.c
    ${MAIN_DIR}/display/map/map_view.c
    ${MAIN_DIR}/display/map/nav_msg.c
    external/freertos_stub/freertos_stub.c
    external/lvgl_tick_stub/lv_tick_stub.c
)
target_include_directories(vrod_pure PUBLIC
    ${MAIN_DIR}/engine/simulator
    ${MAIN_DIR}/contract
    ${MAIN_DIR}/display
    ${MAIN_DIR}/display/widgets
    ${MAIN_DIR}/connectivity/phone
    ${MAIN_DIR}/display/settings
    ${MAIN_DIR}/engine/vehicle
    ${MAIN_DIR}/engine/j1850
    ${MAIN_DIR}/engine/profile
    ${MAIN_DIR}/connectivity/ble
    ${MAIN_DIR}/display/gps
    ${MAIN_DIR}/display/map
    external/freertos_stub
    external/lvgl_tick_stub
)
# libm for the trig in the widget/geometry code that links on top.
target_link_libraries(vrod_pure PUBLIC m)

# --- Widget library --------------------------------------------------------
# Every display widget + the LVGL stub. The stub fakes the full surface the
# widgets touch (labels, images, canvas + a deterministic block-glyph
# rasterizer, timers, events, heap_caps) so even the baked-sprite widgets
# run their real bake/update code on host.
add_library(vrod_widgets STATIC
    ${MAIN_DIR}/display/widgets/tach_arc.c
    ${MAIN_DIR}/display/widgets/speed_display.c
    ${MAIN_DIR}/display/widgets/gear_indicator.c
    ${MAIN_DIR}/display/widgets/fuel_arc.c
    ${MAIN_DIR}/display/widgets/rpm_bar.c
    ${MAIN_DIR}/display/widgets/temp_display.c
    ${MAIN_DIR}/display/widgets/turn_signals.c
    ${MAIN_DIR}/display/widgets/clock_display.c
    ${MAIN_DIR}/display/widgets/odometer_display.c
    ${MAIN_DIR}/display/widgets/trip_display.c
    ${MAIN_DIR}/display/widgets/warning_lights.c
    ${MAIN_DIR}/display/widgets/notification_banner.c
    ${MAIN_DIR}/display/widgets/media_banner.c
    ${MAIN_DIR}/display/widgets/now_playing_display.c
    ${MAIN_DIR}/display/widget_util.c
    external/lvgl_stub/lvgl_stub.c
)
target_include_directories(vrod_widgets PUBLIC
    ${MAIN_DIR}/display
    ${MAIN_DIR}/display/widgets
    ${MAIN_DIR}/engine/vehicle
    external/lvgl_stub
    external/esp_compat
)
target_link_libraries(vrod_widgets PUBLIC vrod_pure)  # format helpers

# --- Tests -----------------------------------------------------------------
enable_testing()

function(add_unit_test name)
    add_executable(${name} tests/${name}.c tests/test_runner.c)
    target_link_libraries(${name} PRIVATE vrod_pure unity)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_unit_test(test_drive_model)
add_unit_test(test_frame_inject)
add_unit_test(test_format)
add_unit_test(test_smooth)
add_unit_test(test_display_filter)
add_unit_test(test_fuel_scale)
add_unit_test(test_rpm_scale)
add_unit_test(test_vehicle_data)
add_unit_test(test_gear_calc)
add_unit_test(test_trip_meter)
add_unit_test(test_odo_meter)
add_unit_test(test_units)
add_unit_test(test_settings)
add_unit_test(test_phone_protocol)
add_unit_test(test_telemetry_codec)
add_unit_test(test_raw_sniff_codec)
add_unit_test(test_link_test)
add_unit_test(test_phone_data)
add_unit_test(test_command)
add_unit_test(test_bike_profile)
add_unit_test(test_profile_registry)
add_unit_test(test_gesture)
add_unit_test(test_j1850_vpw)
add_unit_test(test_j1850_tx_logic)
add_unit_test(test_j1850_parse)
add_unit_test(test_dtc)
add_unit_test(test_j1850_driver)
add_unit_test(test_j1850_edge)
add_unit_test(test_ride_log_format)
add_unit_test(test_ble_visibility)
add_unit_test(test_nmea)
add_unit_test(test_gps_source)
add_unit_test(test_map_cells)
add_unit_test(test_map_tile_msg)
add_unit_test(test_map_view)
add_unit_test(test_nav_msg)

# Widget cache-regression tests link against the LVGL stub.
function(add_widget_test name)
    add_executable(${name} tests/${name}.c tests/test_runner.c)
    target_link_libraries(${name} PRIVATE vrod_widgets unity)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_widget_test(test_widget_caches)
add_widget_test(test_sprite_raster)
add_widget_test(test_tach_arc)

# Map tile parser: regression tests only (map_tile.c allocates, so it is not in
# the 100% branch gate - it compiles straight into the test, not vrod_pure).
add_executable(test_map_tile tests/test_map_tile.c tests/test_runner.c
    ${MAIN_DIR}/display/map/map_tile.c)
target_include_directories(test_map_tile PRIVATE ${MAIN_DIR}/display/map external/unity)
target_link_libraries(test_map_tile PRIVATE unity m)
add_test(NAME test_map_tile COMMAND test_map_tile)

# Tiles received from the phone: allocates, so regression-only (not in the gate).
add_executable(test_map_store tests/test_map_store.c tests/test_runner.c
    ${MAIN_DIR}/display/map/map_store.c ${MAIN_DIR}/display/map/map_tile.c)
target_link_libraries(test_map_store PRIVATE vrod_widgets unity)
add_test(NAME test_map_store COMMAND test_map_store)

add_executable(test_nav_store tests/test_nav_store.c tests/test_runner.c
    ${MAIN_DIR}/display/map/nav_store.c)
target_link_libraries(test_nav_store PRIVATE vrod_widgets unity)
add_test(NAME test_nav_store COMMAND test_nav_store)

add_executable(test_map_render tests/test_map_render.c tests/test_runner.c
    ${MAIN_DIR}/display/map/map_render.c ${MAIN_DIR}/display/map/map_tile.c)
target_include_directories(test_map_render PRIVATE ${MAIN_DIR}/display/map)
target_link_libraries(test_map_render PRIVATE vrod_widgets unity)
add_test(NAME test_map_render COMMAND test_map_render)

# world.hdr manifest reader: also allocates, so regression-only (not in the gate).
add_executable(test_map_world tests/test_map_world.c tests/test_runner.c
    ${MAIN_DIR}/display/map/map_world.c)
target_include_directories(test_map_world PRIVATE ${MAIN_DIR}/display/map external/unity)
target_link_libraries(test_map_world PRIVATE unity)
add_test(NAME test_map_world COMMAND test_map_world)

# Capture-corpus regression: replays every real captured frame through the
# profile decoder vs the frozen j1850_parse oracle. Data-driven, not in the
# coverage gate (the modules it exercises are gated by their own unit tests).
# CAPTURES_DIR is the checked-in on-bike log directory.
add_executable(test_capture_corpus tests/test_capture_corpus.c tests/test_runner.c)
target_link_libraries(test_capture_corpus PRIVATE vrod_pure unity)
target_compile_definitions(test_capture_corpus PRIVATE
    CAPTURES_DIR="${REPO_ROOT}/docs/captures")
add_test(NAME test_capture_corpus COMMAND test_capture_corpus)

# Host tool (not a test): emits the USB-injector line stream from drive_model +
# the real profile encoder. Reuses the exact tested C, so no logic diverges.
# Build:  cmake --build build --target frame_inject_gen
add_executable(frame_inject_gen EXCLUDE_FROM_ALL tools/frame_inject_gen.c)
target_link_libraries(frame_inject_gen PRIVATE vrod_pure)
