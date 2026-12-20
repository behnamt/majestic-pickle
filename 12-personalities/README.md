# Experiment 12: Personalities and voices

**Goal:** double-tap the button and the pickle becomes someone else: a new voice, character, language and answer length, which introduces itself.
**Parts:** the same breadboard as [Experiment 10](../10-full-voice-loop/), nothing changed. `secrets.h` is copied from there (git ignores it).

## The personalities
They live in [data/personalities.json](data/personalities.json), which goes into the board's flash. Edit it freely.

| # | Name | Voice | Language | Sentences |
|---|---|---|---|---|
| 1 | Mystic Pickle | Charon | en-US | 3 |
| 2 | Grumpy Gherkin | Fenrir | en-US | 2 |
| 3 | Sunny Cucumber | Puck | en-US | 2 |
| 4 | Queen Dill (replaced the French Cornichon on 2026-12-20) | Kore | en-US | 2 |

Each entry has `name`, `prompt` (who it is), `voice` (a Gemini voice name), `language` (a code such as `en-GB`) and `sentences` (the longest answer). Up to 8. `gemini-4-live` offers over 2000 voices; the names above are the classic ones. Google's docs list the rest.

## Put the file on the board
Plug in USB, close the Serial Monitor, then:
```bash
cd 12-personalities
```
```bash
python3 upload_data.py
```
This uses the same tools as Experiment 06 and the same flash area, so it **replaces 06's clips**. If it cannot connect: hold BOOT, tap RESET, release BOOT, and run it again. Without the file the sketch still works, with one built-in personality.

## Upload and try
1. Upload `12-personalities.ino` as before (PSRAM **Enabled**; keep the partition scheme default and **Erase All Flash** disabled, or the file is wiped).
2. Serial Monitor at 115200, **Newline**. The personalities are listed at the start.
3. Ask a question, then **double-tap** the button (two quick taps, under half a second apart). It reconnects and the next personality says hello.
4. Switch through all four. Ask each the same question and compare.

| Do this | You get |
|---|---|
| Double-tap | The next personality (after the last, back to the first) |
| `/p` | List them. `*` marks the current one |
| `/p 3` | Switch to number 3 |
| `/p reload` | Read the file again (after `upload_data.py`) |
| Everything from [Experiment 11](../11-interrupt-latency/README.md) | `/pre`, `/cancel`, `/stats`, `/v`, `/g`, `/mute`, `/new`, ... |

## How it works
Voice and prompt are part of the session's setup, so a switch closes the connection and opens a new one (about 2 to 4 s). The new character starts a fresh conversation. Google's docs say `gemini-4-live` can change its system instruction mid-session, which could avoid the reconnect for prompt-only changes. This experiment measures the plain reconnect first.

The first tap of a double-tap also stops any talking, which is what a single tap does.

## If something goes wrong
| What you see | What to do |
|---|---|
| `Using the one built-in personality` | Run `upload_data.py`, then `/p reload` |
| `personalities.json: ...` | The JSON has a mistake: the message says where |
| Connection closed right after a switch | Copy the reason. A bad voice name or language code is the likely cause |
| The voice does not change | Check `/p`: is the voice column what you expect? |
| Double-tap does nothing | Tap faster, or switch with `/p 2` |

More in [Experiment 10](../10-full-voice-loop/README.md#if-something-goes-wrong).

## Results (fill in)
- [ ] Did the voice clearly change on each switch?
- [ ] Time to switch (`reconnected in` and the first sound):
- [ ] Did French work, and did it stay in French?
- [ ] Did each keep to its sentence limit and its character?
- [ ] Double-tap reliable? Any accidental switches?
- [ ] Voices you like, or want to try (add them to the file):

## Next
Experiment 13: a settings page, so this file can be edited from a phone.
