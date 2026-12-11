# Experiment 06: Clips from flash

**Goal:** the pickle speaks without Wi-Fi. Store short voice lines in the S3-Zero's flash and play them, and find out how many seconds fit.
**Parts and wiring:** exactly as in [Experiment 05](../05-first-sound/). Nothing to rewire. Leave the 100 µF capacitor in.

## 1. Make the clips (on the Mac)
```bash
cd 06-clips-from-flash
```
```bash
python3 make_clips.py
```
This writes six WAV files (24 kHz, mono, 16-bit) into `data/`, using the Mac's `say` voice "Daniel" and `ffmpeg`. The folder is not committed to git: these are stand-in voices that you can make again at any time.

| File | Says |
|---|---|
| `1-wake.wav` | The four-note chime from Experiment 05 |
| `2-awakens.wav` | "The Pickle awakens." |
| `3-lost.wav` | "I am lost." |
| `4-password.wav` | "That Wi-Fi password tastes wrong." |
| `5-yawn.wav` | "Aaaaah. Ohhhh. So sleepy." |
| `6-low-battery.wav` | "My juice is running low." |

For another voice: `python3 make_clips.py --voice Fred` (`say -v '?'` lists them). To use your own recording, put it in `data/` as a 16-bit mono WAV; the sketch plays them in name order. `make_clips.py` overwrites only the six names above.

## 2. Put the clips on the board
Plug in USB, close the Serial Monitor, then:
```bash
python3 upload_clips.py
```
It packs `data/` into a LittleFS file system and flashes it with the tools that came with the board package. If it cannot connect: hold BOOT, tap RESET, release BOOT, and run it again.

## 3. Upload the sketch and listen
1. Switch the power module **on** (the amp runs from the battery).
2. Open `06-clips-from-flash.ino` and upload with the [usual settings](../README.md#toolchain). Keep the **Partition Scheme** on its default, and **Erase All Flash Before Sketch Upload** on Disabled, or the clips are wiped.
3. You should hear the chime. It starts at 20 %.

| Do this | You get |
|---|---|
| Tap BOOT | The next clip |
| Hold BOOT, then let go | Next volume step |
| Serial `1` to `6` | That clip |
| Serial `a` | All clips in turn |
| Serial `l` | Clip lengths and space left |
| Serial `v1` to `v6` | Volume: 5, 10, 20, 40, 70, 100 % |

## How much audio fits
One second takes 48 KB at 24 kHz, or 32 KB at 16 kHz. These are estimates for a 4 MB board from the partition sizes:

| Partition scheme | App space | File space | 24 kHz | 16 kHz | Updates over Wi-Fi |
|---|---|---|---|---|---|
| Default (used here) | 1.2 MB | 1408 KB | about 29 s | about 44 s | Yes |
| Huge APP | 3 MB | 896 KB | about 18 s | about 27 s | No |
| Minimal SPIFFS | 1.9 MB | 128 KB | about 2 s | about 3 s | Yes |

The six clips take about 9 s (425 KB). This matters later: Experiment 03 alone already fills 86 % of the default app space ([open question 10](../docs/decisions.md)).

## If something goes wrong
| What you see | What to do |
|---|---|
| LED blinks red, "No file system" or "No .wav files" | Run `python3 upload_clips.py`, then press RESET |
| `upload_clips.py` says the port is busy | Close the Serial Monitor |
| No sound, but "Playing ..." is printed | Power module on? Then see the table in [Experiment 05](../05-first-sound/README.md#if-something-goes-wrong) |
| Clicks or gaps inside a clip | Note the "Slowest flash read" line in Serial and write it below |

## Results (fill in)
- [ ] All six clips clean, no clicks at the start or end?
- [ ] Speech easy to understand? At which volume step?
- [ ] Seconds used and room left (`l`):
- [ ] A 16 kHz clip compared with 24 kHz, audibly worse?
- [ ] Clips still play after uploading the sketch again?

To make a 16 kHz copy for the comparison: `ffmpeg -i data/4-password.wav -ar 16000 data/7-password16.wav`, then run `upload_clips.py` again.

## Next
Experiment 07: the microphone.
