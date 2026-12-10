# Pin map: Waveshare ESP32-S3-Zero

Draft for the breadboard. Uses only the two header rows so no bottom pads need soldering.

## Board facts
- Header pins, from the USB-C end: left row 5V, GND, 3V3, GPIO1-6; right row GPIO43 (TX), GPIO44 (RX), GPIO13 down to GPIO7.
- Rows 0.6 in (15.24 mm) apart, 0.1 in pitch: on a breadboard the pins land in columns c and g. Edge pads are castellated half-holes.
- Bottom pads only: 14, 15, 16, 17, 18, 38-42, 45.
- Onboard: WS2812 RGB LED on GPIO21 (RGB order), BOOT button on GPIO0.
- Avoid: GPIO0 (BOOT), 3 and 45 (strapping), 19/20 (USB), 33-37 (not wired). 43/44 print boot messages.
- ADC2 (GPIO11-20) can't be read while Wi-Fi is on, so analog inputs go on GPIO1-10.
- All pins are 3.3 V only. 3V3 regulator: ME6217, about 800 mA shared with the chip.
- 5V pin = USB VBUS, and accepts 3.7-6 V in. On the breadboard it also gets the battery's 5 V rail through a 1N4007 diode, so USB and battery never feed each other.

## Assignments

| GPIO | Side | Function | Notes |
|---|---|---|---|
| 1 | Left | Push-to-talk button | To GND, internal pull-up |
| 2 | Left | Battery sense | Divider midpoint (ADC1), Experiment 14 |
| 4 | Left | Amp BCLK | I2S port 1 (output) |
| 5 | Left | Amp LRC (WS) | |
| 6 | Left | Amp DIN | |
| 7 | Right | Mic SCK | I2S port 0 (input) |
| 8 | Right | Mic WS | |
| 9 | Right | Mic SD | |
| 10 | Right | Power latch hold | 2N7000 gate, 100 kΩ to GND, Experiment 14 |
| 11 | Right | Green LED | 220 Ω, optional (onboard RGB may be enough) |
| 12 | Right | Red LED | 220 Ω, optional |
| 13 | Right | Amp SD (shutdown) | Optional: mute the amp to save power and stop hiss |
| 21 | — | Onboard RGB LED | Status light |
| 3, 43, 44 | — | Spare | |

## Breadboard map
![Breadboard map: the S3-Zero straddles the centre channel in columns c and g, rows 1 to 9, with every pin labelled with its planned use](img/breadboard-map.svg)

The map and every other figure in [img/](img/) are drawn by [make_figures.py](make_figures.py): edit them there and rerun `python3 docs/make_figures.py`, so the drawings and these pages stay in step. Later experiments add their parts to the map.

New to breadboards? [Experiment 04](../04-soldering-day/README.md) starts with how one works.

## Power on the breadboard
Step by step, with figures: [power.md](power.md).
- Two 18650 cells in series (7.4 V) plug into the Elegoo power module at the far end of the breadboard (highest row numbers).
- Module jumpers: left on 5V, right OFF. Left + rail = 5 V (amp, and the S3-Zero through the diode); right + rail = 3V3 from the S3-Zero (mic); both − rails = GND.
- "+" and "−" here mean what the rail really carries. On the Elegoo module the left + is the **inner**, blue-striped rail and the left − is the outer, red-striped one.
- At the row-1 end: GND wire a2 to the left − rail, 1N4007 from the left + rail to a1 (stripe toward a1), 3V3 wire b3 to the right + rail.
- About 700 mA in all from the module.

## Wiring

GitHub draws the diagrams below. In VS Code's Markdown preview they need the "Markdown Preview Mermaid Support" extension.

```mermaid
flowchart LR
  usb["USB-C, 5 V"] --> s3["ESP32-S3-Zero"]
  bat["2 × 18650 and power module: 5 V rail"] -->|"diode"| s3
  btn["Push-to-talk button"] -->|"GPIO1"| s3
  mic["INMP441 mic"] -->|"I2S in: GPIO7, 8, 9"| s3
  s3 -->|"I2S out: GPIO4, 5, 6"| amp["MAX98357A amp"]
  amp --> spk["Speaker 4 Ω 3 W"]
  bat -->|"5 V rail"| amp
  s3 -->|"3V3"| mic
  latch["Charger, power latch (exp 14)"] -.-> s3
  classDef board fill:#1f3b2d,color:#fff,stroke:#0f2219
  classDef audio fill:#e3eefc,stroke:#1d6fd1
  classDef input fill:#e2f5ea,stroke:#16a05a
  classDef later fill:#efe7f8,stroke:#7b4fb8,stroke-dasharray:4 3
  classDef power fill:#fde8e8,stroke:#d62828
  class s3 board
  class amp,spk audio
  class mic,btn input
  class latch later
  class bat power
```

### MAX98357A amp
```mermaid
flowchart LR
  rail5["Left + rail: 5 V, battery module"]
  railg["Left − rail: GND"]
  subgraph S3A [ESP32-S3-Zero]
    a4["GPIO4"]
    a5["GPIO5"]
    a6["GPIO6"]
    a13["GPIO13, optional"]
  end
  subgraph AMP [MAX98357A]
    avin["VIN"]
    agnd["GND"]
    abclk["BCLK"]
    alrc["LRC"]
    adin["DIN"]
    asd["SD"]
    aout["+ and −"]
  end
  rail5 --- avin
  railg --- agnd
  a4 --- abclk
  a5 --- alrc
  a6 --- adin
  a13 -.- asd
  aout --- spk["Speaker"]
  cap["100 µF across VIN and GND"] -.- avin
```

| Amp pin | Goes to |
|---|---|
| VIN | Left + rail: 5 V from the battery module ([power.md](power.md)) |
| GND | Left − rail (GND) |
| BCLK | GPIO4 |
| LRC | GPIO5 |
| DIN | GPIO6 |
| GAIN | Open = 9 dB to start |
| SD | Open (always on), or GPIO13 |
| + / − | Speaker (cut the JST 1.25 plug or use a matching socket) |

Add a 100 µF capacitor across VIN and GND close to the amp (stripe to GND).

### INMP441 mic
```mermaid
flowchart LR
  subgraph S3M [ESP32-S3-Zero]
    m33["3V3"]
    mgnd0["GND"]
    m7["GPIO7"]
    m8["GPIO8"]
    m9["GPIO9"]
  end
  subgraph MIC [INMP441]
    mvdd["VDD, 3.3 V only"]
    mgnd["GND"]
    mlr["L/R"]
    msck["SCK"]
    mws["WS"]
    msd["SD"]
  end
  m33 --- mvdd
  mgnd0 --- mgnd
  mgnd0 --- mlr
  m7 --- msck
  m8 --- mws
  m9 --- msd
```

| Mic pin | Goes to |
|---|---|
| VDD | Right + rail: 3V3 from the S3-Zero (never 5V) |
| GND | Right − rail (GND) |
| L/R | GND (left channel) |
| SCK | GPIO7 |
| WS | GPIO8 |
| SD | GPIO9 |

### Button, and power parts for later
```mermaid
flowchart LR
  subgraph S3B [ESP32-S3-Zero]
    b1["GPIO1, internal pull-up"]
    bgnd["GND"]
    b2["GPIO2, ADC"]
    b10["GPIO10"]
  end
  btn["Tactile button"]
  b1 --- btn --- bgnd
  divider["Battery divider midpoint (exp 14)"] -.- b2
  latch["2N7000 gate, power latch (exp 14)"] -.- b10
```

One leg to GPIO1, the diagonal leg to GND. No resistor needed (internal pull-up).

## Audio formats
- Mic: I2S standard, 16 kHz, 32-bit slots, left channel; shift down to 16-bit for Gemini.
- Speaker: I2S standard, 24 kHz, 16-bit mono (Gemini's output rate).
- Mic and amp use separate I2S ports, so they can run at different rates.
