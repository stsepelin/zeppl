#!/usr/bin/env python3
"""Worst-case arithmetic for rev A. CALCULATED from datasheet limits, not measured.

Every bound is taken over the corners of the listed tolerances. A FAIL exits non-zero.
"""
import itertools
import math

bad = 0


def corners(f, **k):
    v = [f(**dict(zip(k, c))) for c in itertools.product(*k.values())]
    return min(v), max(v)


def tol(x, p):
    return (x * (1 - p), x * (1 + p))


def show(name, lohi, unit, lo=-math.inf, hi=math.inf):
    global bad
    ok = lohi[0] >= lo and lohi[1] <= hi
    bad += not ok
    lim = f"  must be {lo if lo > -math.inf else ''}..{hi if hi < math.inf else ''}" if (lo, hi) != (-math.inf, math.inf) else ""
    print(f"{'ok  ' if ok else 'FAIL'} {name:52} {lohi[0]:8.3f} .. {lohi[1]:8.3f} {unit}{lim}")


R = 0.02  # 1 % part plus temperature drift
print("SUPPLY")
vout = corners(lambda a, b, r: r * (1 + a / b), a=tol(53.6, R), b=tol(10.2, R), r=(0.792, 0.808))
show("5 V output of the converter", vout, "V", 4.75, 5.25)
show("Converter starts at input", corners(lambda a, b, v, i: v + a * 1e3 * (v / (b * 1e3) - i), a=tol(620, R), b=tol(150, R), v=(1.1, 1.3), i=(0.58e-6, 1.8e-6)), "V", hi=8.0)
show("Converter stops at input", corners(lambda a, b, v, i, h: max(3.78, v + a * 1e3 * (v / (b * 1e3) - i - h)), a=tol(620, R), b=tol(150, R), v=(1.1, 1.3), i=(0.58e-6, 1.8e-6), h=(2.2e-6, 4.5e-6)), "V", hi=5.5)
show("EN clamp current at a 45.4 V surge", corners(lambda a: (45.4 - 5.8) / a * 1e3, a=tol(620, R)), "uA", hi=150)
show("Surge at the converter vs its 60 V rating", (45.4, 45.4), "V", hi=60)
show("Schottky D2 reverse: -45.4 V surge with C5 at 16 V", (61.4, 61.4), "V", hi=100)
show("Fuse I2t from charging C5 through R1 at 14.5 V", corners(lambda c, r: c * 14.5**2 / (2 * r), c=tol(470e-6, 0.2), r=tol(10, 0.07)), "A2s")
ovp = corners(lambda a, b, v: v * (1 + a / b), a=tol(49.9, 0.01), b=tol(10, 0.01), v=(0.97, 1.01))
show("eFuse trips at", ovp, "V", 1.09 * 5.0, 6.4)
ovf = corners(lambda a, b, v: v * (1 + a / b), a=tol(49.9, 0.01), b=tol(10, 0.01), v=(0.90, 0.94))
show("eFuse re-enables below", ovf, "V", vout[1])
show("eFuse current limit (datasheet 89/R, +-8 %)", corners(lambda r, k: k / r, r=tol(36, R), k=tol(89, 0.08)), "A", 2.0, 3.5)

print("ISOLATED INPUTS (LTV-217-B: CTR >= 130 % at 5 mA; derated to 40 % for low current, saturation, cold and ageing)")


def led(v, r=3000.0, rs=2200.0, vf=1.25):
    return max(0.0, (v - vf) / r - vf / rs) * 1e3


def gpio(v, ctr=0.40, vf=1.35):
    return min(3.1, led(v, 3000 * 1.02, 2200 * 0.98, vf) * ctr * 9.8)


show("LED current at 11.19 V (lowest measured HIGH)", (led(11.19, vf=1.35), led(11.19, vf=1.0)), "mA", 0.6)
show("Processor pin at 11.19 V", (gpio(11.19),) * 2, "V", 2.475)
on = next(v / 100 for v in range(100, 1200) if gpio(v / 100) >= 2.475)
show("Input guaranteed ON above", (on, on), "V", hi=9.0)
show("Input certainly OFF below (LED carries nothing)", (1.0 * (1 + 3000 / 2200),) * 2, "V", 1.0)
show("Each 1.5k at 28 V", (((28 - 1.1) / 3000) ** 2 * 1500,) * 2, "W", hi=0.25)
show("LED current at 60 V transient", (led(60),) * 2, "mA", hi=50)

show("Oil switch wetting current", corners(lambda v, r: (v - 1.3) / 3.06e3 * 1e3 + v / r, v=(11.5, 14.5), r=tol(1.0, R)), "mA", 10)
show("R506 power at 14.5 V, and at 28 V", (14.5**2 / 1000, 28**2 / 1000), "W", hi=1.0)

print("J1850")


def rx(vcc, r26, r27, r28, r29, r32, r33, off, high):
    ref = vcc * r33 / (r32 + r33) + off
    k = r27 / (r26 + r27)
    rin = r26 * r27 / (r26 + r27) + r28
    vo = vcc if high else 0.2
    return (ref * (rin + r29) - vo * rin) / r29 / k


rs = dict(vcc=(3.2, 3.4), r26=tol(10, R), r27=tol(3.3, R), r28=tol(4.7, R), r29=tol(180, R), r32=tol(10, R), r33=tol(4.22, R), off=(-0.009, 0.009))
show("Receiver sees 1 above", corners(rx, high=(False,), **rs), "V", hi=6.25)
show("Receiver sees 0 below", corners(rx, high=(True,), **rs), "V", 2.0)
show("  nominal 1 above", (rx(3.3, 10, 3.3, 4.7, 180, 10, 4.22, 0, False),) * 2, "V", 3.5, 4.25)
show("  nominal 0 below", (rx(3.3, 10, 3.3, 4.7, 180, 10, 4.22, 0, True),) * 2, "V", 3.5, 4.25)
show("Driven bus level (D6 6.46-7.18 V + D9 - D7)", corners(lambda z, vf, d: z + vf - d, z=(6.46, 7.25), vf=(0.7, 1.0), d=(0.25, 0.45)), "V", 6.25, 8.0)
show("Clamp D5 current, bus shorted to 28 V", corners(lambda a, b: (28 - 3.9) / a - 3.9 / b, a=tol(10, R), b=tol(3.3, R)), "mA", hi=5)
show("Q2 base drive against R25 current, needed gain at 14.5 V", (((14.5 - 0.45 - 0.3 - 7.12) / 150) / ((14.5 - 0.45 - 0.7) / 10.2e3 - 0.7 / 9.8e3),) * 2, "x", hi=50)
show("R25 current at a 9.5 V supply", (((9.5 - 0.45 - 0.3 - 7.18 - 0.9) / 150e-3,) * 2), "mA", 2.0)
show("R25 power, bus shorted to ground, TX on", ((14.5 - 0.3) ** 2 / 150,) * 2, "W", hi=2.0)
show("TX cut-off time (longest legal pulse is 0.2 ms)", corners(lambda r, c, k: r * c * k * 1e3, r=tol(10e3, R), c=tol(100e-9, 0.15), k=(1, 1.1)), "ms", 0.5, 1.5)

print("ANALOG")
# The powered sender's own impedance is unmeasured, so only the upper bound is
# claimed: zero impedance. Real readings are lower and need calibration.
show("Fuel pin upper bound at full, 1.016 V", corners(lambda a, b: 1.016 * b / (a + b), a=tol(100, R), b=tol(100, R)), "V")
show("Fuel pin upper bound at extrapolated empty, 3.91 V", corners(lambda a, b: 3.91 * b / (a + b), a=tol(100, R), b=tol(100, R)), "V", hi=3.1)
show("Fuel filter corner", corners(lambda c: 1 / (2 * math.pi * 50e3 * c), c=tol(330e-9, 0.15)), "Hz", 5, 20)
show("Battery pin at 16 V", corners(lambda a, b: 16 * b / (a + b), a=tol(100, R), b=tol(12, R)), "V", hi=3.1)
show("Battery pin at 24 V jump start", corners(lambda a, b: 24 * b / (a + b), a=tol(100, R), b=tol(12, R)), "V", hi=3.1)
raise SystemExit(bool(bad))
