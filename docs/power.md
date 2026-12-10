# Battery power for the breadboard

**Goal:** run the breadboard from the two 18650 cells. The Elegoo power module turns their 7.4 V into a steady 5 V on the breadboard's rails: for the amp from Experiment 05, and for the whole pickle when the USB cable is out.
**When:** after [Experiment 04](../04-soldering-day/README.md), with the S3-Zero soldered and sitting in rows 1–9; before [Experiment 05](experiment-plan.md#05-first-sound), where the amp is the first thing on the 5 V rail.
**Time:** about 30 minutes, plus charging.

## What you need
- The two 18650 cells (3.7 V, 2000 mAh) and the two-cell holder.
- The Elegoo breadboard power supply module (the MB V2 type).
- One 1N4007 diode from the Elegoo kit: a small black cylinder with a grey stripe at one end.
- Three jumper wires, plus four short ones if your breadboard's rails are split in the middle (Step 4).
- A multimeter. Every check below uses it; a basic one is fine.
- A charger made for Li-ion cells.
- Only if the holder ends in bare wires: a way to put a round plug on them (Step 2).

## Safety first
These cells hold a lot of energy. A few rules keep that energy where it belongs.
- **Never let the pack's red and black wires touch**, or anything metal bridge them. An 18650 can push more than 10 A into a short: the wires get hot within seconds and the cell can be damaged.
- Do the wiring with the pack unplugged. Keep the plug away from the breadboard and from anything metal until a step says to plug it in.
- Charge only in a Li-ion charger (4.2 V a cell), on a hard surface, and not unattended. Never in a charger for AA or NiMH batteries.
- Stop using a cell that is dented, has torn wrapping, or gets warm while it rests.
- **Nothing here switches off when the battery runs low.** Switch the module off when you stop, and recharge when the pack reads 7.0 V.
- Keep the two cells together as a pair: charge them together, use them together, don't mix them with other cells.

## Words you'll meet
| Word | Meaning |
|---|---|
| 18650 | A common rechargeable lithium-ion (Li-ion) cell, 18 mm across and 65 mm long. 3.7 V nominal: 4.2 V full, about 3.0 V empty |
| Series | Cells joined end to end, so their voltages add: two make 7.4 V |
| Parallel | Cells side by side, + to + and − to −: still 3.7 V, but twice the capacity |
| Power module | The Elegoo MB V2 board that plugs into one end of the breadboard. It takes 6.5–9 V in and puts 5 V or 3.3 V on the rails |
| Regulator | The chip on the module that turns a higher voltage into a steady lower one. The extra voltage becomes heat |
| Jumper (on the module) | A small plastic cap that joins two pins. On the module, one per side picks 5V, OFF or 3.3V |
| Round plug | A barrel plug, 5.5 mm across with a 2.1 mm hole. Centre positive: the inside is +, the outside metal is − |
| Diode | A part that lets current through one way only, from the plain end to the striped end. It costs about 0.8 V |
| DC volts | The multimeter setting for batteries: a V with a straight line. Pick the 20 V range if yours asks |

## How the power flows
```mermaid
flowchart LR
  bat["2 × 18650 in series, 7.0–8.4 V"] -->|"round plug"| mod["Power module, left jumper on 5V"]
  mod --> r5["Left + rail: 5 V"]
  r5 --> amp["Amp VIN, from Experiment 05"]
  r5 -->|"diode, stripe toward the S3-Zero"| s3["S3-Zero 5V pin"]
  usb["USB-C from the computer"] --> s3
  s3 -->|"its own 3.3 V"| r33["Right + rail: 3V3"]
  r33 --> mic["Mic VDD, from Experiment 07"]
  classDef battery fill:#fde8e8,stroke:#d62828
  classDef board fill:#1f3b2d,color:#fff,stroke:#0f2219
  classDef later fill:#efe7f8,stroke:#7b4fb8,stroke-dasharray:4 3
  class bat,mod,r5 battery
  class s3 board
  class amp,mic later
```
Every ground is joined into one: both − rails, the module's GND and the S3-Zero's GND.

**Why a diode?** On the S3-Zero the 5V pin is wired straight to the USB-C socket's power line. A plain wire from the 5 V rail would join the module's 5 V to your computer's USB 5 V, and they would push current into each other. The diode lets current flow only from the rail into the board, never back. With USB plugged in, the board runs from USB (5.0 V beats the 4.2 V that gets through the diode). With USB out, it runs from the battery. You never have to rewire.

**What the module can't do:** it gives about 700 mA in all. Its regulator is the simple kind that burns the extra 2–3 V as heat, so it gets warm in use. That's enough for the S3-Zero and the amp at a sensible volume. At full volume the speaker's peaks may be too much and restart the board: Experiment 05 finds the limit.

## Step 1: Charge and check the cells
1. Charge both cells full in the Li-ion charger.
2. Set the meter to DC volts. Measure each cell, red probe on its + end (the one with the bump), black on its flat − end. A full cell reads 4.1–4.2 V.
3. The two should be within 0.1 V of each other: cells in series must start level. If they aren't, charge both again.
4. A cell below 2.5 V has been run too flat. Don't use it; take it to battery recycling.

## Step 2: The pack, and a plug for it
![The battery pack: two cells in the holder pointing opposite ways, how to measure it, and three ways to get a round plug on the wires](img/battery-pack.svg)

1. Put the cells in the holder, flat end (−) against the spring. Follow the + and − marks moulded into the holder: the two cells point opposite ways.
2. Measure from the red wire to the black wire:
   - **7.0 to 8.4 V:** the holder joins the cells in series. Good.
   - **About 3.7 to 4.2 V:** the holder joins them in parallel. Stop here: the module needs at least 6.5 V. Note what you found and ask before going further.
3. The module takes power through a round socket, so the pack needs a round plug (5.5 × 2.1 mm):
   - **A.** If the holder already ends in one, you're done.
   - **B.** If it ends in bare wires, a screw-terminal plug is the easiest fix: a 5.5 × 2.1 mm male plug with two screws on the back. Red wire under the screw marked +, black under −. Tighten, then tug each wire.
   - **C.** Or solder one on. A 9 V battery clip that ends in a round plug works: cut the clip off, join red to red and black to black, and tape each joint on its own. Take the cells out of the holder before you start.
4. Check the plug once: red probe inside its hole, black on the outside metal. It should read 7.0 to 8.4 V. A minus sign in front means red and black are swapped: fix that before going on.

## Step 3: Set the module's jumpers
Do this with the module in your hand, not yet on the breadboard.
1. Switch it **off**.
2. **Left jumper: 5V.** The left + rail will carry 5 V.
3. **Right jumper: OFF.** That's the middle position on most modules. If yours has no OFF position, pull the jumper off and push it onto a single pin, so it connects nothing and doesn't get lost.

The right + rail is kept for the S3-Zero's own 3.3 V, which powers the mic. If the module fed that rail too, two supplies would fight over it, and 5 V there would destroy the mic.

## Step 4: Put the module on the far end
![Battery power on the breadboard: the power module at the far end with its jumpers, the rails bridged if split, and the S3-Zero wired to the rails with a GND wire, a diode and a 3V3 wire](img/power-setup.svg)

1. Use the end with the highest row numbers (row 63 on a full-size breadboard), so the module doesn't crowd the S3-Zero's USB-C at row 1.
2. Its pins go into the four rails. On this module the **outer pin is − and the inner pin is +**, so the outer (red-striped) rails carry − and the inner (blue-striped) rails carry +. Press it down evenly.
3. It covers the last few rows. Leave those empty.
4. Look along the red and blue lines. On some breadboards they have a gap halfway down: the rails are then split into two halves that aren't joined. If yours has the gap, bridge each of the four rails across it with a short wire, + to + and − to −, so power reaches the S3-Zero's end.

## Step 5: First power-up, nothing else wired
Nothing is connected to the rails yet: the S3-Zero sits on the breadboard but has no wires to them.
1. Plug the pack into the module's round socket. Switch on: the module's LED lights.
2. Measure at the **S3-Zero's end** (rows 1–12), so the reading also proves the whole length of the rails:
   - Left side, red probe on the **inner** (blue-striped) rail — this module's + (not what the stripe colour suggests): **4.8 to 5.2 V.**
   - Right side, + rail to − rail: **0 V.**
3. Switch off.

| You read | It means |
|---|---|
| 4.8 to 5.2 V on the left, 0 V on the right | All good |
| −5 V on the left | Normal for this module: the outer (red) rail carries − and the inner (blue) rail carries +. Mark the inner rail on each side with tape and use the taped rail as your + from now on |
| 5 V next to the module, 0 V at the S3-Zero's end | The rails are split. Bridge them (Step 4, point 4) |
| 3.3 V or 5 V on the right | The right jumper isn't off. Fix it before going on |
| Nothing anywhere, LED off | See "If something goes wrong" below |

## Step 6: Wire the S3-Zero to the rails
Switch the module off first. All three parts go at the row-1 end, as in the drawing.
1. **GND:** a jumper wire from **a2** (the GND row) to the left − rail.
2. **Diode:** one leg in the left + rail, the other in **a1** (the 5V row). **The grey stripe goes toward a1.** Bend the legs close to the body. If it won't span the gap, use a + rail hole a row or two further down, so the diode sits at a slant.
3. **3V3:** a jumper wire from **b3** (the 3V3 row) to the right + rail. Route it around the S3-Zero or across it; either is fine.

## Step 7: Try both ways of running
**On battery:** unplug the USB cable and switch the module on.
- The S3-Zero starts and runs its last sketch: after Experiment 04, the LED goes blue.
- Measure **a1 to a2** (the 5V row to the GND row): about **4.1 to 4.4 V**. That's the rail's 5 V minus the diode, and well inside the 3.7–6 V the S3-Zero accepts.
- Right + rail to − rail: **3.3 V**, from the S3-Zero.

**At the desk:** plug the USB cable in. The module can be on or off.
- a1 to a2 now reads about **5 V**: the board runs from USB. Uploads and Serial Monitor work as before.
- With the module on, the left + rail keeps its 5 V from the battery, ready for the amp.

| | At the desk | On battery |
|---|---|---|
| USB cable | In | Out |
| Module switch | On when the amp needs power, otherwise off | On |
| The S3-Zero runs from | USB | Battery, through the diode |
| The amp runs from | Battery (left + rail) | Battery (left + rail) |
| Serial Monitor | Yes | No |

When you stop, switch the module off.

## How long it lasts
The module's regulator passes current straight through from the pack, so 2000 mAh lasts 2000 mAh divided by what the pickle draws. With Wi-Fi on and the speaker talking, expect about 0.15–0.3 A: roughly 5 to 10 hours, less at full volume. At the desk the pack only feeds the amp, so it lasts much longer. Experiment 14 measures the real figure.

Recharge when the pack reads **7.0 V** (switch off, unplug, measure the plug as in Step 2). Signs it's getting low: the module's LED dims, or the board restarts when the speaker plays. Below about 6.5 V the module can no longer hold 5 V.

## About the resistors
They can't replace the module. A resistor drops voltage in proportion to the current through it, and the pickle's current swings from about 100 mA when listening to 500 mA on loud words. A resistor sized for the quiet moments would drop five times as much on the loud ones, and the board would brown out mid-sentence. The regulator holds 5 V whatever the current.

They come in at Experiment 14: two resistors in series across the battery make a divider that brings its 8.4 V down to a voltage GPIO2 can measure, so the pickle can tell its battery level. That works because the GPIO pin draws almost no current. It will need a third wire from the pack's + side, before the module.

## If something goes wrong
| What you see | What to do |
|---|---|
| Module's LED stays off | Is it switched on? Push the plug all the way in. Measure the pack (Step 2): below 6.5 V it needs charging; about 4 V means a parallel holder |
| 5 V next to the module, 0 V at the S3-Zero's end | The rails are split halfway. Bridge them (Step 4) |
| −5 V where you expect +5 V | Normal for this module. The outer (red) rail carries −, inner (blue) carries +. Mark the inner rails with tape as your + rails (Step 5) |
| The S3-Zero won't start on battery | The diode is probably the wrong way round: the stripe must face a1. Turning it round is all it takes; nothing is damaged. Also check the GND wire from a2 |
| The module is too hot to touch | Switch off. Something is drawing too much: look for a wire or a bent leg joining + and −. Warm is normal, hot isn't |
| The board restarts when the speaker gets loud | The pack is low (recharge), or the volume asks for more than the module's 700 mA. Experiment 05 covers the amp's gain and its 100 µF capacitor |
| 3.3 V or 5 V on the right rail before the 3V3 wire is in | The right jumper isn't off. Switch off and fix it before the mic goes in |

## Results (fill in)
- [ ] Holder in series? Pack voltage when full:
- [ ] Rails split? Bridged?
- [ ] Left rail at the S3-Zero's end:
- [ ] On battery, a1 to a2:
- [ ] Desk and battery both work?

## Next
[Experiment 05](experiment-plan.md#05-first-sound), first sound: the amp's VIN goes on the left + rail and its GND on the left − rail.

## Later
This setup is for the breadboard. The finished pickle needs a charger and a true off switch (Experiment 14). One of these 18650s could stand in for the planned LiPo, since a single cell is exactly what the TP4056 charger is made for: see open question 11 in [decisions.md](decisions.md).

## Sources
- Power module: Elegoo MB V2 breadboard power supply (6.5–9 V in, 5V / OFF / 3.3V per side, about 700 mA; outer rail pin is −, inner is +).
- Two-cell holders: [DFRobot FIT0538](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/883/FIT0538_Web.pdf) (with a round plug) and [SparkFun, 2×18650 with wire leads](https://www.sparkfun.com/battery-holder-2x18650-wire-leads.html).
- S3-Zero power pins: [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Zero), [schematic](https://files.waveshare.com/wiki/ESP32-S3-Zero/ESP32-S3-Zero-Sch.pdf), and [deepbluembedded's pinout notes](https://deepbluembedded.com/waveshare-esp32-s3-zero-pinout-datasheet-schematic/).
