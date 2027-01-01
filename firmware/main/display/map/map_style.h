#pragma once
#include <stdint.h>

// On-device mirror of tools/maptiles/styles.py. The baker stores only a style
// id per feature; the id -> colour/width mapping lives here so restyling never
// needs a re-bake. Colours are RGB565 (the cluster's native format).

#define MAP_RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

#define MAP_STYLE_MINOR    0   // residential, service, unclassified
#define MAP_STYLE_MID      1   // secondary, tertiary
#define MAP_STYLE_PRIMARY  2   // primary
#define MAP_STYLE_MAJOR    3   // motorway, trunk
#define MAP_STYLE_WATER    10  // water fill
#define MAP_STYLE_BUILDING 11  // building footprint fill

#define MAP_STYLE_GREEN 12  // woods, grass and parks

#define MAP_BG565 MAP_RGB565(0x10, 0x11, 0x16)

// A dark rim around every road, which keeps close ones apart.
#define MAP_CASING565 MAP_RGB565(0x08, 0x09, 0x0B)
#define MAP_CASING_PX 1.5f

typedef struct {
    uint16_t color;
    uint8_t  width;  // stroke width in px at 256 px/tile; scaled at render time
} map_style_t;

// Base stroke width at 256 px/tile; the renderer scales by (ppt / 256).
static inline map_style_t map_style(uint8_t id)
{
    switch (id) {
    case MAP_STYLE_MID:
        return (map_style_t){MAP_RGB565(0x8A, 0x91, 0x9D), 6};
    case MAP_STYLE_PRIMARY:
        return (map_style_t){MAP_RGB565(0xC9, 0xA2, 0x4B), 9};
    case MAP_STYLE_MAJOR:
        return (map_style_t){MAP_RGB565(0xE6, 0xB8, 0x4B), 12};
    case MAP_STYLE_WATER:
        return (map_style_t){MAP_RGB565(0x1B, 0x3A, 0x5C), 2};
    case MAP_STYLE_BUILDING:
        return (map_style_t){MAP_RGB565(0x22, 0x25, 0x2D), 0};
    case MAP_STYLE_GREEN:
        return (map_style_t){MAP_RGB565(0x14, 0x24, 0x1A), 0};
    case MAP_STYLE_MINOR:
    default:
        return (map_style_t){MAP_RGB565(0x5E, 0x64, 0x6E), 4};
    }
}
