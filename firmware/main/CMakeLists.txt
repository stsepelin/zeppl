idf_component_register(
    SRCS
        main.c
        engine/command_handler.c
        engine/profile/bike_profile.c
        engine/profile/profile_vrscf_2009.c
        engine/profile/profile_registry.c
        contract/command.c
        connectivity/ble/ble_peripheral.c
        connectivity/ble/ble_visibility.c
        connectivity/phone/phone_data.c
        connectivity/phone/phone_protocol.c
        connectivity/phone/icon_cache.c
        connectivity/phone/telemetry_codec.c
        connectivity/phone/telemetry_publisher.c
        connectivity/phone/raw_sniff_codec.c
        connectivity/phone/link_test.c
        display/settings/settings.c
        display/settings/settings_store.c
        display/sound/sound.c
        engine/vehicle/vehicle_data.c
        engine/vehicle/gear_calc.c
        engine/vehicle/trip_meter.c
        engine/vehicle/odo_meter.c
        display/gps/gps_source.c
        display/boot_screen.c
        display/screen_ride.c
        display/screen_settings.c
        display/screen_settings_general.c
        display/screen_settings_trip.c
        display/screen_settings_odoset.c
        display/screen_settings_bluetooth.c
        display/screen_pairing.c
        display/ui_manager.c
        display/format.c
        display/gesture.c
        display/units.c
        display/widget_util.c
        display/widgets/tach_arc.c
        display/widgets/smooth.c
        display/widgets/display_filter.c
        display/widgets/speed_display.c
        display/widgets/gear_indicator.c
        display/widgets/fuel_arc.c
        display/widgets/fuel_scale.c

        display/widgets/rpm_bar.c

        display/widgets/rpm_scale.c
        display/widgets/turn_signals.c
        display/widgets/temp_display.c
        display/widgets/warning_lights.c
        display/widgets/clock_display.c
        display/widgets/odometer_display.c
        display/widgets/trip_display.c
        display/widgets/notification_banner.c
        display/widgets/now_playing_display.c
        display/widgets/media_banner.c
        display/fonts/emoji_font.c
        display/fonts/jbm_bold_26.c
        display/fonts/jbm_bold_33.c
        display/fonts/jbm_bold_45.c
        display/fonts/jbm_bold_72.c
        display/fonts/jbm_bold_90.c
        display/fonts/jbm_bold_144.c
        display/fonts/mdi_36.c
        display/fonts/mdi_50.c
        display/fonts/mdi_60.c
        display/fonts/mdi_96.c
    INCLUDE_DIRS
        .
        contract
        engine
        connectivity/ble
        connectivity/phone
        display/settings
        display/sound
        engine/vehicle
        engine/j1850
        engine/discrete
        engine/profile
        display/gps
        display
        display/widgets
        display/fonts
        display/map
        storage
    EMBED_FILES
        assets/boot.gif
        assets/emoji.ttf
    # esp_adc linkage used to crash-loop this board (near-zero
    # pre-scheduler heap margin on rev<v3 silicon — fixed by the SDIO
    # queue sizing in sdkconfig.defaults; see ble-bringup-bisect.md).
    REQUIRES waveshare__esp32_p4_wifi6_touch_lcd_xc lvgl__lvgl nvs_flash
             espressif__esp_codec_dev bt spi_flash esp_adc
             esp_driver_rmt esp_driver_gptimer
             esp_driver_usb_serial_jtag  # USB frame injector (usb_inject.c)
             esp_driver_uart  # GPS module and the ride-log serial dump
             fatfs esp_driver_sdmmc sdmmc  # ride-log SD sink (CONFIG_VROD_RIDE_LOG)
    LDFRAGMENTS linker.lf
)

# Vector map (CONFIG_VROD_MAP_SD): tile parser, rasteriser, compact screen +
# the SD tile source. Loads a ZMTA archive off microSD (tools/maptiles/pack.py)
# into PSRAM and scrolls it from live GPS + bus data.
if(CONFIG_VROD_MAP_SD)
    target_sources(${COMPONENT_LIB} PRIVATE
        display/map/map_tile.c
        display/map/map_render.c
        display/map/map_source.c
        display/map/map_store.c
        display/map/map_tile_msg.c
        display/map/map_cells.c
        display/map/map_world.c
        display/map/map_view.c
        display/map/nav_msg.c
        display/map/nav_store.c
        display/nav_banner.c
        display/screen_map.c)
endif()
if(CONFIG_VROD_MAP_SD)
    target_sources(${COMPONENT_LIB} PRIVATE display/map/map_sd.c)
endif()
if(CONFIG_VROD_MAP_PHONE)
    target_sources(${COMPONENT_LIB} PRIVATE display/map/map_phone.c)
endif()
# Shared microSD mount, used by the ride log and the SD map (whichever is on).
if(CONFIG_VROD_RIDE_LOG OR CONFIG_VROD_MAP_SD)
    target_sources(${COMPONENT_LIB} PRIVATE storage/sd_mount.c)
endif()

# Bench pin-identification tool — see docs/PINS.md.
if(NOT CONFIG_VROD_PIN_WIGGLE_GPIO EQUAL -1)
    target_sources(${COMPONENT_LIB} PRIVATE pin_wiggle.c)
endif()

# esp_adc boot-crash repro — see main/adc_repro.c.
if(CONFIG_VROD_ADC_REPRO)
    target_sources(${COMPONENT_LIB} PRIVATE adc_repro.c)
endif()

# NEO-6M/M8N GPS module: NMEA reader task publishing into gps_source, which the
# map view prefers over the phone GPS. nmea.c is the host-tested parser;
# gps_source.c (the shared fix store) is always compiled so the map's fusion
# reads an empty store and falls back to the phone when the module is absent.
if(CONFIG_VROD_GPS_UART)
    target_sources(${COMPONENT_LIB} PRIVATE display/gps/nmea.c display/gps/gps_uart.c)
endif()

# J1850 codec (Phase 2). j1850_vpw.c is the host-tested VPW encoder +
# decoder, shared by the passive sniffer (Stage 2) and the TX driver
# (Stage 4); pull it in once if either side is compiled.
if(CONFIG_VROD_J1850_SNIFFER OR CONFIG_VROD_J1850_TX)
    target_sources(${COMPONENT_LIB} PRIVATE engine/j1850/j1850_vpw.c)
endif()

# Passive capture (Stage 2): GPIO-edge glue + the bench diagnostics screen.
if(CONFIG_VROD_J1850_SNIFFER)
    target_sources(${COMPONENT_LIB} PRIVATE
        engine/j1850/j1850_sniffer.c
        engine/j1850/ride_log_format.c   # frame->line formatter; also the shared gear label
        display/screen_bench.c
    )
endif()

# On-board ride log (laptop-free capture): SD/FATFS sink + flush task. Pure
# formatting lives in ride_log_format.c (compiled with the sniffer above).
if(CONFIG_VROD_RIDE_LOG)
    target_sources(${COMPONENT_LIB} PRIVATE engine/j1850/ride_log.c)
endif()

# Toggling edge->level tracker (Phase 3 RX experiment prep). Gate (a):
# compiles the host-tested j1850_edge module into the firmware. It is NOT
# wired into the live ISR here — that is gate (b) VROD_J1850_TOGGLE_ISR_LIVE,
# deferred to Phase 3. See docs/reference/j1850-toggling-isr-candidate.md.
if(CONFIG_VROD_J1850_TOGGLE_ISR)
    target_sources(${COMPONENT_LIB} PRIVATE engine/j1850/j1850_edge.c)
endif()

# Six 12V discrete lanes (Phase 3): diagnostic reader for the signal board's
# divider outputs. Independent of the J1850 blocks — it works with the ride log
# on (SD) or off (serial only). Pin binding + polarity live only in Kconfig.
if(CONFIG_VROD_DISCRETE_INPUTS)
    target_sources(${COMPONENT_LIB} PRIVATE engine/discrete/discrete_inputs.c)
endif()

# Vehicle-data producer (Stage 3): pure decode table + the driver glue
# that feeds the sniffer's decoded frames into vehicle_data.
if(CONFIG_VROD_J1850)
    target_sources(${COMPONENT_LIB} PRIVATE
        engine/j1850/j1850_parse.c
        engine/j1850/j1850_driver.c
        engine/j1850/j1850_bench_feed.c   # bench-only synthetic SPEED/RPM (self-guarded)
        engine/j1850/frame_inject.c       # host-tested wire codec for the USB injector
        engine/j1850/usb_inject.c         # always-on USB frame reader -> j1850_driver_feed
        engine/vehicle/odo_store.c   # NVS persistence for the driver's odometer/trips
    )
endif()

# TX driver (Stage 4): RMT-timed symbols + the watchdog. j1850_tx_logic.c
# is the host-tested pure part (CRC frame build + dominant-time guard).
if(CONFIG_VROD_J1850_TX)
    target_sources(${COMPONENT_LIB} PRIVATE
        engine/j1850/j1850_tx_logic.c
        engine/j1850/j1850_tx.c
    )
endif()

# DTC (Stage 5): the host-tested request/response/format/result codec (dtc.c)
# is shared by the standalone serial probe (dtc_probe.c, VROD_J1850_DTC_PROBE)
# and the phone-facing read/clear service (dtc_service.c, VROD_J1850_DTC).
if(CONFIG_VROD_J1850_DTC_PROBE OR CONFIG_VROD_J1850_DTC)
    target_sources(${COMPONENT_LIB} PRIVATE engine/j1850/dtc.c)
endif()
if(CONFIG_VROD_J1850_DTC_PROBE)
    target_sources(${COMPONENT_LIB} PRIVATE engine/j1850/dtc_probe.c)
endif()
if(CONFIG_VROD_J1850_DTC)
    target_sources(${COMPONENT_LIB} PRIVATE engine/j1850/dtc_service.c)
endif()

# Raw-sniff capture (adaptive layer): forwards every sniffed frame to the phone
# as a 0x50 TLV. Needs the sniffer.
if(CONFIG_VROD_J1850_RAW_SNIFF)
    target_sources(${COMPONENT_LIB} PRIVATE engine/j1850/raw_sniff.c)
endif()

# Bus-amplitude ADC probe (Stage 4 TX prep) — dedicated ADC pin, see
# main/engine/j1850/j1850_adc_probe.c. VROD_J1850_ADC_GPIO only exists when the
# sniffer is on (it depends on it), so gate on the sniffer too — an
# undefined symbol is not -1, and would otherwise compile the probe into
# default builds where the symbol doesn't exist.
if(CONFIG_VROD_J1850_SNIFFER AND NOT CONFIG_VROD_J1850_ADC_GPIO EQUAL -1)
    target_sources(${COMPONENT_LIB} PRIVATE engine/j1850/j1850_adc_probe.c)
endif()

# Generated font files (from lv_font_conv) use `#ifdef LV_LVGL_H_INCLUDE_SIMPLE`
# to pick between `#include "lvgl.h"` and `#include "lvgl/lvgl.h"`. We want the
# simple form so the font .c files compile inside the main component.
target_compile_definitions(${COMPONENT_LIB} PRIVATE LV_LVGL_H_INCLUDE_SIMPLE)

# jbm_bold_26 / jbm_bold_33 have their `lv_font_t` struct definition
# manually patched to drop `const` (search the .c files for the literal
# "lv_font_t jbm_bold_" — no `const` qualifier on those lines). Without
# that the FreeType emoji fallback can't be attached at boot: ESP32-P4
# maps .rodata to flash (XIP), so writing to the fallback field through
# a const cast would fault. The big glyph bitmap and dsc tables still
# have `const` and stay in flash. If you regenerate either font via
# lv_font_conv (see the `Opts:` comment in each file's header), re-apply
# the const strip on the lv_font_t line — see CLAUDE.md note.

# LVGL fast-mem section override — two concerns served by this one line:
#  1) GCC 15 rejects LVGL's bundled LV_ATTRIBUTE_FAST_MEM=IRAM_ATTR because
#     IRAM_ATTR's __COUNTER__ produces different .iram1.N section names for
#     the header decl and the .c definition. A stable section name fixes it.
#  2) Route the ~118 KB block to flash (.text.lvgl_fast). Putting the
#     whole block in IRAM no longer links — stage 5's mbedtls ECC + BLE
#     SM additions pushed the cumulative IRAM-marked section size past
#     the placer's budget under -Wl,--enable-non-contiguous-regions on
#     P4 < v3 silicon (binutils 2.45 segfaults at the final ld step,
#     discards include _global_interrupt_handler and the spi_flash
#     generic driver). See docs/ble-bringup-bisect.md.
#
# The flash placement DOES cost render time — measured at 110 ms / 7 FPS
# during a tach sweep, vs the ~30 FPS the perf-bake commit (35c67c2) was
# measured at with .iram1.lvgl_fast back when it still linked. The fix
# is in main/linker.lf, which surgically pulls just the inner ARGB->RGB565
# blender into internal SRAM. Recovers most of the loss without
# re-triggering the link trap.
idf_component_get_property(LVGL_LIB lvgl__lvgl COMPONENT_LIB)
target_compile_definitions(${LVGL_LIB} PUBLIC
    "LV_ATTRIBUTE_FAST_MEM=__attribute__((section(\".text.lvgl_fast\")))"
)

# esp_hosted reports the C6 firmware version without a request to the C6 only
# through this internal header; the public call costs a 5 s timeout on old firmware.
idf_component_get_property(HOSTED_DIR espressif__esp_hosted COMPONENT_DIR)
target_include_directories(${COMPONENT_LIB} PRIVATE
    "${HOSTED_DIR}/host/mcu/eh_host_mcu_transport/include"
    "${HOSTED_DIR}/common/eh_common/include"
)
