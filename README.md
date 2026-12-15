# Mystic Pickle: breadboard experiments

Full plan, pin map, ideas and decisions are in [docs/](docs/README.md).

One folder per experiment. Each has a sketch (`.ino`) and a `README.md` with wiring, steps and a results section to fill in.

## Parts on hand (9 Dec 2026)
- Waveshare ESP32-S3-Zero x3 (ESP32-S3FH4R2: 4 MB flash, 2 MB PSRAM). Ships **without** header pins.
- JESSINIE INMP441 I2S mic x3
- AITRIP MAX98357A I2S amp x3 (headers pre-soldered)
- DWEII 4 ohm 3 W speakers x5 (JST 1.25 plug)
- Elegoo Fun Kit: breadboard, jumpers, buttons, LEDs, resistors, caps, buzzers, 1N4007 diodes, 40-pin header strip, power module
- 2x 18650 Li-ion cells (3.7 V, 2000 mAh) in a two-cell holder: bench battery ([docs/power.md](docs/power.md))

## Toolchain
Arduino IDE 2 (or `arduino-cli`) with the **esp32 by Espressif Systems** board package, version 3.3.5 or newer.
Tested with 4.0.0. That version defines its own `BOOT_PIN`, so sketches name the button `BUTTON_PIN`.

Libraries (Library Manager): **ArduinoJson** 7, from Experiment 03.

| Setting (Tools menu) | Value |
|---|---|
| Board | Waveshare ESP32-S3-Zero |
| USB CDC On Boot | Enabled |
| PSRAM | Enabled |
| Flash size | 4MB |

arduino-cli FQBN: `esp32:esp32:waveshare_esp32_s3_zero:PSRAM=enabled`

If upload fails: hold BOOT, tap RESET (or plug in USB while holding BOOT), release BOOT, upload again, then press RESET.

## Experiments
See [docs/experiment-plan.md](docs/experiment-plan.md) for all 15 and [docs/pin-map.md](docs/pin-map.md) for wiring.

| # | Folder | Status |
|---|---|---|
| 01 | [01-hello-board](01-hello-board/) | Passed |
| 02 | [02-gesture-lab](02-gesture-lab/) | Passed |
| 03 | [03-gemini-text-chat](03-gemini-text-chat/) | Passed |
| 04 | [04-soldering-day](04-soldering-day/) | Passed |
| 05 | [05-first-sound](05-first-sound/) | Passed |
| 06 | [06-clips-from-flash](06-clips-from-flash/) | Passed |
| 07 | [07-mic-level-meter](07-mic-level-meter/) | Passed |
| 08 | [08-record-playback](08-record-playback/) | Passed |
| 09 | (inside [10](10-full-voice-loop/)) | Included in 10 |
| 10 | [10-full-voice-loop](10-full-voice-loop/) | Passed |
| 11 | [11-interrupt-latency](11-interrupt-latency/) | Passed |
| 12 | [12-personalities](12-personalities/) | Passed |
| 13 | [13-settings-page](13-settings-page/) | Ready to run |
| 16 | [16-full-pickle](16-full-pickle/) | Ready to run |
