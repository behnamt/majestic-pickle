# Experiment 04: Soldering day

**Goal:** solder header pins onto one S3-Zero and the mics, with good joints and no shorts, then prove every pin with a test sketch.
**Parts:** one S3-Zero, the kit's 40-pin header strip, one or two INMP441 mics with their pins, the soldering iron, solder, the breadboard and one jumper wire.
**Helpful:** flux, solder wick, a magnifier or phone camera, and a multimeter.

## The day at a glance
```mermaid
flowchart TD
  prep["Prepare the iron, snap two 9-pin strips"] --> place["Strips into the breadboard, S3-Zero on top"]
  place --> tack["Tack one pin at each corner, check it sits flat"]
  tack --> rest["Solder the other 14 pins"]
  rest --> look{"Shiny cones, nothing joining neighbours?"}
  look -- no --> fix["Fix the joint: see the chart below"] --> look
  look -- yes --> bridge["Upload the sketch: bridge test runs"]
  bridge --> shorts{"Any PROBLEM lines?"}
  shorts -- yes --> fix
  shorts -- no --> touch["Touch test: GND wire to every GPIO row, then 3V3"]
  touch --> answered{"Every pin answered?"}
  answered -- no --> reheat["Reheat that pin's joint"] --> touch
  answered -- yes --> mics["Mic headers: two strips of 3"]
  mics --> second["Optional: a second S3-Zero"]
```

## Where everything sits
![Breadboard map: the S3-Zero straddles the centre channel in columns c and g, rows 1 to 9, with every pin labelled with its planned use](../docs/breadboard-s3-zero.svg)

The pin rows are 0.6 in apart, so the board straddles the centre channel with its pins in **columns c and g**. That leaves holes a–b and h–j free in every pin's row. The labels show what each pin will be used for in later experiments ([pin-map.md](../docs/pin-map.md)).

## 1. Prepare
- Set the iron to about 330 °C for leaded solder, or 360 °C for lead-free. Wipe the tip on the wet sponge or brass wool, then coat it with a little fresh solder.
- Snap two 9-pin strips off the 40-pin strip with pliers; it breaks cleanly between pins. The strip is enough for two S3-Zeros but not for the mics as well. The mics usually come with their own pins.
- Work with a window open or a fan on, and don't breathe the flux smoke. Wash your hands afterwards if the solder contains lead.

## 2. Solder the S3-Zero
1. Push the strips, long ends down, into **columns c and g, rows 1 to 9**.
2. Lay the S3-Zero on top with its components facing up and USB-C toward row 1. Each pin sits in a half-hole on the board's edge.
3. Tack one pin at each corner, then check the board lies flat. If it doesn't, reheat that corner and press the board down gently, away from the hot pin.
4. Solder the rest. For each joint, hold the tip against the pad and the pin together for about 1 s. Feed solder into the joint, not onto the tip, for about 1 s. Take the solder away, then the iron.
5. The GND and 5V pads connect to large copper areas, so they need a few seconds longer.
6. Don't stay on one joint for more than about 5 s, because the breadboard plastic softens and pads can lift. Move on and come back to it.
7. Keep the iron away from the USB-C socket, the two buttons and the LED.

## 3. Look before powering
Zoom in with a phone camera or use a magnifier. Check every joint and every gap between neighbouring pins.

```mermaid
flowchart LR
  j{"What does the joint look like?"}
  j -->|"shiny cone, pad covered"| good["Good: move on"]
  j -->|"ball on the pin, pad bare"| ball["Pad wasn't hot: heat pad and pin together, add a little solder"]
  j -->|"dull, grainy or cracked"| cold["Cold joint: add flux, reheat until it flows"]
  j -->|"blob joining two pins"| bridged["Bridge: drag the clean tip between the pins, or use flux and wick"]
  j -->|"hole not filled"| thin["Too little: add solder"]
```

If you have a multimeter, set it to continuity and check 5V to GND, 3V3 to GND and 5V to 3V3. A short chirp is just capacitors charging. A steady beep means a short, so fix it before plugging in.

## 4. Test with the sketch
1. Leave the board in the breadboard with **nothing else plugged in**.
2. Upload `04-soldering-day.ino` and open Serial Monitor at 115200.
3. The **bridge test** runs at once. It either prints `No shorts found.` or a `PROBLEM` line naming the pins that are bridged, or shorted to GND or power.
4. Start the **touch test** by pushing one end of the jumper wire into hole **b2**, which is the GND row. Push the other end into each GPIO row in turn: holes a–b for the left row, h–j for the right. Each pin answers `GPIOx ok` and the LED flashes green. The log lists the pins still to touch.
5. When all 15 have answered, move the fixed end from b2 to **b3** (the 3V3 row) and touch any GPIO row.
6. After a fix, press BOOT to run both tests again.

**Never put the wire in row 1 (5V).** With the GND end in b2, that would short USB power. The 5V joint gets its test in Experiment 05, when it powers the amp.

The touch test proves each joint conducts, because the pin's small test current flows through every joint along the way:
```mermaid
flowchart LR
  pin["Chip pin, pulled up to 3.3 V"] --> gj["GPIO joint"] --> row["Breadboard row"] --> wire["Jumper wire"] --> grow["GND row"] --> gndj["GND joint"] --> gnd["Chip GND"]
```

| LED | Meaning |
|---|---|
| Red | The bridge test found a problem |
| Blue | Touch test, part 1: GPIO rows |
| Green flash | A pin answered |
| Yellow | Touch test, part 2: 3V3 |
| Green | All done |

## 5. Mics (INMP441)
- The mic boards have 6 pins in two rows of 3. Check the labels: SCK, WS, L/R on one side and SD, VDD, GND on the other.
- The mic hears through a small hole in its board. Put the pins in from the side with the mic chip, so the hole faces up, away from the breadboard.
- Use the same breadboard trick: push two 3-pin strips into the breadboard at the spacing of the mic's rows, lay the mic on top and solder.
- Look closely at VDD and GND, because they sit next to each other. Experiment 07 is the mic's real test.
- Solder one or two mics now. The third can wait until it's needed.

## 6. A second S3-Zero (optional)
Only do this after the first board passes. Keep the third board bare for the final build, where wires are soldered on directly.

## Results (fill in)
- [ ] Bridge test clean?
- [ ] Touch test: all 15 GPIOs and 3V3 answered?
- [ ] Joints you had to redo:
- [ ] Mics soldered:
- [ ] Second S3-Zero soldered?

## Next
Experiment 05: first sound, with the amp and speaker.
