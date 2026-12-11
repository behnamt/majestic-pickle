// Mystic Pickle - Experiment 06: voice clips from flash
// Board: Waveshare ESP32-S3-Zero, USB CDC On Boot = Enabled, default partition scheme.
// Wiring is the same as Experiment 05: GPIO4 = BCLK, GPIO5 = LRC, GPIO6 = DIN of the MAX98357A.
// Put the clips on the board first: python3 upload_clips.py (see README.md).
//
// BOOT tap: next clip. BOOT hold: next volume step.
// Serial Monitor: 115200 baud, line ending "Newline". Type "help" for commands.

#include <ESP_I2S.h>
#include <LittleFS.h>
#include "Button.h"
#include "Wav.h"

const uint8_t LED_PIN    = 21;  // onboard WS2812
const uint8_t BUTTON_PIN = 0;   // BOOT button, LOW when pressed
const int8_t  AMP_BCLK = 4, AMP_LRC = 5, AMP_DIN = 6;

const uint8_t VOLUMES[] = {5, 10, 20, 40, 70, 100};  // percent of full scale
const int N_VOLUMES = sizeof(VOLUMES);
int volumeIndex = 2;

const int MAX_CLIPS = 12;
String clips[MAX_CLIPS];  // paths, sorted by name
int nClips = 0;
int nextClip = 0;

const uint32_t START_RATE = 24000;
uint32_t currentRate = START_RATE;

I2SClass i2s;
Button button(BUTTON_PIN);
bool brownedOut = false;  // the last restart was a power dip

void led(uint8_t r, uint8_t g, uint8_t b) { rgbLedWrite(LED_PIN, r, g, b); }

void showIdle() {
  if (brownedOut) led(40, 0, 0);  // red until the next press
  else            led(0, 4, 0);
}

void fail(const char *why) {  // blink red for ever, repeating the reason
  while (true) {
    Serial.println(why);
    for (int i = 0; i < 5; i++) {
      led(40, 0, 0);
      delay(200);
      led(0, 0, 0);
      delay(200);
    }
  }
}

void silence(uint32_t ms) {
  static const int16_t zero[2 * 240] = {0};
  for (uint32_t left = currentRate * ms / 1000; left > 0;) {
    uint32_t n = min<uint32_t>(240, left);
    i2s.write((const uint8_t *)zero, n * 4);
    left -= n;
  }
}

void findClips() {
  File dir = LittleFS.open("/");
  for (File f = dir.openNextFile(); f && nClips < MAX_CLIPS; f = dir.openNextFile()) {
    String path = f.path();
    if (!path.endsWith(".wav")) continue;
    int i = nClips++;
    for (; i > 0 && clips[i - 1] > path; i--) clips[i] = clips[i - 1];  // keep them sorted
    clips[i] = path;
  }
}

void listClips() {
  float total = 0;
  Serial.println();
  for (int i = 0; i < nClips; i++) {
    File f = LittleFS.open(clips[i]);
    WavInfo wav;
    if (!f || !readWavHeader(f, wav)) {
      Serial.printf("  %2d  %-22s not a 16-bit mono WAV\n", i + 1, clips[i].c_str() + 1);
      continue;
    }
    float seconds = wav.dataBytes / 2.0f / wav.rate;
    total += seconds;
    Serial.printf("  %2d  %-22s %5.2f s  %lu Hz\n", i + 1, clips[i].c_str() + 1, seconds, (unsigned long)wav.rate);
  }
  size_t size = LittleFS.totalBytes(), used = LittleFS.usedBytes();
  Serial.printf("Clips: %.1f s. Flash for files: %u of %u KB used.\n", total, (unsigned)(used / 1024), (unsigned)(size / 1024));
  Serial.printf("Room for about %u s more at 24 kHz, %u s at 16 kHz.\n",
                (unsigned)((size - used) / 48000), (unsigned)((size - used) / 32000));
}

// Streams one clip from flash. The mono sample goes to both channels, as in Experiment 05.
void playClip(int index) {
  File f = LittleFS.open(clips[index]);
  WavInfo wav;
  if (!f || !readWavHeader(f, wav)) {
    Serial.printf("Cannot play %s: not a 16-bit mono WAV.\n", clips[index].c_str());
    return;
  }
  if (wav.rate != currentRate) {
    if (!i2s.configureTX(wav.rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
      Serial.printf("I2S refused %lu Hz.\n", (unsigned long)wav.rate);
      return;
    }
    currentRate = wav.rate;
  }

  Serial.printf("Playing %s at %d%%\n", clips[index].c_str() + 1, VOLUMES[volumeIndex]);
  led(0, 0, 30);
  static int16_t mono[480], stereo[2 * 480];
  uint32_t slowest = 0;  // longest single flash read, in microseconds
  for (uint32_t left = wav.dataBytes; left > 0;) {
    uint32_t t0 = micros();
    size_t got = f.read((uint8_t *)mono, min<uint32_t>(sizeof(mono), left));
    slowest = max<uint32_t>(slowest, micros() - t0);
    if (got < 2) break;
    for (size_t i = 0; i < got / 2; i++) {
      stereo[2 * i] = stereo[2 * i + 1] = (int16_t)((int32_t)mono[i] * VOLUMES[volumeIndex] / 100);
    }
    i2s.write((uint8_t *)stereo, (got / 2) * 4);
    left -= got;
  }
  silence(100);  // pushes the last of the sound out of the DMA buffers
  Serial.printf("Slowest flash read: %lu us (a block lasts %lu us)\n",
                (unsigned long)slowest, (unsigned long)(480UL * 1000000UL / wav.rate));
  showIdle();
}

void playNext() {
  playClip(nextClip);
  nextClip = (nextClip + 1) % nClips;
}

void setVolume(int i) {
  volumeIndex = constrain(i, 0, N_VOLUMES - 1);
  Serial.printf("Volume %d of %d: %d%%\n", volumeIndex + 1, N_VOLUMES, VOLUMES[volumeIndex]);
}

void printHelp() {
  Serial.println(
    "\nCommands:\n"
    "  1, 2 ... play that clip\n"
    "  a        play all clips\n"
    "  l        list clips and flash space\n"
    "  v1 to v6 volume: 5, 10, 20, 40, 70, 100 %\n"
    "  help     this list\n");
}

void handleCommand(const String &cmd) {
  int n = cmd.toInt();
  if (cmd == "a") {
    for (int i = 0; i < nClips; i++) {
      playClip(i);
      delay(300);
    }
  } else if (cmd == "l") {
    listClips();
  } else if (cmd.length() == 2 && cmd[0] == 'v' && cmd[1] >= '1' && cmd[1] <= '0' + N_VOLUMES) {
    setVolume(cmd[1] - '1');
  } else if (n >= 1 && n <= nClips) {
    playClip(n - 1);
  } else {
    printHelp();
  }
}

void setup() {
  Serial.begin(115200);
  button.begin();
  brownedOut = esp_reset_reason() == ESP_RST_BROWNOUT;
  led(0, 0, 0);

  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);  // let the Serial Monitor attach

  Serial.println("\n=== Mystic Pickle: clips from flash ===");
  if (brownedOut) Serial.println("The last restart was a BROWNOUT: the power dipped. Use less volume.");

  if (!LittleFS.begin(false)) fail("No file system on the board. Run: python3 upload_clips.py");
  findClips();
  if (!nClips) fail("No .wav files on the board. Run: python3 upload_clips.py");

  i2s.setPins(AMP_BCLK, AMP_LRC, AMP_DIN);
  if (!i2s.begin(I2S_MODE_STD, START_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    fail("I2S failed to start.");
  }
  listClips();
  printHelp();
  playNext();  // the wake chime
}

void loop() {
  switch (button.update()) {
    case ButtonEvent::Tap:
    case ButtonEvent::DoubleTap:
    case ButtonEvent::TripleTap:
      brownedOut = false;
      playNext();
      break;
    case ButtonEvent::HoldStart:
      brownedOut = false;
      setVolume((volumeIndex + 1) % N_VOLUMES);
      playClip(0);
      break;
    default:
      break;
  }

  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line.trim();
      if (line.length()) handleCommand(line);
      line = "";
    } else if (line.length() < 16) {
      line += c;
    }
  }
  delay(2);
}
