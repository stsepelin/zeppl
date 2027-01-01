#include "sdkconfig.h"  // must precede the CONFIG_ guard below, or it reads as 0
#include "discrete_inputs.h"

#if CONFIG_VROD_DISCRETE_INPUTS

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <stdbool.h>

#if CONFIG_VROD_RIDE_LOG
#include "ride_log.h"
#endif

// A Kconfig bool set to 'n' is not defined at all in sdkconfig.h - only 'y'
// becomes a #define. Every active-low option therefore needs an explicit 0
// fallback or the build breaks on whichever lanes happen to be 'n' (neutral
// defaults to y and would have been the only one to compile). Kconfig stays the
// single source of the value; these only supply the "not set" case.
#ifndef CONFIG_VROD_DISCRETE_TURN_L_ACTIVE_LOW
#define CONFIG_VROD_DISCRETE_TURN_L_ACTIVE_LOW 0
#endif
#ifndef CONFIG_VROD_DISCRETE_TURN_R_ACTIVE_LOW
#define CONFIG_VROD_DISCRETE_TURN_R_ACTIVE_LOW 0
#endif
#ifndef CONFIG_VROD_DISCRETE_BEAM_ACTIVE_LOW
#define CONFIG_VROD_DISCRETE_BEAM_ACTIVE_LOW 0
#endif
#ifndef CONFIG_VROD_DISCRETE_NEUTRAL_ACTIVE_LOW
#define CONFIG_VROD_DISCRETE_NEUTRAL_ACTIVE_LOW 0
#endif
#ifndef CONFIG_VROD_DISCRETE_OIL_ACTIVE_LOW
#define CONFIG_VROD_DISCRETE_OIL_ACTIVE_LOW 0
#endif
#ifndef CONFIG_VROD_DISCRETE_IGNITION_ACTIVE_LOW
#define CONFIG_VROD_DISCRETE_IGNITION_ACTIVE_LOW 0
#endif

// ---------------------------------------------------------------------------
// Claimed-pin guard. Derived from the "Claimed by the board / firmware" and
// "Claimed by the cluster" tables in firmware/docs/PINS.md - keep the two in
// step; if a pin is added there, add it here.
//
// This is deliberately a COMPILE-TIME check: a mistyped lane must fail the
// build, not fail on the bike. gpio_config() accepts most of these numbers
// without complaint, so the failure would otherwise be silent and remote. The
// sharpest case is 39-45: pointing a lane there breaks the microSD, which is
// the very ride log this feature writes to.
//
// -1 (lane not fitted) passes, because it is in none of the ranges.
#if CONFIG_VROD_GPS_UART
#define VROD_PIN_GPS_CLAIMED(p) ((p) == CONFIG_VROD_GPS_RX_GPIO)
#else
#define VROD_PIN_GPS_CLAIMED(p) 0
#endif

// 20, 22 and 24 are hardcoded rather than derived from
// CONFIG_VROD_J1850_RX_GPIO / CONFIG_VROD_J1850_TX_GPIO on purpose. Those two
// symbols depend on VROD_J1850_SNIFFER and VROD_J1850_TX respectively, and this
// reader is deliberately independent of both (it runs with the sniffer off and
// the ride log off). In that configuration the symbols do not exist, and because
// they would be used inside _Static_assert - real C, not the preprocessor - an
// undefined identifier is a hard compile error, not a silent 0. Deriving them
// safely needs a per-symbol "#ifndef ... #define ... 0" fallback, the same shape
// as the ACTIVE_LOW block above.
//
// CONSEQUENCE, stated plainly: if the J1850 TX pin ever moves off 24, this guard
// goes stale silently - it will keep protecting 24 and stop protecting the new
// pin. Same for RX off 20. 22 has no Kconfig symbol at all, so the literal is
// correct there regardless.
#define VROD_PIN_CLAIMED(p)                                                                        \
    ((p) == 0 || (p) == 1 ||     /* 32.768 kHz RTC crystal */                                      \
     (p) == 6 ||                 /* ESP32-C6 IO2 strap */                                          \
     ((p) >= 7 && (p) <= 13) ||  /* I2C (7,8) + I2S audio (9-13) */                                \
     ((p) >= 14 && (p) <= 19) || /* SDIO to the C6 - this is BLE/WiFi */                           \
     (p) == 20 ||                /* J1850 RX */                                                    \
     (p) == 22 ||                /* reserved: fuel-sender ADC */                                   \
     (p) == 23 ||                /* GT911 touch reset */                                           \
     (p) == 24 ||                /* J1850 TX, USB data */                                          \
     (p) == 25 ||                /* USB data */                                                    \
     (p) == 26 || (p) == 27 ||   /* LCD backlight PWM, LCD reset */                                \
     (p) == 33 ||                /* LCD TE */                                                      \
     (p) == 35 ||                /* BOOT strap */                                                  \
     (p) == 37 || (p) == 38 ||   /* UART0 console */                                               \
     ((p) >= 39 && (p) <= 45) || /* microSD slot (39-44) + SD power (45) */                        \
     (p) == 53 || (p) == 54 ||   /* audio PA enable, C6 reset */                                   \
     VROD_PIN_GPS_CLAIMED(p))

// GPIO46-48 are powered from VDD_IO_5, which only sd_mount() switches on. In a
// build that never mounts the card they read a dead pin, not a level.
#if CONFIG_VROD_RIDE_LOG || (CONFIG_VROD_MAP_SD && !CONFIG_VROD_MAP_PHONE)
#define VROD_PIN_UNPOWERED(p) 0
#else
#define VROD_PIN_UNPOWERED(p) ((p) >= 46 && (p) <= 48)
#endif

#define VROD_LANE_PIN_OK(p, lane)                                                                  \
    _Static_assert(!VROD_PIN_CLAIMED(p),                                                           \
                   "discrete lane '" lane "' points at a GPIO claimed by the board, the "          \
                   "cluster or a strap - see firmware/docs/PINS.md");                              \
    _Static_assert(!VROD_PIN_UNPOWERED(p),                                                         \
                   "discrete lane '" lane "' is on GPIO46-48, which have no power unless the "     \
                   "ride log or the SD map is enabled")

VROD_LANE_PIN_OK(CONFIG_VROD_DISCRETE_TURN_L_GPIO, "turn_l");
VROD_LANE_PIN_OK(CONFIG_VROD_DISCRETE_TURN_R_GPIO, "turn_r");
VROD_LANE_PIN_OK(CONFIG_VROD_DISCRETE_BEAM_GPIO, "beam");
VROD_LANE_PIN_OK(CONFIG_VROD_DISCRETE_NEUTRAL_GPIO, "neutral");
VROD_LANE_PIN_OK(CONFIG_VROD_DISCRETE_OIL_GPIO, "oil");
VROD_LANE_PIN_OK(CONFIG_VROD_DISCRETE_IGNITION_GPIO, "ignition");

// Two lanes on the same pin would read identically and look like a wiring fault
// that isn't there. Cheap to catch here, expensive to chase on the bike.
#define VROD_LANES_DISTINCT(a, b, na, nb)                                                          \
    _Static_assert((a) < 0 || (b) < 0 || (a) != (b),                                               \
                   "discrete lanes '" na "' and '" nb "' share a GPIO")

VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_TURN_L_GPIO, CONFIG_VROD_DISCRETE_TURN_R_GPIO, "turn_l",
                    "turn_r");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_TURN_L_GPIO, CONFIG_VROD_DISCRETE_BEAM_GPIO, "turn_l",
                    "beam");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_TURN_L_GPIO, CONFIG_VROD_DISCRETE_NEUTRAL_GPIO, "turn_l",
                    "neutral");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_TURN_L_GPIO, CONFIG_VROD_DISCRETE_OIL_GPIO, "turn_l",
                    "oil");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_TURN_R_GPIO, CONFIG_VROD_DISCRETE_BEAM_GPIO, "turn_r",
                    "beam");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_TURN_R_GPIO, CONFIG_VROD_DISCRETE_NEUTRAL_GPIO, "turn_r",
                    "neutral");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_TURN_R_GPIO, CONFIG_VROD_DISCRETE_OIL_GPIO, "turn_r",
                    "oil");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_BEAM_GPIO, CONFIG_VROD_DISCRETE_NEUTRAL_GPIO, "beam",
                    "neutral");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_BEAM_GPIO, CONFIG_VROD_DISCRETE_OIL_GPIO, "beam", "oil");
VROD_LANES_DISTINCT(CONFIG_VROD_DISCRETE_NEUTRAL_GPIO, CONFIG_VROD_DISCRETE_OIL_GPIO, "neutral",
                    "oil");
// ---------------------------------------------------------------------------

static const char *TAG = "discrete";

// 20-50 ms per the bench plan: fast enough to catch flasher-relay edges, slow
// enough to stay off the decode path's toes. Deliberately NO debounce - raw
// bounce is the diagnostic data this exists for.
#define POLL_MS 25

// Periodic all-lane line so state is readable with nothing being toggled.
#define SNAPSHOT_MS 2000

typedef struct {
    const char *name;        // lane label, matches the comb/divider tables
    int         gpio;        // -1 = lane not fitted, skipped entirely
    bool        active_low;  // per-bike, measured; never hard-coded here
} lane_t;

// The ONLY place the pin binding and the polarity appear. Every value comes
// from Kconfig so a bench result is a menuconfig change, not a code edit.
// Order matches the comb top-to-bottom: rows 12/14/16/20/22/24.
static lane_t s_lanes[] = {
    {"turn_l", CONFIG_VROD_DISCRETE_TURN_L_GPIO, CONFIG_VROD_DISCRETE_TURN_L_ACTIVE_LOW},
    {"turn_r", CONFIG_VROD_DISCRETE_TURN_R_GPIO, CONFIG_VROD_DISCRETE_TURN_R_ACTIVE_LOW},
    {"beam", CONFIG_VROD_DISCRETE_BEAM_GPIO, CONFIG_VROD_DISCRETE_BEAM_ACTIVE_LOW},
    {"neutral", CONFIG_VROD_DISCRETE_NEUTRAL_GPIO, CONFIG_VROD_DISCRETE_NEUTRAL_ACTIVE_LOW},
    {"oil", CONFIG_VROD_DISCRETE_OIL_GPIO, CONFIG_VROD_DISCRETE_OIL_ACTIVE_LOW},
    {"ignition", CONFIG_VROD_DISCRETE_IGNITION_GPIO, CONFIG_VROD_DISCRETE_IGNITION_ACTIVE_LOW},
};
#define LANE_COUNT (sizeof(s_lanes) / sizeof(s_lanes[0]))

static int s_last_raw[LANE_COUNT];  // -1 = no reading yet, so the first poll
                                    // always logs and the initial state lands
                                    // in the log rather than being assumed

static bool logical_of(const lane_t *l, int raw)
{
    return l->active_low ? (raw == 0) : (raw != 0);
}

static void discrete_task(void *arg)
{
    (void)arg;
    int fitted = 0;

    for (size_t i = 0; i < LANE_COUNT; i++) {
        s_last_raw[i] = -1;
        if (s_lanes[i].gpio < 0) {
            ESP_LOGI(TAG, "lane %-8s not fitted (GPIO -1), skipped", s_lanes[i].name);
            continue;
        }
        // No internal pull-up and no internal pull-down. The external 10k/2k7
        // divider is the only thing driving this pin; an internal pull would
        // sit across the lower leg and shift the very level being measured.
        const gpio_config_t cfg = {
            .pin_bit_mask = 1ULL << s_lanes[i].gpio,
            .mode         = GPIO_MODE_INPUT,
            .pull_up_en   = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type    = GPIO_INTR_DISABLE,
        };
        esp_err_t err = gpio_config(&cfg);
        if (err != ESP_OK) {
            // Never fatal. ESP_ERROR_CHECK here would abort app_main and
            // boot-loop the whole cluster - display, J1850 and all - possibly
            // mid-ride, because of one mistyped lane. Skip it, keep the rest.
            ESP_LOGE(TAG, "lane %-8s GPIO%d config failed (%s) - lane SKIPPED", s_lanes[i].name,
                     s_lanes[i].gpio, esp_err_to_name(err));
            s_lanes[i].gpio = -1;
            continue;
        }
        ESP_LOGI(TAG, "lane %-8s GPIO%d active_%s", s_lanes[i].name, s_lanes[i].gpio,
                 s_lanes[i].active_low ? "LOW" : "HIGH");
        fitted++;
    }

    if (fitted == 0) {
        ESP_LOGW(TAG, "no lanes fitted - every GPIO is -1, nothing to poll");
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGW(TAG, "polling %d lane(s) every %d ms, no debounce (raw bounce is data)", fitted,
             POLL_MS);

    uint32_t since_snapshot = 0;
#if CONFIG_VROD_RIDE_LOG
    uint32_t session = 0;
#endif
    for (;;) {
#if CONFIG_VROD_RIDE_LOG
        // A recording can start long after boot: forget the last levels so its
        // file opens with every lane's state, including lanes that never move.
        ride_log_stats_t rl;
        ride_log_get_stats(&rl);
        if (rl.session != session) {
            session = rl.session;
            for (size_t i = 0; i < LANE_COUNT; i++)
                s_last_raw[i] = -1;
        }
#endif
        for (size_t i = 0; i < LANE_COUNT; i++) {
            if (s_lanes[i].gpio < 0)
                continue;
            int raw = gpio_get_level((gpio_num_t)s_lanes[i].gpio);
            if (raw == s_last_raw[i])
                continue;
            s_last_raw[i] = raw;
            bool logical  = logical_of(&s_lanes[i], raw);
            // Both raw and logical are logged on purpose: it lets the
            // active-low setting be VERIFIED from the log instead of trusted.
            ESP_LOGI(TAG, "%-8s GPIO%-2d raw=%d logical=%d (%s)", s_lanes[i].name, s_lanes[i].gpio,
                     raw, logical ? 1 : 0, logical ? "ON" : "off");
#if CONFIG_VROD_RIDE_LOG
            ride_log_discrete(s_lanes[i].name, s_lanes[i].gpio, raw, logical);
#endif
        }

        since_snapshot += POLL_MS;
        if (since_snapshot >= SNAPSHOT_MS) {
            since_snapshot = 0;
            char line[160];
            int  n = 0;
            for (size_t i = 0; i < LANE_COUNT && n < (int)sizeof(line) - 1; i++) {
                if (s_lanes[i].gpio < 0)
                    continue;
                n += snprintf(line + n, sizeof(line) - n, "%s=%d/%d ", s_lanes[i].name,
                              s_last_raw[i], logical_of(&s_lanes[i], s_last_raw[i]) ? 1 : 0);
            }
            ESP_LOGI(TAG, "snapshot raw/logical: %s", line);
        }

        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
    }
}

void discrete_inputs_start(void)
{
    // Core 0 alongside the other bike-side producers; never core 1 (LVGL).
    xTaskCreatePinnedToCore(discrete_task, "discrete", 3072, NULL, 4, NULL, 0);
}

#else
void discrete_inputs_start(void) {}
#endif
