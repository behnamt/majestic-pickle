# Experiment 08: Record and play back

**Goal:** push-to-talk. Hold a button and speak, let go and hear yourself, with mic and amp both running.
**Parts:** the setup from [Experiment 07](../07-mic-level-meter/) (mic and amp both wired), one push button from the Elegoo kit, 2 jumper wires.

## Wiring
Switch the module **off** and unplug USB first. Mic and amp stay as they are; only the button is new.

![Experiment 08 breadboard layout: the S3-Zero, mic, amp and speaker as before, and a push button across the centre channel at rows 25 and 27 wired to GPIO1 and ground](wiring.png)

1. Push the button across the centre channel with its legs in rows **25 and 27**.
2. A button's legs are joined in pairs, so use two **diagonally opposite** corners. That is right however the button is turned.

| From | To |
|---|---|
| GPIO1 (hole a4 or b4) | The button's row **25**, on the left side of the channel |
| The button's row **27**, on the right side of the channel | Right outer rail (blue stripe): GND |

No resistor: the sketch uses the pin's own pull-up. The button must never touch the 5 V rail.

The drawing has row 1 on the left, as in Experiment 07, and its power module is drawn hanging past the end of a half-size board to make room. To redraw it, pass [wiring.json](wiring.json) to fritzing-render.

## Upload and try
1. Switch the module **on** (the amp runs from the battery) and plug in USB.
2. Open `08-record-playback.ino`, upload with the [usual settings](../README.md#toolchain) (PSRAM **Enabled**), and open the Serial Monitor at 115200.
3. **Hold** the button, say something, let go.

| Do this | You get |
|---|---|
| Hold the button | Records, up to 10 s (LED red) |
| Let go | Plays it back (LED blue) |
| Tap the button | Plays the last recording again |
| Press during playback | Stops it and starts a new recording |
| Tap BOOT | Next volume step, and plays the recording |
| Serial `v1` to `v6` | Volume |
| Serial `g1` to `g5` | Mic gain. Starts at `g5` |
| Serial `r` | Pre-roll on or off: the 0.2 s kept from before the press |
| Serial `b` | Playback boost on or off: turns quiet recordings up, 8x at most |
| Serial `h` | High-pass filter on or off |
| Serial `e` | Echo test: plays a tone and measures what the mic hears of it |

## If something goes wrong
| What you see | What to do |
|---|---|
| "The button reads as pressed", or it records by itself | Both wires are on the same leg pair or GPIO1 is on GND: use diagonal corners |
| Nothing happens when you press | Check GPIO1's row (4) and the GND wire. Is the button pushed fully in? |
| Records, but no sound | Module on? Try `v5`. Then see [Experiment 05](../05-first-sound/README.md#if-something-goes-wrong) |
| `CLIPPED` | Talk from further away, or `g4` |
| Blinks red with a PSRAM message | Set PSRAM to Enabled and upload again |

## Results (fill in)
- [ ] Can you hear yourself clearly?
- [ ] First word complete with pre-roll on? And with it off (`r`)?
- [ ] Echo test, quiet and during the tone (`e`):
- [ ] Same with the mic moved further from the speaker:
- [ ] Any restart, crackle or whistle?
- [ ] Gain and volume you preferred:

## Next
Experiment 09: send your voice to Gemini and read its answer.
