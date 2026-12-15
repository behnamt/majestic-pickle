# Experiment 13: Setup and settings page

**Goal:** a fresh pickle is set up from a phone in under 2 minutes, with nothing on the computer: Wi-Fi, API key, model, volume and personalities, plus firmware updates.
**Parts:** the same breadboard as [Experiment 10](../10-full-voice-loop/), nothing changed. There is no `secrets.h` any more: the settings are saved on the board.

## One change in the IDE first
This sketch is 1.3 MB, too big for the default partition scheme (1.2 MB). In the Tools menu set **Partition Scheme** to **Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)**. It leaves room for two copies of the program (needed for updates over Wi-Fi) and a small file area, plenty for the personalities. This answers [open question 10](../docs/decisions.md).

Changing the scheme erases the file area, so Experiment 06's clips are gone. Re-upload them with the default scheme if you ever want them.

## Upload and set up
1. Switch the module **on** and upload `13-settings-page.ino` over USB (PSRAM **Enabled**, Partition Scheme as above). Open the Serial Monitor at 115200.
2. A new board has no Wi-Fi saved, so it starts its own network. The monitor says `Setup mode`. To start over later: type `/factory`.
3. **Step 1, Wi-Fi.** On a phone, join the Wi-Fi **MysticPickle-setup** (no password). The settings page opens by itself; if not, open `http://192.168.4.1`. Only the Wi-Fi form is shown, because this network has no internet: there is no way to fetch a Gemini key from it. Choose your home Wi-Fi (2.4 GHz), enter its password, tap **Save and restart**.
4. The pickle restarts and joins your Wi-Fi. Join the same Wi-Fi on the phone (it has internet again) and open **http://mysticpickle.local** (or the address the monitor prints; `/web` prints it again).
5. **Step 2, Gemini.** The page now opens on a highlighted Gemini section with a link to [aistudio.google.com/apikey](https://aistudio.google.com/apikey). Get a key there, paste it, check the model, tap **Save and connect**. If Gemini refuses, the page says why. No restart needed.
6. Hold the button and talk, as in Experiment 10.

Time yourself from step 3 to the first answer.

## The page
| Section | Does |
|---|---|
| Status | Network, address, signal, whether Gemini is connected, model, current personality, memory, build time |
| Wi-Fi | Network and password. A blank password keeps the saved one. Saving restarts the pickle |
| Gemini | API key and model. Saving connects at once. A blank key keeps the saved one. Shows the reason when Gemini refuses |
| Volume | A slider, applied at once and saved |
| Personalities | The JSON list from Experiment 12. **Save**, then **Try** next to a name: the pickle switches and says hello. A mistake in the JSON is reported and nothing is saved |
| Firmware update | Choose a `.bin` file, the pickle installs it and restarts |

A fresh pickle starts with the four personalities from Experiment 12. The saved list lives in flash and survives updates.

### Updating the firmware
In the Arduino IDE choose **Sketch, Export Compiled Binary**. Upload the file ending `.ino.bin` in the sketch's `build` folder, not the one named `with_bootloader`. With `arduino-cli`:
```bash
arduino-cli compile --export-binaries --fqbn esp32:esp32:waveshare_esp32_s3_zero:PSRAM=enabled,PartitionScheme=min_spiffs 13-settings-page
```

## Serial commands
`/web` shows the page's address, `/factory` erases everything and returns to setup mode. The rest are as in [Experiment 12](../12-personalities/README.md).

## Things to know
- **No password on the page.** Anyone on your Wi-Fi who opens `mysticpickle.local` can change settings, and during setup the open network `MysticPickle-setup` sends the Wi-Fi password and key unencrypted to the pickle. The page never shows the saved password or key back. A PIN is [open question 7](../docs/decisions.md).
- **The auto-off setting** from the plan waits for Experiment 14: there is nothing to switch off until the battery circuit exists.
- **While the page is open** the board does both jobs on one core. Watch whether a voice stutters while you move the volume slider or load the page.

## If something goes wrong
| What you see | What to do |
|---|---|
| The page does not open by itself | Open `http://192.168.4.1`. Some phones need "stay connected" tapped, since this network has no internet |
| Wi-Fi saved but it falls back to setup mode | Wrong password, or a 5 GHz network. Join the setup network again |
| `mysticpickle.local` does not load | Use the IP address the monitor prints. Some Android phones lack `.local` support |
| `No Gemini API key yet` | Add the key on the page (step 2) |
| Page says "Not connected: ..." under the key | That is Gemini's own reason: usually a wrong key or model |
| Update says failed | Use the `.ino.bin` file built with this Partition Scheme |
| Anything odd | `/factory` and set it up again |

## Results (fill in)
- [ ] Time from joining MysticPickle-setup to the first spoken answer (including getting the key):
- [ ] Did the page open by itself? On which phone:
- [ ] Did `mysticpickle.local` work?
- [ ] Edited a personality and heard it with Try?
- [ ] Any voice stutter while using the page?
- [ ] Firmware update worked? Time it took:
- [ ] Memory after the page has been used (Status):

## Next
Experiment 14: battery and true power-off. It needs a soldering iron and the parts listed in the [plan](../docs/experiment-plan.md#14-battery-and-true-power-off).
