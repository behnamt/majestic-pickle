# Decisions and open questions

## Decided
| Date | Decision | Why |
|---|---|---|
| Dec 2026 | ESP32-S3 instead of a Raspberry Pi | Smaller, boots in ~1 s, low power, no SD card to corrupt, cheaper |
| 5 Dec 2026 | Waveshare ESP32-S3-Zero instead of Seeed XIAO ESP32-S3 | Owned now (3-pack). Trade-offs: 2 MB PSRAM (vs 8), no LiPo charger (TP4056 added), ceramic antenna |
| Dec 2026 | INMP441 mic + MAX98357A amp + 4 Ω 3 W cavity speaker | Digital audio both ways, loud enough on a LiPo |
| Dec 2026 | Gemini Live API | Speech in, speech out over one stream; personality = system prompt |
| Dec 2026 | Push-to-talk with Gemini's voice detection off | Button marks start/end of speech |
| Dec 2026 | One button for everything | Gestures instead of more buttons |
| Dec 2026 | Soft-latch power instead of deep sleep | Real zero-draw off |
| Dec 2026 | Settings through a web page | Nothing to install |
| 9 Dec 2026 | Arduino (esp32 core 3.3.5+), board "Waveshare ESP32-S3-Zero", PSRAM enabled | Simplest toolchain with official board support |
| 9 Dec 2026 | Experiments in this git repo, one folder each | History of what worked |
| 9 Dec 2026 | Ask Gemini Live for AUDIO and read text from `outputAudioTranscription` | Conversational Live models are audio-only; TEXT is rejected |
| 9 Dec 2026 | Own small WebSocket client (`WsClient.h`) instead of the arduinoWebSockets library | The library drops close reasons, which carry Gemini's error messages |
| 9 Dec 2026 | TLS checked against the core's built-in CA bundle | Nothing pinned to expire; costs about 70 KB of flash |
| 9 Dec 2026 | Bench power: 2x 18650 in series → Elegoo power module at the far end of the breadboard → 5 V rail; S3-Zero 5V fed through a 1N4007 | Parts on hand. The diode stops USB and battery feeding each other, so uploads need no rewiring ([power.md](power.md)) |
| 11 Dec 2026 | Partition scheme "Minimal SPIFFS" (1.9 MB app x2, 128 KB files) from Experiment 13 on | The web page pushed the sketch to 1.3 MB, over the default 1.2 MB; it also allows updates over Wi-Fi |
| 11 Dec 2026 | Wi-Fi, key and model saved in the board's flash (Preferences), entered on a setup page; no `secrets.h` after Experiment 12 | A fresh pickle can be set up from a phone |

## Open questions
1. Is 2 MB PSRAM enough for TLS + audio buffers + web server? (Experiments 03, 10, 13) So far: after 10 turns in 03, 230 KB heap (lowest 216 KB) and 1973 KB PSRAM still free.
2. Does the tiny ceramic antenna reach Wi-Fi well enough inside the shell? (01, 15)
3. Is the S3-Zero's LDO fine straight from a LiPo, or is a buck-boost needed? (14)
4. Which Gemini Live voice? The model is settled for now: `gemini-4-live` worked in 03, with first words in 450-550 ms. Pick the voice in 12.
10. ~~Flash budget~~ Answered in 13: Minimal SPIFFS. The sketch with audio, web page and Gemini is 1.3 MB of the 1.9 MB.
5. Triple tap: speak the address, repeat last answer, random fortune, or volume?
6. Settings page style: plain or pickle-themed?
7. Settings PIN on or off by default?
8. Enclosure: 3D-printed pickle, jar or plush?
9. Charging port: expose the TP4056's USB-C, the S3-Zero's, or both?
11. Final cell: one of the 18650s (2000 mAh, owned, works with the TP4056) instead of a LiPo? It's bigger: 18 × 65 mm. (14, 15)
