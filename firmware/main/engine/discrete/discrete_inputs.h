#pragma once

// Six 12V discrete lanes (turn L/R, high beam, neutral, oil, ignition) read
// through the signal board's 10k/2k7 dividers. Bench/on-bike diagnostic reader:
// it polls raw, logs every change, and feeds the ride log. It does NOT write
// vehicle_data yet - polarity is per-bike and only two lanes are measured, so
// nothing downstream should consume these until the on-bike run settles them.
//
// Pin binding and polarity live ENTIRELY in Kconfig. A lane whose GPIO is -1 is
// "not fitted" and is skipped completely. Compiled out at
// CONFIG_VROD_DISCRETE_INPUTS=n.
//
// See docs/schematics/j1850_signal_board.md ("Divider lanes (x6)", "P4 comb")
// and firmware/docs/PINS.md for the pin-confirmation table.
void discrete_inputs_start(void);
