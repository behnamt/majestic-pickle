# Experiment 05: First sound

**Goal:** the pickle makes noise. Wire the amp and speaker, play a chime and a tone, and find how loud it can go before the power gives up.
**Parts:** the soldered S3-Zero in rows 1–9, [battery power](../docs/power.md) already set up, one MAX98357A amp, one speaker, 5 jumper wires, a 100 µF capacitor.

## Read this before wiring
On your Elegoo module the rail stripes on the **left side lie**:

| Left rail | Stripe | What it really is |
|---|---|---|
| **Inner** | blue | **+5 V** |
| **Outer** | red | **GND** |

The amp can be destroyed by power the wrong way round. Mark the inner left rail with tape marked **+** if you haven't already.

## Wiring
Switch the module **off** and unplug USB first.

![Experiment 05 breadboard layout: S3-Zero at rows 1 to 9, amp at rows 15 to 21, capacitor and power on the lower rails, speaker above](wiring.png)

The drawing has row 1 on the left, so the left rails are at the bottom (blue = inner = +5 V, red = outer = GND). It is drawn on a half-size board with stand-ins: two blocks for the S3-Zero, and the power module right after row 23 instead of at row 63. Leave the module's right jumper **OFF**, whatever the picture shows. To redraw it, pass [wiring.json](wiring.json) to fritzing-render.

1. Push the amp's 7 pins into column **h**, rows **15 to 21**. Its pins now each have their own row, with holes free in f, g, i and j.
2. Go by the names printed on the amp, not by position:

```mermaid
flowchart LR
  g4["S3-Zero GPIO4"] --- bclk["BCLK"]
  g5["S3-Zero GPIO5"] --- lrc["LRC"]
  g6["S3-Zero GPIO6"] --- din["DIN"]
  rail5["Left INNER rail (blue stripe): +5 V"] --- vin["VIN"]
  railg["Left OUTER rail (red stripe): GND"] --- gnd["GND"]
  bclk & lrc & din & vin & gnd --- amp["MAX98357A"]
  amp --- spk["Speaker on + and −"]
```

| Amp pin | Wire to | S3-Zero row |
|---|---|---|
| BCLK | GPIO4 | a7 (or b7) |
| LRC | GPIO5 | a8 (or b8) |
| DIN | GPIO6 | a9 (or b9) |
| VIN | Left **inner** rail (+5 V) | |
| GND | Left **outer** rail (GND) | |
| GAIN | Nothing | |
| SD | Nothing | |

3. **Capacitor:** 100 µF between the amp's VIN row and GND row. The **striped leg goes to GND**. If the legs don't reach, put it across the two left rails next to the amp: striped leg in the outer one.
4. **Speaker:** into the amp's **+** and **−** output. The speaker ends in a small JST plug that won't fit: cut it off and strip the two wires, or use a matching socket. If your amp's green screw terminal is loose in the bag, it needs soldering on first.

### Check before you power up
- Switch the module on, nothing playing. Red probe on the amp's **VIN** row, black on its **GND** row: **+4.8 to 5.2 V**. A minus sign means switch off at once and swap the two power wires.
- Neither the amp nor the capacitor should get warm.

## Upload and listen
1. Plug in USB, keep the module **on** (the amp runs from the battery).
2. Open `05-first-sound.ino` and upload with the [usual settings](../README.md#toolchain).
3. You should hear a rising four-note chime. It starts quiet, at 10 %.

`Button.h` is the one from Experiment 02, copied unchanged.

| Do this | You get |
|---|---|
| Tap BOOT | Chime, then a 1 s tone |
| Hold BOOT, then let go | Next volume step: 5, 10, 20, 40, 70, 100 %, then round again |
| Serial `c` / `t` | Chime / 2 s tone |
| Serial `1` to `6` | Pick a volume step |
| Serial `f` | 5 s at full volume (loud!) |

The LED is green when idle, blue while playing, and **red** if the last restart was a power dip (brownout).

## Things to try
Change one thing at a time, with the module off while you rewire.

| Try | What to listen for |
|---|---|
| Volume steps, one by one | The loudest that is still comfortable and clean |
| `f` at the desk, then on battery alone (hold BOOT up to 100 %, then tap) | Does the sound break up, the board restart or the module's LED dim? |
| GAIN to GND (12 dB), then to VIN (6 dB) | Louder and quieter than the open pin (9 dB) |
| VIN to the right inner rail (3.3 V from the S3-Zero), at low volume only | Quieter. Does it distort sooner? |
| Take the capacitor out | Any new crackle or restarts on loud notes? |

## If something goes wrong
| What you see | What to do |
|---|---|
| No sound, LED goes blue then green | Is the module on? Check VIN voltage, then BCLK, LRC and DIN against the table, then the speaker wires |
| A buzz or noise instead of a tone | Usually BCLK and LRC swapped, or a loose wire |
| Very quiet | Volume is only at 10 %: hold BOOT. Check VIN is on 5 V and GAIN is open |
| The amp is hot | Switch off. VIN and GND are swapped, or the speaker wires touch each other |
| The board restarts on loud notes | The 700 mA module or the pack is at its limit: recharge, or stay a volume step lower |

## Results (fill in)
- [x] Chime and tone clean, no clicks between notes?
- [x] Loudest comfortable volume step:
- [x] Full volume at the desk: any restart or distortion? no sound without battery
- [x] Full volume on battery: any restart or distortion?no distortion
- [x] GAIN setting you preferred:4
- [-] 3.3 V vs 5 V on VIN: just 5v
- [x] With and without the capacitor: no sound without capacitor

## Next
Experiment 06: voice clips played from flash. Same wiring.
