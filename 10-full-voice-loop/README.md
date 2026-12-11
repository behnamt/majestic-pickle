# Experiment 10: Full voice loop

**Goal:** hold the button, ask, let go, and hear the pickle answer out loud.
**Parts:** the [Experiment 08](../08-record-playback/) breadboard with nothing changed, 2.4 GHz Wi-Fi and a Gemini API key.

## Experiment 09 is included
The plan had a text-only step first (09). It is built in here: the Serial Monitor shows what Gemini **heard** (`You:`) and what it **said** (`Pickle:`), and `/mute` turns the speaker off. If the voice misbehaves, mute it and check the text side by itself.

## Wiring
Same as [Experiment 08](../08-record-playback/README.md#wiring) ([drawing](../08-record-playback/wiring.png)).

## Upload and try
1. Check `secrets.h` is in this folder. It was copied from Experiment 03; otherwise copy `secrets.example.h` and fill it in. Git ignores it.
2. Switch the breadboard power module **on**, plug in USB.
3. Open `10-full-voice-loop.ino`, upload with the [usual settings](../README.md#toolchain) (PSRAM **Enabled**), Serial Monitor at 115200, line ending **Newline**.
4. Wait for `Gemini: ready`. **Hold** the button, ask something, let go.

```
Gemini: ready in 3100 ms. Hold the button and talk.

You:    What do pickles dream about?
Pickle: Of dill meadows and a jar with a view.
  turn 1: first audio 850 ms after you finished, 3.4 s of reply, 212 tokens
  sent 2.1 s of your voice, slowest send 12 ms, 0 bytes of mic audio lost
```
The numbers are made up, to show the layout.

| Do this | You get |
|---|---|
| Hold the button | It listens (LED red) |
| Let go | It thinks (blinking yellow), then talks (blue) |
| Tap while it talks | It stops |
| Hold while it talks | It stops and listens to you |
| Tap BOOT | Next volume step |
| Type a question | Answered like a spoken one |
| `/v 1` to `/v 7` | Volume: 5, 10, 20, 40, 70, 90, 100 % (starts at 6: 90%) |
| `/g 1` to `/g 5` | Mic gain (starts at 5) |
| `/mute` | Speaker off or on |
| `/new` | Forget the conversation |
| `/model [id]`, `/mem`, `/raw`, `/help` | As in Experiment 03 |

## How it works
- The mic and speaker run on one core, Wi-Fi and Gemini on the other, with a buffer between (8 s for the mic, 21 s for the reply).
- Your voice is sent while you speak, in 100 ms pieces. Gemini's own voice detection is off: the button marks the start and end.
- A press under 300 ms counts as a tap and sends nothing.
- Gemini hangs up after **2 quiet minutes**. The LED turns dim amber and the next press reconnects, keeping what you say meanwhile. The conversation carries on (`sessionResumption`).

## If something goes wrong
| What you see | What to do |
|---|---|
| `connection closed, code ...` | The reason printed is Gemini's own. Copy it |
| No `You:` line, or the wrong words | Check the mic with [Experiment 07](../07-mic-level-meter/). Try `/g 4` or speak closer |
| Text appears but no sound | Module on? `/mute` not set? Try `/v 5` |
| Restarts, LED purple | The power dipped: use a lower volume |
| Voice stutters | Move closer to the router, note the signal strength |
| `mic audio lost` is not 0 | The network could not keep up: note it |
| Anything odd | Turn on `/raw` and copy the log |

## Results (fill in)
- [ ] Did the pickle answer out loud?
- [ ] Did `You:` match what you said?
- [ ] First audio after you finished:
- [ ] Any stutter, click or cut-off words?
- [ ] Tap and hold while it talks both stop it?
- [ ] After 2 quiet minutes, does it reconnect and still remember?
- [ ] Volume you preferred (starts at 90%):

## Next
Experiment 11: measure and trim the delay.
