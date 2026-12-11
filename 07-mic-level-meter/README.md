# Experiment 07: Mic level meter

**Goal:** the pickle hears. Wire the INMP441 mic, watch a live loudness bar, find the right gain, and listen to a recording on the Mac.
**Parts:** the setup from [Experiment 06](../06-clips-from-flash/), one INMP441 with its pins soldered ([Experiment 04, step 9](../04-soldering-day/README.md)), 5 jumper wires.

## Read this before wiring
- The mic takes **3.3 V only**. 5 V destroys it. Power it from the **right** rails, never the left.
- The module's **right jumper stays OFF**. The right + rail gets its 3.3 V from the S3-Zero (the b3 wire from [power.md](../docs/power.md)).

## Wiring
Switch the module **off** and unplug USB first. The amp can stay wired.

![Experiment 07 breadboard layout: S3-Zero at rows 1 to 9, round INMP441 mic across the centre channel at rows 12 to 14, wired to GPIO7, 8 and 9 and the right rails](wiring.png)

Row 1 is on the left, so the **right** rails are at the top (red = inner = 3V3, blue = outer = GND). The amp, speaker and capacitor from [Experiment 05](../05-first-sound/) are left out of the picture: they stay where they are, from row 15 up. The S3-Zero is drawn as two blocks of pins. The mic is a stand-in drawing: yours may have its pins in another order, so go by the printed names. Leave the module's right jumper **OFF**, whatever the picture shows. To redraw it, pass [wiring.json](wiring.json) to fritzing-render (the mic part is in [parts/](parts/)).

1. Put the mic **sound hole up**, across the centre channel around rows **12 to 14**. Check that all **six pins are in six different groups**: two pins in the same row on the same side of the channel are joined.
2. Go by the names printed on the mic. Use any free hole in that pin's row, on the same side of the channel as the pin.

```mermaid
flowchart LR
  r33["Right INNER rail (red stripe): 3V3"] --- vdd["VDD"]
  rg["Right OUTER rail (blue stripe): GND"] --- gnd["GND"]
  rg --- lr["L/R"]
  g7["S3-Zero GPIO7"] --- sck["SCK"]
  g8["S3-Zero GPIO8"] --- ws["WS"]
  g9["S3-Zero GPIO9"] --- sd["SD"]
  vdd & gnd & lr & sck & ws & sd --- mic["INMP441"]
```

| Mic pin | Wire to | S3-Zero row |
|---|---|---|
| VDD | Right + rail (3V3) | |
| GND | Right − rail (GND) | |
| L/R | Right − rail (GND) | |
| SCK | GPIO7 | h9 (or i9, j9) |
| WS | GPIO8 | h8 (or i8, j8) |
| SD | GPIO9 | h7 (or i7, j7) |

### Check before the mic gets power
With the mic's wires in place but **VDD's wire still loose at the mic end**, plug in USB and put the meter on that loose end (red) and the right − rail (black): **3.2 to 3.4 V**. About 5 V means stop: it is on the wrong rail. Unplug USB, then plug the wire into VDD's row.

## Upload and watch
1. Plug in USB. The module can be off: the mic runs from the S3-Zero.
2. Open `07-mic-level-meter.ino`, upload with the [usual settings](../README.md#toolchain) (PSRAM **Enabled**), and open the Serial Monitor at 115200.
3. About ten lines a second show the loudness in dB below full scale: 0 is the loudest possible, quiet rooms are far below. Speak, clap, and watch the bar and the LED (green to red).

| Type | You get |
|---|---|
| `g1` to `g5` | Gain 0, 6, 12, 18, 24 dB. Starts at `g3` |
| `h` | High-pass filter (removes rumble and offset) on or off |
| `n` | Noise floor, with and without the filter |
| `m` | Meter on or off |

`offset` is the mic's DC offset before the filter. `CLIPPED` means the gain is too high for that sound.

## Listen to it
Close the Serial Monitor, then:
```bash
cd 07-mic-level-meter
```
```bash
python3 record.py --play
```
It records 3 seconds (LED blue) and saves a WAV in `recordings/`, which is not committed to git. The gain and filter settings are the ones in use on the board, until it restarts.

## If something goes wrong
| What you see | What to do |
|---|---|
| `ALL ZEROS` | Check SD to GPIO9, VDD at 3.3 V, and L/R on GND (on 3V3 it answers on the other channel) |
| The bar never moves, or sits at the top | SCK and WS swapped, or a loose wire |
| Level jumps when you touch the wires | A loose pin or a poor solder joint on the mic |
| `record.py` says it cannot open the port | Close the Serial Monitor |

## Results (fill in)
- [ ] Silence, talking and clapping clearly different?
- [ ] Noise floor with and without the filter (`n`):
- [ ] Offset value:
- [x] Best gain for talking at arm's length: g5
- [ ] Clipping when talking close or clapping?
- [x] Recording sounds clear, no crackle?
- [ ] Best distance from the mic:

## Next
Experiment 08: record and play back, with a push-to-talk button.
