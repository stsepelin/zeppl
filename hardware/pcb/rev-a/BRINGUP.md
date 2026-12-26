# Rev A: first power-up

**Nothing here has been run.** Expected values are calculated (`worst_case.py`).
Do the steps in order and stop at the first wrong value. The display is
connected last.

Needed: a bench supply with adjustable current limit, a second 3.3 V source, a
multimeter, two 10 ohm 10 W resistors.

Rules: change wires only with all power off, USB included. If the supply goes
into current limit and stays there for more than a second, or something is hot or
smells, switch off and find out why before trying again. Test one board fully before powering a second.

Test points: `VIN` 12 V after D2, `5VB` converter output, `5V` after the eFuse,
`3V3`, `GND`, `BUS`, `RX`, `TX`.

## 1. Look, no power

- J2 is on the underside, C5's plus is on the left, no solder bridges at U2 and U3.
- Resistance to `GND` from `VIN`, `5VB`, `5V` and `3V3`: no short. A reading that
  climbs is a capacitor charging and is fine.

## 2. Supply alone

12 V on J1 pin 6, minus on pin 5, limit 0.1 A. No display, no 3.3 V. The limit
light may flash at switch-on: that is C5 charging, well under a second.

| Check | Expected |
|---|---|
| `VIN` | a few tenths of a volt below the input |
| `5VB` and `5V` | 4.79 to 5.23 V |
| LED D60 | lit |
| Raise the input slowly from 0 V | starts between 4.4 and 6.5 V |
| Reversed supply leads, limit 0.1 A | no 5 V, nothing warm |

Then raise the limit to 1 A and load `5V` with one 10 ohm resistor (0.5 A), then
two in parallel (1 A). It must stay above 4.75 V. Feel L1, U1 and U2 after ten minutes.

## 3. Inputs

12 V as before, plus 3.3 V on `3V3` with a 0.05 A limit. Measure at the J2 pin.

| Wire | J1 pin | J2 pin | Drive | Reads about 3.1 V when |
|---|---|---|---|---|
| turn left | 3 | 9 | 12 V | 12 V applied |
| turn right | 4 | 5 | 12 V | 12 V applied |
| high beam | 2 | 11 | 12 V | 12 V applied |
| neutral | 10 | 2 | 12 V | 12 V applied (in gear) |
| accessory | 12 | 19 | 12 V | 12 V applied |
| spare | 8 | 21 | 12 V | 12 V applied |
| oil | 9 | 16 | **to ground** | grounded (no pressure) |
| key on | - | 6 | - | the board has 12 V |

Off must be close to 0 V. **No J2 pin may ever exceed 3.4 V,
except 38 and 40, which carry the 5 V from step 2.** Fuel: 0 to 4 V on
J1 pin 11 gives about half of it on J2 pin 30. Battery: J2 pin 29 gives 1.65 to
1.78 V at 16 V.

## 4. Display

- On the bare display board, check J8 with a meter: upper row left end = GND,
  upper row right end = 3.3 V, lower row right two = 5 V.
- Try the header by hand first. 5 mm spacers plus a 0.5 mm washer under each;
  nylon spacer and screw at (3.5, 11) by the antenna.
- Flash the rev A firmware **before** the boards are joined.
- Limit 1.5 A. Record the real current: the estimate is 0.6 A running, 1.8 A at
  worst with the speaker loud.

## 5. J1850, no motorcycle

Bus loaded with 1.5 kohm to ground. Check: bus level when driven 6.7 to 8.0 V,
0 V at rest, no pulse longer than 1.3 ms even with the TX pin held high, and
that the board receives its own frames. With a scope: a 64 us pulse should
measure about 68 to 75 us on the bus.

## 6. Abuse

| Test | Pass |
|---|---|
| power on, 20 times | boots every time |
| slow 0-12-0 V, 20 times | boots by itself |
| dip to 6 V for a second | may restart, recovers alone |
| power cut while logging, 50 times | SD card still readable |
| 12 V on the turn wires with pin 6 dead | `3V3` stays below 0.5 V |
| 24 hours | no restart |
| cold to 0 C, warm to 50 C | works; the display is rated 0 to 60 C |

Load dump and jump start are calculated only and are not bench-tested here.
