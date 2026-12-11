# Experiment plan

The goal is to prove the whole chain (button → mic → Gemini Live → speaker) on a breadboard with USB power, then add battery and power-off, then fit it into the pickle.

**Rule:** one new thing per experiment. If it breaks, you know what broke.

## Parts on hand (9 Dec 2026)
- Waveshare ESP32-S3-Zero x3 (ESP32-S3FH4R2: 4 MB flash, 2 MB PSRAM). Ships without header pins.
- JESSINIE INMP441 I2S mic x3 (headers probably not soldered: check)
- AITRIP MAX98357A I2S amp x3 (headers soldered)
- DWEII 4 Ω 3 W speakers x5 (JST 1.25 plug)
- Elegoo Fun Kit: breadboard, jumpers, tactile buttons, LEDs, resistors, capacitors, buzzers, PN2222, 1N4007, 40-pin header strip, power module
- 2x 18650 Li-ion cells (3.7 V, 2000 mAh) in a two-cell holder: bench battery through the power module ([power.md](power.md))

**Still needed later:** soldering iron and solder (Experiment 04), LiPo cell, TP4056 USB-C charger (ordered), MOSFETs and Schottky diodes for the power latch (Experiment 14), slide switch, final button.

## Overview

| # | Experiment | Soldering? | New parts used | Proves |
|---|---|---|---|---|
| 01 | Hello board | No | S3-Zero | Toolchain, upload, PSRAM, Wi-Fi radio |
| 02 | Gesture lab | No | BOOT button, onboard LED | Tap / double-tap / hold timing feels right |
| 03 | Gemini text chat | No | Wi-Fi, API key | TLS WebSocket to Gemini Live, memory headroom |
| 04 | Soldering day | Yes | Headers on S3-Zero and mic | Good joints, no shorts |
| 05 | First sound | — | Amp, speaker | I2S output, wiring, loudness |
| 06 | Clips from flash | — | LittleFS | Pre-recorded voice lines play offline |
| 07 | Mic level meter | — | INMP441 | I2S input, noise floor, gain |
| 08 | Record and play back | — | Breadboard button | Mic and amp together, push-to-talk |
| 09 | Talk to Gemini, text replies | — | — | Streaming mic audio, push-to-talk signalling |
| 10 | Full voice loop | — | — | Spoken replies: the pickle works on USB |
| 11 | Interrupt and latency | — | — | Tap-to-stop, time to first word |
| 12 | Personalities and voices | — | — | Prompt and voice switching on double-tap |
| 13 | Setup and settings page | — | — | Captive portal, mDNS, saved settings |
| 14 | Battery and true power-off | Yes | LiPo, TP4056, MOSFET latch | Portable, <1 µA when off |
| 15 | Fit into the pickle | Yes | Enclosure | Sound through grille, antenna, heat |

---

## 01 Hello board
- **Parts:** one S3-Zero, USB-C data cable.
- **Do:** upload `01-hello-board`. The onboard LED flashes red, green, blue. Serial prints chip, flash, PSRAM, then a Wi-Fi scan. The BOOT button prints a message.
- **Pass:** PSRAM about 2 MB, home Wi-Fi seen, button works.
- **Learn:** whether uploads need the BOOT/RESET dance; Wi-Fi signal strength with the tiny ceramic antenna.

## 02 Gesture lab (no soldering)
- **Parts:** S3-Zero only. The BOOT button (GPIO0) stands in for the pickle's button.
- **Do:** a button state machine that recognises: tap, double-tap (<0.4 s gap), triple-tap, hold (>0.3 s), long hold with a 7 s warning and a 10 s action. Each gesture shows a colour on the onboard LED and prints to Serial.
- **Pass:** 20 tries of each gesture are recognised correctly; nothing fires twice from contact bounce.
- **Learn:** the timing numbers that feel natural. These go straight into the final firmware.
- **Code note:** write it as a reusable `Button` class (non-blocking, millis-based) so later experiments include it unchanged.

## 03 Gemini text chat (no soldering)
- **Parts:** S3-Zero, Wi-Fi, a Gemini API key from Google AI Studio.
- **Do:** connect to Wi-Fi, open the Gemini Live WebSocket over TLS, send a setup message (model, system prompt, `responseModalities: AUDIO` with `outputAudioTranscription`), then send typed lines from the Serial Monitor and print the transcript of each reply.
- **Why audio:** Gemini Live's conversational models only answer in audio (TEXT is rejected), so the transcript stands in for a text reply. The audio is counted and dropped.
- **Pass:** a full conversation of 10 turns without disconnect; free heap and PSRAM printed after each turn stay stable.
- **Learn:** connection time, reply latency, memory use of TLS + JSON, size and rate of the incoming audio (sizes Experiment 10's buffers), which model IDs are valid today (check AI Studio first: the model name is a setting, never hard-coded).
- **Secrets:** Wi-Fi password and API key go in `secrets.h`, which is git-ignored. Commit a `secrets.example.h` instead.

## 04 Soldering day
- **Parts:** two S3-Zeros (one spare), one or two INMP441s, the kit's 40-pin strip, soldering iron.
- **Do:** cut two 9-pin strips per S3-Zero. Push them into the breadboard (columns c and g: the rows are 0.6 in apart), sit the board on top, solder (the breadboard keeps them straight). Same for the mic's 6 pins.
- **Check:** look for bridges with a magnifier, then run the `04-soldering-day` sketch: a bridge test finds shorts by itself, and a touch test with one GND wire proves every GPIO, GND and 3V3 joint.
- **Tip:** don't solder headers to all three boards. Keep one bare for the final build, where wires are soldered directly.

## 05 First sound
- **Parts:** S3-Zero, MAX98357A, one speaker, breadboard, battery power set up as in [power.md](power.md). Wiring in [pin-map.md](pin-map.md).
- **Do:** generate a 440 Hz sine and a short rising "chime" in code, play at 24 kHz, 16-bit mono through I2S.
- **Pass:** clean tone, no clicks between notes, no reset at full volume.
- **Experiments within:** GAIN pin open (9 dB) vs GND (12 dB) vs VIN (6 dB); amp VIN from the 5 V rail vs 3V3; add the 100 µF cap across amp VIN/GND and listen for the difference.
- **Learn:** comfortable max volume; whether loud peaks brown out the board, at the desk and on battery (the power module gives about 700 mA).

## 06 Clips from flash
- **Parts:** same as 05.
- **Do:** store a few WAV clips (24 kHz mono 16-bit) in LittleFS and play them: wake chime, "The Pickle awakens…", "I am lost", "That Wi-Fi password tastes wrong", yawn.
- **Pass:** clips play back cleanly; measure how many seconds of audio fit in flash.
- **Learn:** flash budget with the 4 MB part (app + OTA + clips). Consider 16 kHz or ADPCM if space is tight.
- **Side quest:** compare with the Elegoo passive buzzer for beeps that need no amp.

## 07 Mic level meter
- **Parts:** S3-Zero, INMP441 (L/R to GND), breadboard.
- **Do:** read I2S at 16 kHz, 32-bit left slot, shift to 16-bit. Print an RMS bar graph to Serial and map loudness to the onboard LED.
- **Pass:** silence, talking and clapping are clearly different; no constant DC offset or crackle.
- **Learn:** noise floor, the right bit-shift (gain), whether a high-pass filter is needed, mic distance.
- **Bonus:** dump 3 s of raw audio over Serial and save it on the Mac as a WAV with a tiny Python script, to actually listen to it.

## 08 Record and play back
- **Parts:** mic + amp + speaker + a tactile button from the kit on GPIO1 (to GND).
- **Do:** hold the button to record into PSRAM (up to about 10 s at 16 kHz = 320 KB), release to play it back (upsampled to 24 kHz or played at 16 kHz).
- **Pass:** you can hear yourself clearly; recording starts the moment the button goes down, no lost first word.
- **Learn:** whether the two I2S ports run together cleanly; speaker-to-mic feedback when both are on the breadboard.

## 09 Talk to Gemini, text replies
*Built together with 10 in `10-full-voice-loop`: its transcript and `/mute` cover this step.*

- **Do:** merge 03 + 08. While held, stream mic audio (16 kHz PCM16, base64 chunks of about 100 ms) to Gemini Live with automatic voice detection off. Button down sends `activityStart`, button up sends `activityEnd`. The reply's transcript comes back in Serial; its audio is still dropped.
- **Pass:** spoken questions get sensible text answers; no Wi-Fi stalls during streaming.
- **Learn:** upload bandwidth, chunk size, how the S3 handles TLS + I2S at once (pin audio to one core, network to the other).

## 10 Full voice loop
- **Do:** stop dropping the reply audio. Decode the 24 kHz PCM16 chunks into a ring buffer in PSRAM and play while it streams.
- **Pass:** a full spoken conversation on USB power. This is the milestone: **the pickle talks.**
- **Learn:** buffer size needed to avoid stutter; best default voice.

## 11 Interrupt and latency
- **Do:** single tap during a reply stops playback and tells Gemini (clear buffer, cancel turn). Log timestamps: button up → first audio byte → first sound.
- **Pass:** tap stops sound within 200 ms; time to first word under 2 s on home Wi-Fi.
- **Learn:** where latency goes (network, model, buffering) and what to trim.

## 12 Personalities and voices
- **Do:** a list of personalities (name, system prompt, voice, language, reply length) in a JSON file on LittleFS. Double-tap switches; the new one introduces itself. Reconnect the session with the new setup.
- **Pass:** switching takes under 3 s and the voice clearly changes.
- **Learn:** whether a reconnect is needed or the prompt can be changed mid-session; session time limits and auto-reconnect.

## 13 Setup and settings page
- **Do:** no saved Wi-Fi → start an access point "MysticPickle-setup" with a captive portal (choose Wi-Fi, password, API key, name). Then serve `http://mysticpickle.local` with personalities, volume, auto-off, Wi-Fi list, model ID, status and firmware update.
- **Pass:** set up a "fresh" pickle from a phone in under 2 minutes; edit a personality and preview it.
- **Learn:** flash and RAM cost of the web server alongside audio; whether to pause audio while the page is open.

## 14 Battery and true power-off
- **Parts (to buy):** protected LiPo (1000-1200 mAh), TP4056 USB-C board (ordered), P-MOSFET (AO3401A) + N-MOSFET (2N7000), 2x 1N5817 Schottky, 100 kΩ resistors, slide switch.
- **Do in stages:**
  1. TP4056 charges the LiPo on its own. Measure the charge current and full voltage (4.2 V).
  2. LiPo → S3-Zero 5V pad. Find the voltage where it browns out (the onboard LDO needs about 3.4 V+).
  3. Battery voltage divider → GPIO2, calibrate % in firmware.
  4. Soft-latch circuit on the breadboard: press powers on, firmware holds, hold 10 s powers off. Measure off current with a multimeter (target <1 µA).
  5. Low-battery behaviour: warn at ~10%, lower max volume, power off at ~3.4 V.
- **Learn:** real talk time; whether the S3-Zero's LDO is good enough from a LiPo or a buck-boost is needed.
- **Note:** the S3-Zero has no charger. While USB is plugged into the S3-Zero it doesn't charge the battery; charging is through the TP4056's own USB-C port, so the pickle may need that port exposed instead.

## 15 Fit into the pickle
- **Do:** solder wires directly to the bare S3-Zero, mount on perfboard, test in the shell.
- **Check:** sound through the grille, Wi-Fi signal inside the shell, button feel, heat after 10 minutes of talking, strain relief on battery wires.

---

## Testing habits
- Every experiment folder has a **Results** checklist. Fill it in and commit, so the history shows what worked.
- Keep a `logs/` note per session when something odd happens (brown-outs, Wi-Fi drops).
- Measure with numbers when possible: RSSI, latency in ms, mA, seconds of audio.
