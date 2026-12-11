# Experiment 11: Interrupt and latency

**Goal:** find where the delay between "you let go" and "the pickle speaks" goes, and check that a tap stops it quickly.
**Parts:** the same breadboard as [Experiment 10](../10-full-voice-loop/), nothing changed. `secrets.h` is copied from there (git ignores it).

## What is new
The sketch is Experiment 10 plus timing:

```
  turn 3, from the moment you let go: first words 620 ms, first audio 580 ms, first sound 790 ms
  reply 3.4 s of audio, whole answer received 2900 ms after you let go
  stopped: the speaker obeyed 25 ms after the press (the amp's own buffer adds a few more)
```
The numbers are made up, to show the layout.

- **first words / first audio:** when the reply's text and sound reached the board.
- **first sound:** when the speaker started. The gap from first audio is the pre-buffer, so `/pre` shows how much that costs.
- **stopped:** from the press to the speaker obeying a stop.

## Upload and try
Upload `11-interrupt-latency.ino` as before (PSRAM **Enabled**, Serial Monitor 115200, **Newline**).

1. Ask 10 short questions. Type `/stats` for best, average and worst time to first sound.
2. Try `/pre 100`, then `/pre 0`, and 5 more questions each. Is the delay smaller? Does the voice start to stutter?
3. Ask something long ("tell me a story"). **Tap** the button mid-answer, then do it again with a **hold**. Read the `stopped:` line.
4. Type `/cancel`, then repeat the tap while it is still *thinking* (before it speaks). Does the answer stop arriving? Does the next question still work? Type `/cancel` again to turn it off.

| Command | Does |
|---|---|
| `/pre 0` to `/pre 500` | Milliseconds of reply collected before playing (starts at 200) |
| `/cancel` | A tap while it is thinking also tells Gemini to stop (an experiment, off at first) |
| `/stats` | Best, average and worst time to first sound |
| `/v`, `/g`, `/mute`, `/new`, `/model`, `/mem`, `/raw`, `/help` | As in Experiment 10 |

## If something goes wrong
Same as [Experiment 10](../10-full-voice-loop/README.md#if-something-goes-wrong). If `/cancel` leads to a closed connection, copy the close reason: it says whether Gemini accepts that message.

## Results (fill in)
- [x] First sound after you let go: best / average / worst (`/stats`): best 701 ms, average 818 ms, worst 911 ms (pre-buffer 200 ms)
- [x] Under 2 s on home Wi-Fi?
- [ ] Where most of the time goes (words vs audio vs pre-buffer):
- [ ] `/pre 100` and `/pre 0`: faster? any stutter? all good
- [ ] A tap stops the sound within 200 ms? (`stopped:` line) stopped: the speaker obeyed 21 ms
- [ ] `/cancel`: did it stop the answer, and did the next question work?

## Next
Experiment 12: personalities and voices.
