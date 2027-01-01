# Desktop simulator

Runs the real production widget code in an SDL2 window. The deterministic
drive_model cycle (`main/engine/simulator/`, stepped by `sim_producer.c`) drives
`vehicle_data` from a real pthread, the LVGL UI thread renders, and what you see
is exactly what the device would render — minus the GIF boot screen.

Iterate on layout, colours, animation timing, etc. without flashing.

## One-time setup

macOS:

```sh
brew install sdl2
```

Linux:

```sh
sudo apt-get install libsdl2-dev
```

## Build + run

```sh
cd simulator
cmake -B build -S .
cmake --build build --parallel
./build/vrod_sim
```

Quit by closing the SDL window or hitting Ctrl-C.

## Map benchmark

`map_perf` replays a recorded route through the real map code, headless, and
prints timings plus a hash of every pixel. After an optimisation the timings
should move and the hashes must not, unless the change is to the picture. The fixtures left the tree with the
flash-embedded demo, so take them from history:

```sh
git show 78daf7cf^:firmware/main/assets/corridor.zmta > /tmp/corridor.zmta
git show 78daf7cf^:firmware/main/assets/track.txt > /tmp/track.txt
cmake -B build-perf -S . -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build-perf --target map_perf --parallel
./build-perf/map_perf /tmp/corridor.zmta /tmp/track.txt
```

Build with `RelWithDebInfo` (`-O2`, as the firmware does); the default build is
unoptimised. Host timings are relative: they do not model the P4's PSRAM.

| Row | Measures |
|---|---|
| `heading-up` | per-frame map render while riding (rotated view) |
| `zoomed-out` | the same at the scale used at speed, which touches more tiles |
| `north-up` | per-frame map render without rotation |
| `tile` | rasterising one new tile, the cause of frame spikes |
| `uncached` | redrawing the whole view each frame, as before the tile cache |

## What's connected

| Piece | Source | How |
|---|---|---|
| Widgets | `main/display/widgets/*.c` | Same .c files the firmware compiles |
| Ride screen | `main/display/screen_ride.c` | Same |
| Sim cycle | `main/engine/simulator/drive_model.c` + `sim_producer.c` | Real pthread via FreeRTOS shim |
| Vehicle state | `main/engine/vehicle/vehicle_data.c` | Real pthread mutex |
| Fonts | `main/display/fonts/*.c` | Same baked tables |

## What's *not* connected

- **Boot screen** — relies on the firmware's `EMBED_FILES` for `boot.gif`,
  which is ESP-IDF-only. The simulator loads straight into the ride screen.
- **PPA / DSI / actual panel timing** — the simulator renders to a window;
  panel-level performance characteristics (PSRAM bandwidth, refresh
  tearing) don't show up here.
- **Touch** — the panel has GT911 touch; SDL gives us mouse events instead.

## Files

```
simulator/
├── CMakeLists.txt          # finds SDL2 + LVGL, links the firmware widgets
├── main.c                  # SDL2 window, LVGL init, render loop
├── lv_conf.h               # LVGL build config (SDL driver + pthread OS)
├── test_bridge.c/.h        # TCP listener (localhost:7700) → phone protocol,
│                           #   driven by tools/notify.py at the repo root
├── ble_peripheral_shim.c   # stubs the cluster's BLE surface on desktop
├── ui_manager_shim.c       # desktop stand-in for screen switching
├── external/
│   ├── esp_compat/         # esp_heap_caps.h, esp_log.h shims
│   └── freertos_shim/      # pthread-backed FreeRTOS surface
└── README.md
```

To poke phone notifications without hardware: run the sim, then e.g.
`python3 ../../tools/notify.py --sms "Mom" "running late"` — same TLV
pipeline the cluster's BLE RX uses (Phase 1 Stage 4).

If you add a widget to `main/display/widgets/`, add it to the source
list in `CMakeLists.txt` here too.
