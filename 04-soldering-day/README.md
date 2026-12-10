# Experiment 04: Soldering day

**Goal:** solder header pins onto one S3-Zero, and onto the mics, so they plug into the breadboard. Then prove every joint with a test sketch.
**Time:** about an hour for a first-ever board. A second board goes much faster.

## What you need
- One ESP32-S3-Zero, and the 40-pin header strip from the Elegoo kit.
- One or two INMP441 mics, with the pins that came in their bags.
- The soldering iron, with its stand.
- Solder wire, thin (0.6–0.8 mm) with flux inside. The label may say "rosin core".
- A damp sponge or brass wool, for cleaning the tip.
- The breadboard and one jumper wire.
- Pliers, to snap the strip.
- Helpful extras: a flux pen, solder wick (copper braid), a phone camera or magnifier, a multimeter.

## Safety first
- The tip is about 330 °C. Always put the iron back in its stand, never on the table, and hold it by the grip like a pen.
- Solder can spit when it touches the hot tip, so glasses are a good idea.
- Keep air moving: open a window, or use a small fan to blow the smoke away from your face.
- If your solder contains lead, wash your hands afterwards and don't eat while soldering.
- Unplug the iron when you finish. It stays hot for several minutes.

## Words you'll meet
| Word | Meaning |
|---|---|
| Breadboard | Plastic board full of holes that are joined underneath in groups, for building circuits without solder |
| Row, column | Rows are numbered (1, 2, 3…) and columns are lettered (a to j). Both are printed on the breadboard |
| Rail | The long columns along the edges, marked + (red) and − (blue), used for power and ground |
| Header pins | Metal pins held in a plastic strip. Soldered to a small board, they let it plug into the breadboard |
| Pad | The copper spot on a board where a pin gets soldered |
| Half-hole | The S3-Zero's pads are holes cut in half at the board's edge (also called castellated) |
| Joint | One soldered connection between a pin and its pad |
| Tinning | Coating the iron's tip with fresh solder so heat flows into the joint |
| Tack | Soldering a few corner pins first to hold the part in place |
| Flux | A cleaner that helps solder flow. Most solder wire has some inside |
| Solder wick | Copper braid that soaks up extra solder when you press the hot tip on it |
| Bridge | Solder that accidentally joins two pins |
| Cold joint | Solder that didn't fully melt: dull, grainy and unreliable |
| Jumper wire | A wire with a pin on each end, for the breadboard |
| GPIO | A chip pin the program can read or switch on and off |
| Continuity mode | A multimeter setting that beeps when two points are connected |

## The day at a glance
```mermaid
flowchart TD
  learn["Learn how the breadboard connects"] --> snap["Snap two 9-pin strips"]
  snap --> place["Strips into the breadboard, S3-Zero on top"]
  place --> tin["Heat the iron, tin the tip"]
  tin --> tack["Solder one pin at each corner, check it sits flat"]
  tack --> rest["Solder the other 14 pins"]
  rest --> look{"Every joint a shiny cone, nothing joining neighbours?"}
  look -- no --> fix["Fix it: see step 7"] --> look
  look -- yes --> sketch["Upload the sketch: bridge test"]
  sketch --> shorts{"Any PROBLEM lines?"}
  shorts -- yes --> fix
  shorts -- no --> touch["Touch test with one wire"]
  touch --> answered{"Every pin answered?"}
  answered -- no --> reheat["Reheat that pin's joint"] --> touch
  answered -- yes --> mics["Mics: two strips of 3"]
  mics --> second["Optional: a second S3-Zero"]
```

## Step 1: Learn the breadboard
![How a breadboard works: five holes in a row are joined, the channel splits each row, rails run the full length](../docs/img/breadboard-basics.svg)

Everything in this project depends on one idea: **one pin, one row.** Each pin of the S3-Zero goes into its own row, and anything else pushed into that row's free holes is connected to that pin. Turn your breadboard so the printed row 1 is at the top and column a is on the left, matching the drawings.

## Step 2: Snap the header strips
![Header pins: short end up through the board, plastic in the middle, long end into the breadboard; the 40-pin strip snaps into 9, 9, 9, 9 and 4](../docs/img/header-pins.svg)

Snap off **two strips of 9 pins**. Count twice before you bend.

## Step 3: Push the strips into the breadboard
![Two strips in columns c and g, rows 1 to 9](../docs/img/strips-in-breadboard.svg)

- Put the long ends down, one strip in **column c** and one in **column g**, both in **rows 1 to 9**.
- Push until the plastic touches the breadboard. The pin tips are sharp, so press on the plastic with something flat, such as the side of the pliers, rather than your thumb.
- Check that both strips start in row 1.

## Step 4: Put the S3-Zero on top
![Side view: the S3-Zero rests on the plastic spacers; the short pin ends come up through its edge holes and are soldered on top](../docs/img/board-on-strips.svg)

- Put it components up (you'll see the metal-covered chip and the USB-C socket), with **USB-C toward row 1**.
- All 18 short pin ends should come up through the 18 half-holes along the two long edges. If one doesn't, a strip is in the wrong column or row.
- Check the tiny labels next to the pins: **5V** should be in row 1 on the left, and **TX** in row 1 on the right.

## Step 5: Heat the iron and tin the tip
- Set about **330 °C** for leaded solder, or **360 °C** for lead-free. If your iron has no temperature setting, give it 2–3 minutes to heat up.
- Wipe the tip on the damp sponge, then touch solder to it. The solder should melt and coat the tip silver. That coating is tinning.
- If the solder balls up and rolls off, the tip is dirty: wipe it and try again.

## Step 6: Solder the joints
![How to solder one joint in three steps, and what good, ball, cold, bridge and too-little joints look like](../docs/img/solder-joint.svg)

1. **Corners first.** Solder one pin at each of the four corners: rows 1 and 9, on both sides. These tack the board in place.
2. **Check it's flat.** Look from the side. If a corner lifts off the plastic, reheat that pin and press the board down gently with a finger on the far side, away from the iron.
3. **The other 14 pins**, one at a time, following the three steps in the picture.
4. **GND and 5V** (rows 1 and 2 on the left) connect to big copper areas that soak up heat. Hold the tip on them 2–3 seconds longer before adding solder.
5. **Don't cook it.** If a joint takes more than about 5 seconds, stop, let it cool, and come back. Too much heat can lift a pad off the board or melt the breadboard.
6. Keep the iron away from the USB-C socket, the BOOT and RESET buttons and the small LED.

## Step 7: Check every joint
Zoom in with your phone camera or a magnifier. Compare each joint with the bottom row of the picture above, and check every gap between neighbouring pins for a bridge.

If you have a multimeter, set it to continuity and touch the probes to 5V and GND, then 3V3 and GND, then 5V and 3V3. A short chirp is just the board's capacitors charging. A steady beep means a short: find and fix it before plugging in USB.

## Step 8: Test with the sketch
1. Leave the board in the breadboard with **nothing else plugged in**.
2. Upload `04-soldering-day.ino` (board settings as in Experiment 01) and open Serial Monitor at 115200. A successful upload also proves the board survived soldering.
3. The **bridge test** runs at once. You should see `No shorts found.` Otherwise a `PROBLEM` line names the pins that are bridged, or shorted to GND or power.
4. Then do the **touch test** below with one jumper wire.

![The touch test: wire fixed in b2 (GND), free end into each GPIO row; then fixed in b3 (3V3), free end into any GPIO row; never row 1](../docs/img/touch-test.svg)

- **Part 1:** push one end of the wire into hole **b2**, the GND row, and leave it there. Push the free end into each GPIO row in turn: rows 4–9 on the left, using hole a or b, and rows 1–9 on the right, using hole h, i or j. Each time, Serial Monitor prints `GPIOx ok` and the LED flashes green. The log lists the pins still to touch.
- **Part 2:** when all 15 have answered, move the fixed end from b2 to **b3**, the 3V3 row. Touch the free end to any GPIO row.
- **Never put the wire in row 1 (5V).** With the other end on GND, that shorts the USB power. The 5V joint gets its test when the board first runs on the battery ([power.md](../docs/power.md)).
- After fixing anything, press **BOOT** to run both tests again.

Why this proves the joints: each touch sends a tiny current through the pin's joint and through the GND joint.
```mermaid
flowchart LR
  pin["Chip pin, pulled up to 3.3 V"] --> gj["GPIO joint"] --> row["Breadboard row"] --> wire["Jumper wire"] --> grow["GND row"] --> gndj["GND joint"] --> gnd["Chip GND"]
```

| LED | Meaning |
|---|---|
| Red | The bridge test found a problem |
| Blue | Touch test, part 1: touch the GPIO rows |
| Green flash | A pin answered |
| Yellow | Touch test, part 2: touch with 3V3 |
| Green | All done |

The [breadboard map](../docs/pin-map.md#breadboard-map) shows what every pin will be used for later.

## Step 9: The mics
![Mic side view: sound hole on top, mic chip underneath facing the breadboard, pins in from the chip side and soldered on top](../docs/img/mic-headers.svg)

- Use the same trick: push two 3-pin strips into the breadboard at the spacing of the mic's two pin rows, lay the mic on top and solder.
- Get the orientation right: **sound hole up, chip down.**
- Solder one or two mics now. The third can wait. Experiment 07 is the mic's real test.

## Step 10: A second S3-Zero (optional)
Only do this once the first board passes. Keep the third board bare for the final build, where wires are soldered on directly.

## If something goes wrong
| Problem | What to do |
|---|---|
| Solder won't melt, or won't stick to the tip | The tip is not hot yet, or dirty. Wait, wipe, tin again |
| Solder balls up on the pin and won't flow onto the pad | The pad isn't hot. Hold the tip on pad and pin together for a second longer before adding solder |
| Two pins joined by solder | Wipe the tip clean and drag it between the pins. Or lay wick on the bridge, press the tip on top for 2–3 s, then lift both together |
| The board sits crooked | Reheat one corner pin at a time and press the board down gently |
| The breadboard plastic melted a little | Harmless if the holes still grip pins |
| A pad came off the board | Stop and note which pin. A spare pin (GPIO3, 43, 44) doesn't matter; for others, switch to the spare board |
| The sketch reports a short | Look closely at those pins and their neighbours for a bridge, fix it, then press BOOT |
| A pin never answers in the touch test | Check the wire is in the right row, then reheat that joint with a little fresh solder |
| No port appears, or upload fails | Try the BOOT/RESET routine from Experiment 01. If it worked before soldering, look for a bridge near 5V and GND |

## Results (fill in)
- [x] Bridge test clean?
- [x] Touch test: all 15 GPIOs and 3V3 answered?
- [x] Joints you had to redo:none
- [x] Mics soldered:
- [ ] Second S3-Zero soldered?

## Next
Set up [battery power for the breadboard](../docs/power.md), then Experiment 05: first sound, with the amp and speaker.
