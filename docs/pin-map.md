# Pin map: Waveshare ESP32-S3-Zero

Draft for the breadboard. Uses only the two header rows so no bottom pads need soldering.

## Board facts
- Header GPIOs: left row 1-6 (plus 5V, GND, 3V3), right row 7-13, 43 (TX), 44 (RX).
- Bottom pads only: 14, 15, 16, 17, 18, 38-42, 45.
- Onboard: WS2812 RGB LED on GPIO21 (RGB order), BOOT button on GPIO0.
- Avoid: GPIO0 (BOOT), 3 and 45 (strapping), 19/20 (USB), 33-37 (not wired). 43/44 print boot messages.
- ADC2 (GPIO11-20) can't be read while Wi-Fi is on, so analog inputs go on GPIO1-10.
- All pins are 3.3 V only. 3V3 regulator: ME6217, about 800 mA shared with the chip.
- 5V pin = USB VBUS, and accepts 3.7-6 V in.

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

## Wiring

### MAX98357A amp
| Amp pin | Goes to |
|---|---|
| VIN | 5V (USB) now; switched battery later |
| GND | GND |
| BCLK | GPIO4 |
| LRC | GPIO5 |
| DIN | GPIO6 |
| GAIN | Open = 9 dB to start |
| SD | Open (always on), or GPIO13 |
| + / − | Speaker (cut the JST 1.25 plug or use a matching socket) |

Add a 100 µF capacitor across VIN and GND close to the amp (stripe to GND).

### INMP441 mic
| Mic pin | Goes to |
|---|---|
| VDD | 3V3 (never 5V) |
| GND | GND |
| L/R | GND (left channel) |
| SCK | GPIO7 |
| WS | GPIO8 |
| SD | GPIO9 |

### Button
One leg to GPIO1, the diagonal leg to GND. No resistor needed (internal pull-up).

## Audio formats
- Mic: I2S standard, 16 kHz, 32-bit slots, left channel; shift down to 16-bit for Gemini.
- Speaker: I2S standard, 24 kHz, 16-bit mono (Gemini's output rate).
- Mic and amp use separate I2S ports, so they can run at different rates.
