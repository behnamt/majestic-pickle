# Experiment 01: Hello board

**Goal:** prove the S3-Zero, cable and toolchain work before soldering anything.
**Parts:** one ESP32-S3-Zero and a USB-C **data** cable. No breadboard, no wiring.

## Steps
1. Install Arduino IDE 2. In Boards Manager install **esp32 by Espressif Systems** (3.3.5 or newer).
2. Plug in the S3-Zero. Select board **Waveshare ESP32-S3-Zero** and its port.
3. Tools menu: USB CDC On Boot = Enabled, PSRAM = Enabled.
4. Open `01-hello-board.ino`, upload, open Serial Monitor at 115200.
   - No port, or upload fails: hold BOOT, plug in USB, release BOOT, upload, then press RESET.
5. Watch the onboard LED and press the BOOT button a few times.

## What you should see
- LED cycles red, green, blue, then breathes pickle green.
- Serial Monitor prints chip model, flash size (4 MB), **PSRAM about 2 MB**, then a list of nearby Wi-Fi networks.
- Each BOOT press prints `BOOT pressed` and flashes the LED purple.

## Results (fill in)
- [X] Upload worked first try? Needed BOOT/RESET dance?
- [X] Colors in the right order (red, green, blue)?
- [X] PSRAM size reported: 2048 KB total, 2045 KB free
- [X] Home Wi-Fi seen, and its RSSI: I don't want to record it in this file
- [X] BOOT button detected?

## Next
[Experiment 02: Gesture lab](../02-gesture-lab/). Still no soldering: it uses the BOOT button and onboard LED.
