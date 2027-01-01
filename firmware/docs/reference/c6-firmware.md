# ESP32-C6 co-processor firmware

The C6 on the display board carries the Bluetooth radio. Its firmware is separate
from the cluster firmware and is not rebuilt or flashed by `idf.py flash`.

Updated on 2027-01-01 from the factory image (which reports version 0.0.0) to
esp_hosted 3.1.0, so both sides of the link match.

## Build

Use `examples/bluetooth/esp_hosted_nimble/bleprph_minimal/cp` from the esp_hosted
component, target `esp32c6`, with one line added to its `sdkconfig.defaults`:

```
CONFIG_EH_TRANSPORT_CP_SDIO_MODE_PACKET=y
```

Packet mode is required here. The C6 advertises its transfer size and the P4
allocates DMA buffers to match. Measured on the display with a phone connected:

| C6 SDIO mode | P4 receive buffers | Free internal RAM | Free DMA RAM | Phone link |
|---|---|---|---|---|
| Aggregation (default) | 2 x 15872 B | 14 KB | 0.5 KB | stalls about 8 s after connecting |
| Stream | 2 x 21504 B | 18 KB | 0.7 KB | stalls the same way |
| Packet | 2 x 1536 B | 58 KB | 19 KB | 197 notifications, no failures |

The larger modes only raise throughput, which matters for Wi-Fi. Wi-Fi is off.

## Install

There is no programming connector for the C6, so the P4 sends it the image over
SDIO: `esp_hosted_slave_ota_begin`, `_write` in 1400-byte chunks, `_end`, and, when
the running C6 firmware is 2.6.0 or newer, `_activate`. This takes a one-off P4
application; flash the cluster firmware again afterwards. The vendor example is
`examples/ota/coprocessor_ota`.

An image that does not start leaves Bluetooth off until the C6 is reflashed through
its own pads. The factory image cannot be read back.
