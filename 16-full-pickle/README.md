# Experiment 16: The full pickle on the breadboard

**Goal:** everything at once, running from its own battery. Power switch on, it wakes with a sound, and you can talk to it, interrupt it, switch personalities, set it up from a phone, and it watches its battery.
**Parts:** the breadboard from [Experiment 08](../08-record-playback/) (S3-Zero, mic, amp, speaker, button), plus the LiPo (one cell, 3.7 V), the TP4056 USB-C charger board, a slide switch, two 100 kΩ resistors and a few jumper wires. Optional: a 100 nF capacitor.

## Wiring
**Battery off and USB out before you change anything.** The Elegoo power module and the 1N4007 diode come out: the LiPo takes their place.

![The full pickle, left to right along the breadboard: the S3-Zero in rows 1-9, the mic, the amp with the speaker above it, the power switch in rows 23-25, the button in rows 27-29, and the battery divider in rows 26-30. The TP4056 and LiPo sit off the board on the right](../docs/img/full-breadboard.png)

Left to right along the board: **S3-Zero, mic, amp, power switch, button**. The S3-Zero, mic and amp stay where they were in Experiment 08. The button moves two rows to the right, to make room for the switch. "Left" means the side with the S3-Zero's 5V/GND/3V3 pins (the bottom of the drawing, holes a-e). "Right" is the other side (f-j).

| Part | Rows | Side |
|---|---|---|
| S3-Zero | 1-9 | Both sides, as before |
| INMP441 mic | 12-14 | Across the channel, as before |
| MAX98357A amp | 15-21 | Right side, as before. The speaker is on its screw terminal |
| Power switch | 23, 24, 25 | Its three legs in e23, e24, e25. Middle leg in row 24 |
| Button | 27 and 29 | Across the channel. Legs in rows 27 and 29 on both sides |
| 100 kΩ R1 | 30 | Standing across the channel, from d30 to f30 |
| 100 kΩ R2 | 26 to 30 | Left side, b26 to b30 |

| Rail | Carries |
|---|---|
| Left + (the one you taped as + in [power.md](../docs/power.md)) | **VSYS**: the battery through the switch, 3.0-4.2 V |
| Left − | GND |
| Right − | GND (mic L/R and the button) |
| Right + | Not used any more: the mic gets 3V3 straight from the S3-Zero |

### Power
1. LiPo red to the TP4056's **B+**, black to **B−**. Use its JST plug or the pads, and mind the polarity: check it with the meter.
2. The slide switch goes in **e23, e24, e25**.
3. TP4056 **OUT+** to **a24**, the switch's middle leg.
4. **a25** (an outer leg) to the left + rail: this is VSYS. Row 23 (the other outer leg) stays empty.
5. TP4056 **OUT−** to the left − rail (GND).
6. **a1** (the S3-Zero's 5V row) straight to the left + rail with a plain wire, where the diode was. The diode would cost 0.8 V, which a LiPo can't spare.
7. GND wire from a2 to the left − rail stays. **Bridge the two − rails** with a wire around the row-1 end (the power module used to do this).

### Mic power (moved)
8. The old wires from b3 to the right + rail and from the mic's VDD and GND to the right rails come out. They would cross the switch.
9. **a3** (3V3) to the row of the mic's **VDD**, and **b2** (GND) to the row of the mic's **GND**. **Go by the names printed on your mic, not by the row numbers in the drawing.** The drawing's mic is a stand-in with VDD in row 13 and GND in row 14 (so a13 and b14), and yours may have its pins in another order. Check both with the meter before power goes on.
10. The mic's L/R stays wired to the right − rail.

### Button (moved two rows right)
11. Put the button across the channel with its legs in rows **27 and 29**. Use diagonal corners, as in Experiment 08.
12. GPIO1 (hole a4) to **a27**. **j29** to the right − rail (GND).

### Battery divider
13. R1 stands across the centre channel in row 30, from **d30** to **f30**.
14. **h30** to the left + rail (VSYS). In the drawing this wire runs around the right end of the board.
15. R2 lies on the left side from **b26** to **b30**. **a26** goes to the left − rail.
16. **a30** to **GPIO2** (hole a5). Row 30 on the left side is the divider's middle.
17. Optional: a 100 nF capacitor from row 30 (left side) to GND steadies the reading. It is not in the drawing.

### Unchanged
Amp: VIN on the left + rail, GND on the left − rail, BCLK GPIO4, LRC GPIO5, DIN GPIO6, GAIN and SD open, 100 µF across the rails. Mic: SCK GPIO7, WS GPIO8, SD GPIO9. All as in Experiment 08.

> **Switch the battery OFF before you plug USB into the S3-Zero.** Its 5V pin is wired straight to the USB socket, and a1 now goes straight to VSYS: with the switch on, your computer's 5 V would push into the TP4056's output and the LiPo. With the switch off, USB powers everything (amp included) and the battery is out of the circuit. To charge, use the TP4056's own USB-C port, switch off or on.

### First power-up, check with the meter
Before the S3-Zero sees the battery, measure:
- TP4056 B+ to B−: the LiPo, 3.0-4.2 V.
- Switch on: left + rail to left − rail, the same. Switch off: 0 V.
- GPIO2's row (a5) to GND, switch on: half the battery (1.5-2.1 V).
- The mic's VDD pin to the mic's GND pin: 0 V until the S3-Zero runs, then 3.3 V. Never more.

The drawing is made by fritzing-render from [full-breadboard.json](../docs/img/full-breadboard.json): edit that and render it again.

## Put the clips on the board (once)
The wake sound and the low-battery warning are Experiment 06's clips. Run `python3 make_clips.py` in [06-clips-from-flash](../06-clips-from-flash/) first if its `data/` folder is empty. Then, with USB in (battery off) and the Serial Monitor closed:
```bash
cd 16-full-pickle
```
```bash
python3 upload_data.py
```
It puts `wake.wav`, `low-battery.wav` and Experiment 12's `personalities.json` in the file area of the Minimal SPIFFS scheme. **It replaces personalities you saved from the settings page.** Without the clips the sketch plays short chimes instead.

## Upload and try
1. Battery switch **off**, USB into the S3-Zero.
2. Upload `16-full-pickle.ino` with the [usual settings](../README.md#toolchain) (PSRAM **Enabled**) and **Partition Scheme: Minimal SPIFFS**, as in Experiment 13. With `arduino-cli`:
   ```bash
   arduino-cli compile --upload --fqbn esp32:esp32:waveshare_esp32_s3_zero:PSRAM=enabled,PartitionScheme=min_spiffs 16-full-pickle
   ```
   Same settings as 13, so the saved Wi-Fi, key, model and volume carry over. A board that has never been set up starts the setup network, as in [Experiment 13](../13-settings-page/README.md#upload-and-set-up).
3. Serial Monitor at 115200, **Newline**. It prints the battery (on USB: `USB power`), plays the wake sound and connects.
4. Unplug USB, switch the battery **on**. It wakes on its own: sound, then dim green once Gemini is ready.

| Do this | You get |
|---|---|
| Hold the button and talk, let go | The answer (LED red while you talk, yellow blink while it thinks, blue while it talks) |
| Hold the button **while powering on**, let go after **5 s** (LED turns solid blue) | New Wi-Fi setup, see below |
| Hold the button **while powering on**, let go after **15 s** (LED turns red) | Factory reset, see below |
| Tap while it talks or thinks | It stops |
| Tap while it is quiet | Next volume: low (20 %), medium (40 %), high (90 %), low... Half a second later you hear one, two or three notes at the new volume, with a white flash. It is saved. On a low battery, high stays held at 40 % |
| Double-tap | Next personality, which says hello |
| Tap BOOT | Next volume step, out of all seven |
| `mysticpickle.local` | The settings page, now with a **Battery** row |
| Serial `/bat` | Battery now. `/bat 3870` calibrates it to what your meter reads at the battery, in mV |
| Serial `/help` | The rest, as in Experiment 13 |

## Hold the button while powering on
Press the button and switch on, or switch on and press within 3 s, while the LED is teal (with the Serial Monitor open: within 1 s). Keep holding. **The LED tells you when to let go:**

| LED | Held for | Let go now and you get |
|---|---|---|
| Blinking blue | Under 5 s | A normal start. The press is ignored, it is not a question |
| Solid blue | 5-15 s | **Wi-Fi setup:** three notes, then a slow blue blink. Join `MysticPickle-setup` on your phone. The API key, personalities and volume stay, and so does the old Wi-Fi until you save a new one: to back out, switch off and on |
| Red | 15-30 s | **Factory reset**, the same as `/factory`: erases Wi-Fi, key, volume, battery calibration and personalities, then restarts in Wi-Fi setup |
| Off | 30 s | Nothing. It takes the button for stuck and starts normally. Also the way out if you went too far |

It works the same when a press wakes it from deep sleep. With a battery too empty to start, it goes back to sleep instead.

## Debugging
The sketch prints a line with a time in ms (`[   12345]`) for everything that happens: button, mic level, what goes to Gemini (`->`), what comes back (`<-`), playback, Wi-Fi and every LED change. Set `PICKLE_DEBUG` to 0 at the top of the sketch to silence them. The Wi-Fi password, API key and session handle are never printed.

| Type | You get |
|---|---|
| `/mic` | 5 s of mic level without Gemini, then bytes read against bytes expected, read errors, the clocks, raw words, and what is wrong, if anything |
| `/tone` | A test tone, for the amp and speaker alone |
| `hello` (any text) | A question without the mic. If this is answered out loud, Wi-Fi, Gemini and the amp all work |
| `/bat raw` | 5 s of raw readings from the battery pin. With USB in and the battery off, a good divider shows about 2500 mV at the pin and `USB power` |
| `/state` | Connection, what was sent and received, the last message |

| LED | Meaning |
|---|---|
| Teal | Starting up |
| Slow blue blink | Wi-Fi setup: join `MysticPickle-setup` on your phone |
| Steady yellow | Connecting to Wi-Fi or Gemini |
| Red | Button held, listening. It does **not** prove the mic hears you: look at the level bar |
| Blinking yellow | Your turn was sent, waiting for the answer |
| Blue | Talking |
| White flash | Volume changed by a tap |
| Dim green | Ready. With orange flashes: battery low |
| Steady dim amber | Not connected to Gemini. The next press connects |
| Purple | The power dipped and it restarted |

## The battery
Read every 250 ms, averaged over 4 s, printed every 30 s.

| Battery | The pickle |
|---|---|
| Above 4.3 V on the rail | USB power, battery not in use: no warnings |
| Below 3.5 V for 10 s | Plays the low-battery clip, flashes orange, holds the volume at 40 %. Repeats every 10 min. Ends above 3.6 V |
| Below 3.35 V for 10 s | Asks Gemini for a short goodbye (or plays the clip), then deep sleep |
| Deep sleep | A press wakes it. Still below 3.4 V: three red blinks and back to sleep |

The 10 s wait is there because loud words pull the voltage down for a moment. Deep sleep is **not off**: the LED, the mic and the amp still draw a few mA, so switch off to store it. The percentages are a rough LiPo curve; Experiment 14 will measure the real one.

### Amp shutdown (optional)
To switch the amp off when quiet, run a wire from **GPIO13** (row 3 on the j-side, e.g. hole j3) to the amp's **SD** pin and set `#define USE_AMP_SD 1` in `Audio.h`. The amp then turns off after 1.5 s of silence, and stays off in deep sleep. Driven at 3.3 V, SD picks the left channel, which carries the same sound as the right.

## If something goes wrong
| What you see | What to do |
|---|---|
| Yellow blinking, then `ended the turn without an answer` or `no end of answer` | Look at the `whole turn: mic` line. `FLAT` means no signal: type `/mic`. A good level means the problem is on Gemini's side: the `<-` lines show what it said |
| Nothing on battery, LED off | Switch on? Measure the rails (above). TP4056 OUT+ / OUT− swapped? Its protection may have tripped: plug its USB-C in for a moment to reset it |
| `Battery: no reading` | GPIO2 wire or the divider. a5 should read half the battery |
| `Battery` shows `USB power` on battery | The divider's top resistor goes to something other than VSYS |
| Restarts when it talks loudly | Battery low or the volume too high for it. Charge, or turn down |
| Goes to sleep right after waking | The battery is below 3.4 V: charge it |
| Percent looks wrong | `/bat <what the meter reads at the battery>` |
| The power-on hold does nothing | Was the LED blinking blue? If not, the press came too late or the button isn't reaching GPIO1. The Serial Monitor shows `power-on hold:` lines with the time held |
| Anything about Wi-Fi, the page or Gemini | See [Experiment 13](../13-settings-page/README.md#if-something-goes-wrong) |

## Results (fill in)
- [ ] Battery voltage by the meter, and what `/bat` said before calibrating:
- [ ] Wake sound on switch-on? Time from switch-on to dim green:
- [ ] A full conversation on battery: push-to-talk, interrupt, double-tap, all fine?
- [ ] Power-on hold 5 s: Wi-Fi setup opens, key and personalities still there? Out of 5 tries:
- [ ] Power-on hold 15 s: everything erased, back in Wi-Fi setup?
- [ ] Power-on hold of 2 s: normal start, no question sent?
- [ ] Single tap while quiet: 1, 2, 3 notes, each louder? Double-tap leaves the volume alone? Tap while talking only stops it?
- [ ] Settings page shows the battery?
- [ ] Any restart or brown-out at full volume on battery? Highest volume that is safe:
- [ ] Reconnects by itself after you turn the router off and on?
- [ ] Talk time from full to the goodbye:
- [ ] Low-battery warning and goodbye heard? Voltage at each:
- [ ] Current in deep sleep (meter in series with the switch), with and without `USE_AMP_SD`:

## Next
Experiment 14's soft power latch replaces the slide switch, and Experiment 15 puts it all in the pickle.
