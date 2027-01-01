# Rev A order, 2026-12-26

The exact files sent to JLCPCB. **Do not overwrite them:** `fab/` is regenerated
and will drift from what was built.

| File | SHA-256, first 16 digits |
|---|---|
| `gerbers.zip` | `52c54e1be9e49e2b` |
| `bom.csv` | `8fbbde9055c16a44` |
| `cpl.csv` | `fbcb2795463f1156` |

`zeppl-rev-a.kicad_pcb.zip` is the KiCad board these files were exported from.

## What was ordered

| Option | Value |
|---|---|
| Boards / assembled | 5 / 5 |
| Board | FR-4 TG135, 4 layers, 1.6 mm, green, white print, 1 oz outer, 0.5 oz inner |
| Finish / vias | ENIG 1 U" / plugged, smallest hole 0.3 mm |
| Assembly | Standard, both sides; 55 part lines, all matched in JLCPCB's stock |
| Edge rails | added by JLCPCB, two 5 mm strips, cut off before delivery |
| Review holds | production file: yes; parts placement: yes; both with "Do not confirm automatically" |
| Shipping | DHL Express DDP |
| Paid | USD 361.75 including shipping, VAT and customs fees: 351.01 on 2026-12-26, 10.74 on 2027-01-01 |
| The second payment | rail removal 3.31 and "secondary processing" 4.56, plus VAT and the payment fee; the assembly remark itself was free |

Assembly remark, as sent:

> J2 is on the BOTTOM side, long pins pointing away from the board. Trim all
> through-hole leads on the bottom to 2 mm or less, except J2. Please keep
> break-off tabs away from C2, C3, C7, C8. Remove edge rails before delivery.

## Why these choices

- **0.3 mm holes everywhere.** The first version had 0.2 and 0.25 mm holes, which
  added about EUR 35 (drilling, Kelvin test, TG155 material). Only the drill size
  changed: tracks, pads and part positions are identical, DRC still 0 errors.
- **Plugged vias.** Epoxy fill was unavailable for 4 layers that day and copper
  paste cost EUR 313. The vias in the U1 and U2 thermal pads are covered by
  solder mask underneath, so solder cannot run through.
- **Five assembled, not two.** Most of the assembly price is setup; three more
  assembled boards cost about EUR 37. A design fault would be in all five.
- **JLCPCB, not an EU factory.** VAT is due either way. Eurocircuits asked about
  EUR 117 for one bare board of nearly this size and needs wider pads around
  holes than this design has; Aisler was estimated, not quoted, at about EUR 430
  for three assembled.

## Confirm before production

JLCPCB waits for two confirmations. Compare both with `../board.png`:

- [ ] U2: pin 1 at the lower right. U1: pin 1 at the upper left.
- [ ] C5: plus on the left. D2, D3, D4, D7: stripe as on the picture.
- [ ] J2 on the bottom, long pins away from the board. J1 latch to the right.
- [ ] All eight optocouplers the same way round, pin 1 at the upper right.
- [ ] Every hole 0.3 mm or larger, four layers in the right order: parts,
      ground, 3.3 V, bottom.
- [ ] The four 3.2 mm mounting holes and the corner cut-out unchanged.
