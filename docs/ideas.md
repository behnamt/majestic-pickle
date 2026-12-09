# Ideas and product behaviour

Everything the pickle should do, plus ideas not yet scheduled. Experiments that cover each one are in brackets.

## Core experience
- Hold the button, ask a question, let go, the pickle answers in character. [09, 10]
- Recording starts the instant the button goes down, so no first word is lost. [08]
- Push-to-talk only: never always listening. Private, predictable, cheaper. [09]

## Button gestures [02]
| State | Gesture | Result |
|---|---|---|
| Off | Press and hold ~0.5 s | Power on → Wi-Fi and Gemini (2-4 s) → wake chime / "The Pickle awakens…" |
| On | Hold (>0.3 s) | Push-to-talk |
| On | Single tap | Interrupt the current answer |
| On | Double tap (<0.4 s) | Next personality, which introduces itself |
| On | Triple tap | Speak its web address (to be decided) |
| On | Hold 10 s | Power off; warning (yawn + red) at 7 s; releasing before 10 s counts as a question |
| On | 3 min idle | Auto power off (adjustable) |
| Power-on | Hold 5 s | Wi-Fi setup mode |
| Power-on | Hold 15 s | Factory reset, confirmed by voice |

## Lights and sounds [02, 06]
| State | Light | Sound |
|---|---|---|
| Connecting | Yellow pulse | — |
| Ready | Short green flash | Wake chime |
| Listening | Green breathing | — |
| Thinking / speaking | Yellow blink | Reply |
| Warning | Red | Yawn / spoken warning |
| Charging | Slow red/green | — |
| Setup mode | Yellow pulse | "I am lost…" clip |

Clips needed before Wi-Fi works are stored on the board: "I am lost", "That Wi-Fi password tastes wrong", wake chime, yawn, low battery.

## Personalities [12]
- Each one: name, master prompt, voice, language, reply length.
- Starter set: wise oracle, sarcastic, insulting (gentle roast), kid-friendly storyteller, fortune teller.
- Preview button on the settings page makes the pickle speak a sample.
- Drag to set double-tap order; duplicate, delete, templates.

## Setup and settings [13]
- First time: AP "MysticPickle-setup" + captive portal → Wi-Fi, API key (with a link to get one), name.
- Then `http://mysticpickle.local`: personalities, volume, auto-off, wake greeting, gesture mapping, LED brightness, several Wi-Fi networks, API key and model ID, status (battery, RSSI, firmware), OTA update, backup/restore, factory reset.
- No auto power-off while the page is open.
- Optional 4-digit PIN; setup network closes after a few minutes; API key never shown back.

## Power [14]
- Soft-latch MOSFET switch: true off, <1 µA. Firmware holds power on and releases it.
- USB plugged in → stays on to charge, shows charging light, Wi-Fi off.
- Warn at ~10%, lower max volume when low, power off at ~3.4 V.
- Watchdog resets the chip if firmware hangs, so it can't stay stuck on.
- Hidden slide switch for emergencies and shipping.

## Backlog (not scheduled)
- Shake / tilt sensor to wake or to ask for a random fortune.
- Light sensor: wakes when the jar lid opens.
- "Repeat that" gesture or voice command.
- Random daily fortune without asking a question.
- Ephemeral Gemini tokens instead of storing the raw API key.
- Multiple pickles that know about each other.
- Pickle-themed settings page.
- Conversation memory across sessions (short summary saved on the board).
- Volume by gesture (hold + tap?).
- Bluetooth or phone-app setup instead of the web page.
- Wake word as an optional mode (costs battery and privacy, so off by default).
- Sound effects layer: crunch sound when it "thinks", jar echo effect.
- Raspberry Pi Zero W as a desktop test rig (shelved: the ESP32-S3 is the brain).
