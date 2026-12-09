# Experiment 02: Gesture lab

**Goal:** find button timings that feel natural, and build a `Button` class that later experiments include unchanged.
**Parts:** one ESP32-S3-Zero and a USB-C data cable. No wiring: the BOOT button stands in for the pickle's button.

## Files
- `02-gesture-lab.ino`: the lab. It shows LED colours, logs presses and gestures, lets you change timings live, and runs drills.
- `Button.h`: the gesture recogniser. It is non-blocking and millis-based. Copy it unchanged into later experiments.

## Steps
1. Use the same board settings as Experiment 01. Upload `02-gesture-lab.ino`.
2. Open Serial Monitor at 115200 and set the line ending to **Newline**, so you can type commands.
3. Try each gesture in the table below and watch the LED and Serial.
4. Run a drill for each gesture: `drill tap`, `drill double`, `drill triple`, `drill hold`, `drill long 5`. Each long hold takes 10 s, so 5 tries is enough.
5. If a gesture feels wrong, change its timing (for example `gap 350` or `hold 250`) and run the drill again. Changes last until reset. Write the numbers you settle on in Results.

## Gestures
| Gesture | How | LED | Pickle meaning |
|---|---|---|---|
| Tap | Press under 0.3 s | White flash, 0.4 s after release | Interrupt the answer |
| Double tap | Two taps, gap under 0.4 s | Blue flash | Next personality |
| Triple tap | Three taps | Purple flash | Speak web address |
| Hold | Press over 0.3 s | Green breathing while held, yellow flash on release | Push-to-talk; release sends the question |
| Long hold | Keep holding | Red from 7 s, blinking red from 10 s | Warning at 7 s, power off at 10 s (simulated) |

Idle is dim green. While the button is down but the press isn't a hold yet, the LED is dim white.

## Commands
| Command | Does |
|---|---|
| `show` | Print current timings |
| `debounce 25`, `hold 300`, `gap 400`, `warn 7000`, `long 10000` | Change one timing, in ms |
| `drill <tap\|double\|triple\|hold\|long> [n]` | Score n tries of one gesture (default 20) |
| `stop` | End the drill |
| `help` | List commands |

## What you should see
```
    4.21    press   96 ms
    4.21    press  112 ms, after a 184 ms gap
    4.62  DOUBLE TAP   -> next personality
    7.05  HOLD START   -> listening...
    8.40    press 1650 ms
    8.40  HOLD END     -> send the question
```
Each `press` line shows how long the button was down, and the gap before it when it followed a tap. If contact bounce was filtered out, the line also says `N glitches filtered`. A gesture never fires twice from bounce, because the input must stay steady for 25 ms before it counts.

## Things to notice
- **A single tap is reported late.** It comes 0.4 s after release, because until then it could still become a double tap. That is too slow for stopping an answer (Experiment 11 aims for under 200 ms). The final firmware can stop playback on `justPressed()` instead, which fires as soon as the button goes down.
- **Recording can't wait for the hold.** A hold is only recognised at 0.3 s. To keep the first word, Experiment 08 should start recording on `justPressed()` and discard the recording if the press turns out to be a tap.
- **The 7 s warning limits questions.** Releasing between 7 and 10 s still counts as a question, but the red light and yawn arrive in the middle of a long question. Check whether 7 s is enough to ask something.
- **Bounce on this button.** Watch the glitch counts. If you never see any, try `debounce 10` for a quicker response.

## Results (fill in)
- [ ] Tap drill: __/20
- [ ] Double tap drill: __/20
- [ ] Triple tap drill: __/20
- [ ] Hold drill: __/20
- [ ] Long hold drill: __/5
- [ ] Glitches seen per press (typical):
- [ ] Final timings: debounce __ ms, hold __ ms, gap __ ms, warn __ s, long __ s
- [ ] Is the 0.4 s delay on a single tap acceptable, or should it act on the press?
- [ ] Is 7 s long enough for a question?

## Next
Experiment 03: Gemini text chat. Get a Gemini API key from Google AI Studio first.
