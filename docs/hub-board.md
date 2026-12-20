# The hub board

**Goal:** one small board in the pickle that holds the button, the power switch, the two resistors and the capacitor, and where every power and ground wire meets.
**Board:** the 20 × 20 mm single-sided prototype PCB: 7 × 7 holes, 2.54 mm apart, without the 4 corners. That leaves 45 holes.

> This is a design, not a tested build. Check it against your own parts before soldering.

![The hub board from both sides. Top: the 12 mm button, the slide switch below it and the capacitor lying along the right edge. Copper side, turned over: solder bridges, the two resistors and the twelve wires with the pad each one lands on](img/hub-board.png)

Rows are A-G from top to bottom, columns 1-7 from left to right, **seen from the top**. A1, A7, G1 and G7 don't exist. Turned over, column 7 is on the left. Mark A2 on both sides with a pen before you start.

## Everything fits, on two sides
The button body covers most of the top. So:
- **Top:** button, switch, capacitor. This side faces the pickle's wall, so the button and the slider can poke through.
- **Copper side:** resistors, wires and solder bridges. Push each wire or leg into its hole from the copper side and solder it there. Keep the ends short (about 1.5 mm), so they don't push against the button.

The board therefore sits **right behind the wall where you want the button**, not at the bottom of the pickle. The switch comes out next to the button, about 10 mm from its centre.

## Pads
| Pads joined with solder | Net | What goes in |
|---|---|---|
| G5, G6, F6, F7, E7 | **VSYS** (battery after the switch, 3.0-4.2 V) | G5 switch "on" pin · G6 wire to **S3-Zero 5V** · F6 wire to **amp VIN** · F7 capacitor **+** · E7 R1 |
| A2, A3, A4, A5, A6, B6, B7, C7 | **GND** | A2 **mic L/R** · A3 **mic GND** · A4 **S3-Zero GND** · A5 **TP4056 OUT−** · A6 **amp GND** · B6 button leg · B7 capacitor **−** (striped side) · C7 R2 |
| F1, F2 | **3V3** (mic only) | F1 wire from **S3-Zero 3V3** · F2 wire to **mic VDD** |
| G4, F4 | Battery before the switch | G4 switch middle pin · F4 wire from **TP4056 OUT+** |
| E3, D3, C3 | Half the battery | E3 R1 · D3 wire to **S3-Zero GPIO2** · C3 R2 |
| D1, C1 | Button | D1 button leg · C1 wire to **S3-Zero GPIO1** |
| B1, D6 | Other two button legs | Solder each to its own pad, join to nothing |
| G3 | Switch "off" pin | Solder to its own pad, join to nothing |
| The other 20 | Empty | |

R1 and R2 are both 100 kΩ. R1 lies from E7 to E3, R2 from C7 to C3.

Still straight from part to part, not through the hub: the mic's SCK, WS and SD, the amp's BCLK, LRC and DIN, the speaker, and the LiPo to the TP4056's B+ and B−.

## Check your parts first
Push them into the board without solder.

| Part | Fit |
|---|---|
| 12 mm button | Its legs are 12.5 × 5 mm apart (KiCad's standard 12 mm footprint). The holes are 12.7 × 5.08 mm apart, so bend the legs out a hair. That footprint asks for 1.3 mm holes: if yours are smaller and the legs don't go in, widen B1, B6, D1 and D6 with a 1.3 mm drill, gently, so the copper ring stays on |
| SS-12D00 switch | **Measure the pin spacing.** I expect 2.5 mm, which drops in, but could not confirm it from a datasheet. At 3 mm, bend the outer pins in. Drawn with an 8.5 × 3.8 mm body: that size is from a sister model |
| 100 µF capacitor | Drawn as 5 × 11 mm. It lies beside the button and sticks out about 3 mm past the board's edge. The legs need to reach F7 (+) and B7 (−): put sleeve on the long − leg |
| The button from the Elegoo kit (6 mm) | Doesn't match this layout: its legs are closer together |

**Button legs:** in that footprint, the two legs 12.5 mm apart are already joined inside the button. Check with the meter's beep: D1 to B6 must be silent, and beep only while you press.

**Switch:** G4 to G5 must beep in one position only. That position is "on".

## The capacitor
It belongs close to the **amp**: that is what it helps. With amp wires up to about 5 cm, the hub is fine. If they are longer, solder it straight onto the amp's VIN and GND instead (stripe to GND). That is also the first thing to move off if the 3 mm overhang is in the way.

The optional 100 nF capacitor is left out: it has no pad of its own here, and the sketch already averages the battery reading. If the reading jumps, solder one across R2's legs.

## Build order
1. Button, switch, capacitor from the top. Solder, then cut the legs short.
2. The bridges. For VSYS and GND, lay a piece of cut-off resistor leg along the pads and solder over it: the amp's current runs through there.
3. R1 and R2, flat, with their bodies just above the board.
4. The 12 wires. Thin stranded wire bends best. Use the thicker ones you have for TP4056 OUT+ and OUT−, amp VIN and amp GND.
5. A dab of hot glue on the wires, and tape over the copper side, so nothing metal touches it.

## Before the battery goes on
LiPo unplugged, USB out, meter on beep:

| Between | Must be |
|---|---|
| VSYS (G6) and GND (A4) | No steady beep. A short one while the capacitor charges is fine |
| F4 and GND | Silent |
| **3V3 (F1) and VSYS (G6)**, 3V3 and F4 | Silent in both switch positions. 4.2 V here would destroy the mic |
| 3V3 (F1) and GND | No steady beep |
| C1 and GND | Beeps only while you press |
| F4 and G6 | Beeps only with the switch on |

Then connect the LiPo, switch on: G6 to A4 reads the battery (3.0-4.2 V) and D3 to A4 half of it.

As in [Experiment 16](../16-full-pickle/README.md#wiring): **switch off before you plug USB into the S3-Zero.** Its 5V pin goes straight to VSYS.

The drawing is made by fritzing-render from [hub-board.json](img/hub-board.json). The board, its bridges and labels are the custom parts in [img/parts](img/parts/): change a pad there and in the JSON.
