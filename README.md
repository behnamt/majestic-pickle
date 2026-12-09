# Mystic Pickle: breadboard experiments

One folder per experiment. Each has a sketch (`.ino`) and a `README.md` with wiring, steps and a results section to fill in.

## Parts on hand (9 Dec 2026)
- Waveshare ESP32-S3-Zero x3 (ESP32-S3FH4R2: 4 MB flash, 2 MB PSRAM). Ships **without** header pins.
- JESSINIE INMP441 I2S mic x3
- AITRIP MAX98357A I2S amp x3 (headers pre-soldered)
- DWEII 4 ohm 3 W speakers x5 (JST 1.25 plug)
- Elegoo Fun Kit: breadboard, jumpers, buttons, LEDs, resistors, caps, buzzers, 40-pin header strip

## Toolchain
Arduino IDE 2 (or `arduino-cli`) with the **esp32 by Espressif Systems** board package, version 3.3.5 or newer.

| Setting (Tools menu) | Value |
|---|---|
| Board | Waveshare ESP32-S3-Zero |
| USB CDC On Boot | Enabled |
| PSRAM | Enabled |
| Flash size | 4MB |

arduino-cli FQBN: `esp32:esp32:waveshare_esp32_s3_zero:PSRAM=enabled`

If upload fails: hold BOOT, tap RESET (or plug in USB while holding BOOT), release BOOT, upload again, then press RESET.

## Plan
| # | Experiment | Needs soldering? | Proves |
|---|---|---|---|
| 01 | Hello board: RGB LED, BOOT button, chip info, Wi-Fi scan | No | Toolchain, upload, PSRAM, radio |
| 02 | Speaker tone through MAX98357A | Yes: S3-Zero headers | I2S output, amp, speaker volume |
| 03 | Mic level meter (INMP441) | Yes: mic headers | I2S input, noise floor |
| 04 | Push-to-talk record and play back | — | Mic and amp together, button |
| 05 | Gemini Live, text replies in Serial Monitor | — | Wi-Fi, API key, push-to-talk |
| 06 | Gemini Live, spoken replies | — | The full pickle on USB power |

## Draft pin map (S3-Zero header pins only)
| Function | GPIO | Header side |
|---|---|---|
| Amp BCLK / LRC / DIN | 4 / 5 / 6 | Left |
| Mic SCK / WS / SD | 7 / 8 / 9 | Right |
| Push-to-talk button (to GND) | 1 | Left |
| Status | onboard RGB LED (GPIO21) | — |

Avoid: GPIO0 (BOOT), 3 and 45 (strapping), 19/20 (USB), 43/44 (serial). Pins are 3.3 V only.
