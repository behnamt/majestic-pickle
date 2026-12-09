# Experiment 03: Gemini text chat

**Goal:** talk to Gemini Live from the S3-Zero. It opens a secure WebSocket, starts a session and holds a 10-question conversation while memory stays steady.
**Parts:** one ESP32-S3-Zero, a USB-C data cable, 2.4 GHz Wi-Fi and a Gemini API key. No wiring.

## A change from the plan
The plan asked Gemini for text replies (`responseModalities: TEXT`). Gemini Live's conversational models now only reply in audio and reject TEXT. So this sketch asks for **AUDIO plus a transcript** (`outputAudioTranscription`), prints the transcript, and counts the audio before discarding it. That audio is exactly what Experiment 10 will play, so this experiment also measures its size and timing early.

## Files
- `03-gemini-text-chat.ino`: connects, chats, and prints timing and memory after each answer.
- `WsClient.h`: a small WebSocket client over TLS, to copy unchanged into Experiments 09 and 10. The common Arduino WebSocket library throws away the server's close reason, which is the only explanation Gemini gives for a bad model ID or request.
- `secrets.example.h`: copy it to `secrets.h`, which git ignores.

## Before you start
1. Create an API key at [aistudio.google.com/apikey](https://aistudio.google.com/apikey).
2. Pick a Live model from the model list in AI Studio. On 9 Dec 2026 Google's docs recommend `gemini-4-live`; `gemini-3.8-live` is the older stable one.
3. In Library Manager, install **ArduinoJson** (version 7).
4. Copy `secrets.example.h` to `secrets.h` in this folder and fill in the Wi-Fi name, password, key and model. If the IDE doesn't show the new tab, reopen the sketch.

## Steps
1. Use the board settings from Experiment 01. PSRAM = Enabled matters here, because incoming messages are stored in PSRAM.
2. Upload, then open Serial Monitor at 115200 with line ending **Newline**.
3. Wait for `Gemini: ready`, then type a question and press Enter.
4. Ask 10 questions in a row. Include one that refers back to an earlier answer, to check the pickle remembers.
5. Try `/model wrong-name` to see how a bad model ID is reported, then `/model` back to the real one.

## What you should see
```
Wi-Fi: connected in 2140 ms, signal -58 dBm
Gemini: connecting, model gemini-4-live
Gemini: WebSocket open in 1310 ms
Gemini: ready, 1720 ms after starting to connect. Type a question.

You (1): what are you?
Pickle: I am the Mystic Pickle, brined in wisdom since before your grandmother's jar.
  turn 1: first words 910 ms, first audio 880 ms, done 4230 ms
  received 4.1 s of audio in 38 messages, 263 KB (largest message 9 KB)
  tokens: prompt 96, response 128, total 224
  memory after turn: heap 180 KB free (largest block 110 KB, lowest ever 150 KB), PSRAM 1990 KB free
```
The numbers above are made up, to show the layout. Yours are the result.

The LED is red when not connected, yellow while connecting, blinking yellow while an answer streams in, and dim green when ready.

## Commands
| Command | Does |
|---|---|
| any text | Ask it as a question |
| `/model [id]` | Show the model, or switch and reconnect |
| `/reconnect` | Start a fresh session |
| `/mem` | Print memory now |
| `/raw` | Show or hide the first 160 characters of every server message |
| `/help` | List commands |

## Things to notice
- **Memory:** compare the `after turn` lines from turn 1 to turn 10. Free heap and PSRAM should level off, not keep falling. `lowest ever` shows the tightest moment, usually the TLS handshake.
- **Latency:** `first words` is the time from sending to the first transcript text. Experiment 11 aims for under 2 s.
- **Audio size:** seconds of audio, message count and the largest message size tell Experiment 10 how big its buffers must be.
- **Flash:** this sketch already fills 86% of the default 1.3 MB app space, mostly with Wi-Fi, TLS and the certificate bundle. Audio, the settings page and OTA updates will need more room, so the partition scheme comes up in Experiment 06.
- **Sessions:** Gemini closes a connection after about 10 minutes and sends `goAway` shortly before. The next question then reconnects with a fresh session, and the pickle has forgotten the conversation.
- **Cost:** the audio is still generated and billed, even though this sketch throws it away.

## Troubleshooting
- **Wi-Fi failed:** the network must be 2.4 GHz. Check the name and password in `secrets.h`.
- **TLS connection failed:** no internet access, or the certificate check failed. The printed reason says which.
- **Handshake refused:** the reply status and body are printed. A wrong or disabled API key usually shows up here.
- **Connection closed with a reason:** the reason is Gemini's own message. If it mentions the model, check the ID in AI Studio.
- **Anything odd:** turn on `/raw` and copy the log.

## Results (fill in)
- [ ] 10 questions in a row without a disconnect? no disconnect
- [ ] Remembered an earlier answer? yes
- [ ] Memory after turn 1 vs turn 10 (heap, PSRAM): eap 230 KB free (largest block 183 KB, lowest ever 216 KB), PSRAM 1973 KB free
- [ ] Time from start to ready: 3583 ms after starting to connect.
- [ ] Typical time to first words: 450 ms to 550 ms
- [ ] Audio per answer, and largest message: 190KS
- [ ] Model IDs that worked, and any that failed: tested gemini-4-live worked

## Next
Experiment 04: soldering day (headers on one S3-Zero and one mic). It needs a soldering iron.
