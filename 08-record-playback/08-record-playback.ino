// Mystic Pickle - Experiment 08: record and play back (push-to-talk)
// Board: Waveshare ESP32-S3-Zero, USB CDC On Boot = Enabled, PSRAM = Enabled.
// Wiring (see README.md): mic on GPIO7/8/9, amp on GPIO4/5/6, push button from GPIO1 to GND.
//
// Hold the button: record. Let go: hear it. A quick tap plays the last recording again.
// BOOT tap: next volume step.
// Serial Monitor: 115200 baud, line ending "Newline". Type "help" for commands.

#include <ESP_I2S.h>

const uint8_t LED_PIN  = 21;  // onboard WS2812
const uint8_t BOOT_KEY = 0;
const uint8_t TALK_KEY = 1;
const int8_t  MIC_SCK = 7, MIC_WS = 8, MIC_SD = 9;
const int8_t  AMP_BCLK = 4, AMP_LRC = 5, AMP_DIN = 6;

const uint32_t RATE = 16000;               // both ways, so nothing needs resampling
const size_t BLOCK = 256;                  // 16 ms
const size_t PRE_BLOCKS = 12;              // 192 ms kept from before the press
const size_t MAX_SAMPLES = RATE * 10;      // 10 s, 320 KB of PSRAM
const uint32_t TAP_MS = 300;
const float HP_R = 0.961f;                 // one-pole high-pass, about 100 Hz

const uint8_t VOLUMES[] = {5, 10, 20, 40, 70, 100};  // percent of full scale
const int N_VOLUMES = sizeof(VOLUMES);
int volumeIndex = 3;
int gainStep = 5;          // 1 to 5: 0 to 24 dB. g5 was best in Experiment 07.
bool highPass = true;
bool usePreRoll = true;
bool boost = true;         // turn quiet recordings up for playback

I2SClass mic(I2S_NUM_0);
I2SClass amp(I2S_NUM_1);

// A key to GND. Reacts to a press at once; a release has to hold for 30 ms.
struct Key {
  uint8_t pin;
  bool down = false;
  uint32_t lastLow = 0;
  void begin() { pinMode(pin, INPUT_PULLUP); }
  bool update() {  // true when `down` has just changed
    bool low = digitalRead(pin) == LOW;
    if (low) lastLow = millis();
    bool next = low || (down && millis() - lastLow < 30);
    if (next == down) return false;
    down = next;
    return true;
  }
};
Key talk{TALK_KEY}, boot{BOOT_KEY};

int16_t *take = nullptr, *last = nullptr;  // being recorded, and the one that plays
size_t takeLen = 0, lastLen = 0;
static int16_t preRoll[PRE_BLOCKS][BLOCK];
size_t preNext = 0, preCount = 0;
bool recording = false;
uint32_t pressedAt = 0, clipped = 0;
bool brownedOut = false;

static int32_t raw[BLOCK];
float hpIn = 0, hpOut = 0;

void led(uint8_t r, uint8_t g, uint8_t b) { rgbLedWrite(LED_PIN, r, g, b); }

void showIdle() {
  if (brownedOut) led(20, 0, 20);  // purple: the last restart was a power dip
  else            led(0, 4, 0);
}

void fail(const char *why) {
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

float toDb(float v) { return v < 1 ? -90.3f : 20 * log10f(v / 32768.0f); }

float rmsOf(const int16_t *s, size_t n) {
  float squares = 0;
  for (size_t i = 0; i < n; i++) squares += (float)s[i] * s[i];
  return sqrtf(squares / n);
}

// One block from the mic, filtered and with the gain applied.
bool readMic(int16_t *out) {
  if (mic.readBytes((char *)raw, sizeof(raw)) != sizeof(raw)) return false;
  const float gain = 1 << (gainStep - 1);
  for (size_t i = 0; i < BLOCK; i++) {
    float x = (raw[i] >> 8) / 256.0f;  // the mic's 24 bits, full scale 32768
    hpOut = x - hpIn + HP_R * hpOut;
    hpIn = x;
    float y = (highPass ? hpOut : x) * gain;
    if (y > 32767) { y = 32767; clipped++; }
    if (y < -32768) { y = -32768; clipped++; }
    out[i] = (int16_t)y;
  }
  return true;
}

// Throws away what piled up while the speaker was playing, so it is not recorded.
void drainMic() {
  int16_t block[BLOCK];
  for (int i = 0; i < 8; i++) readMic(block);
  preNext = preCount = 0;
}

void writeStereo(const int16_t *mono, size_t n) {
  static int16_t stereo[2 * BLOCK];
  for (size_t i = 0; i < n; i++) stereo[2 * i] = stereo[2 * i + 1] = mono[i];
  amp.write((const uint8_t *)stereo, n * 4);
}

void silence(uint32_t ms) {
  static const int16_t zero[BLOCK] = {0};
  for (uint32_t left = RATE * ms / 1000; left > 0;) {
    uint32_t n = min<uint32_t>(BLOCK, left);
    writeStereo(zero, n);
    left -= n;
  }
}

void playLast() {
  if (!lastLen) {
    Serial.println("Nothing recorded yet: hold the button and talk.");
    return;
  }
  int peak = 1;
  for (size_t i = 0; i < lastLen; i++) peak = max(peak, abs((int)last[i]));
  const float up = boost ? constrain(29000.0f / peak, 1.0f, 8.0f) : 1.0f;
  const float scale = up * VOLUMES[volumeIndex] / 100;
  const size_t fade = min<size_t>(RATE / 100, lastLen / 2);

  Serial.printf("Playing %.1f s at %d%%, boosted %.1fx\n", (float)lastLen / RATE, VOLUMES[volumeIndex], up);
  led(0, 0, 30);
  int16_t block[BLOCK];
  bool stopped = false;
  for (size_t done = 0; done < lastLen && !stopped;) {
    size_t n = min(BLOCK, lastLen - done);
    for (size_t i = 0; i < n; i++, done++) {
      float edge = min(1.0f, min(done, lastLen - 1 - done) / (float)fade);
      block[i] = (int16_t)constrain(last[done] * scale * edge, -32768.0f, 32767.0f);
    }
    writeStereo(block, n);
    stopped = talk.update() && talk.down;  // a new press stops it
  }
  if (!stopped) silence(100);  // pushes the end of the sound out of the DMA buffers
  drainMic();
  showIdle();
}

void startRecording() {
  recording = true;
  brownedOut = false;
  pressedAt = millis();
  takeLen = 0;
  clipped = 0;
  if (usePreRoll) {
    for (size_t i = 0; i < preCount; i++, takeLen += BLOCK) {  // oldest first
      size_t slot = (preNext + PRE_BLOCKS - preCount + i) % PRE_BLOCKS;
      memcpy(take + takeLen, preRoll[slot], sizeof(preRoll[slot]));
    }
  }
  led(40, 0, 0);
}

void stopRecording() {
  recording = false;
  preNext = preCount = 0;
  if (millis() - pressedAt < TAP_MS) {  // a tap: keep the old recording and play it
    playLast();
    return;
  }
  int16_t *swap = last;
  last = take;
  take = swap;
  lastLen = takeLen;

  int peak = 0;
  for (size_t i = 0; i < lastLen; i++) peak = max(peak, abs((int)last[i]));
  Serial.printf("Recorded %.1f s: level %.1f dB, peak %.1f dB%s\n", (float)lastLen / RATE,
                toDb(rmsOf(last, lastLen)), toDb(peak), clipped ? ", CLIPPED" : "");
  playLast();
}

// Plays a tone and listens at the same time: do both I2S ports run together, and how much does the mic hear?
void echoTest() {
  int16_t block[BLOCK], tone[BLOCK];
  float quiet = 0, loud = 0, phase = 0;
  const int blocks = 60, skip = 12;  // about 1 s each way; skip while things settle
  Serial.println("Echo test: stay quiet...");
  drainMic();
  for (int i = 0; i < blocks; i++) {
    readMic(block);
    if (i >= skip) quiet += sq(rmsOf(block, BLOCK));
  }
  const float level = 32767.0f * VOLUMES[volumeIndex] / 100;
  uint32_t t0 = millis();
  led(0, 0, 30);
  for (int i = 0; i < blocks; i++) {
    for (size_t j = 0; j < BLOCK; j++) {
      float edge = i == 0 ? (float)j / BLOCK : (i == blocks - 1 ? 1 - (float)j / BLOCK : 1);
      tone[j] = (int16_t)(level * edge * sinf(phase));
      phase += TWO_PI * 440 / RATE;
      if (phase > TWO_PI) phase -= TWO_PI;
    }
    writeStereo(tone, BLOCK);
    readMic(block);
    if (i >= skip) loud += sq(rmsOf(block, BLOCK));
  }
  uint32_t took = millis() - t0;
  silence(100);
  drainMic();
  showIdle();
  Serial.printf("  mic while quiet:    %6.1f dB\n  mic during a tone:  %6.1f dB (volume %d%%)\n",
                toDb(sqrtf(quiet / (blocks - skip))), toDb(sqrtf(loud / (blocks - skip))), VOLUMES[volumeIndex]);
  Serial.printf("  %lu ms for %lu ms of audio\n", (unsigned long)took, (unsigned long)(blocks * BLOCK * 1000 / RATE));
}

void setVolume(int i) {
  volumeIndex = constrain(i, 0, N_VOLUMES - 1);
  Serial.printf("Volume %d of %d: %d%%\n", volumeIndex + 1, N_VOLUMES, VOLUMES[volumeIndex]);
}

void printStatus() {
  Serial.printf("Volume %d%%, mic gain g%d, high-pass %s, pre-roll %s, boost %s, last recording %.1f s\n",
                VOLUMES[volumeIndex], gainStep, highPass ? "on" : "off", usePreRoll ? "on" : "off",
                boost ? "on" : "off", (float)lastLen / RATE);
}

void printHelp() {
  Serial.println(
    "\nCommands:\n"
    "  p         play the last recording\n"
    "  v1 to v6  volume: 5, 10, 20, 40, 70, 100 %\n"
    "  g1 to g5  mic gain: 0, 6, 12, 18, 24 dB\n"
    "  h         high-pass filter on or off\n"
    "  r         pre-roll on or off\n"
    "  b         playback boost on or off\n"
    "  e         echo test: tone and mic together\n"
    "  s         settings\n"
    "  help      this list\n");
}

void handleCommand(const String &cmd) {
  if (cmd == "p") { playLast(); return; }
  if (cmd == "e") { echoTest(); return; }
  if (cmd.length() == 2 && cmd[0] == 'v' && cmd[1] >= '1' && cmd[1] <= '0' + N_VOLUMES) {
    setVolume(cmd[1] - '1');
    return;
  }
  if (cmd.length() == 2 && cmd[0] == 'g' && cmd[1] >= '1' && cmd[1] <= '5') gainStep = cmd[1] - '0';
  else if (cmd == "h") highPass = !highPass;
  else if (cmd == "r") usePreRoll = !usePreRoll;
  else if (cmd == "b") boost = !boost;
  else if (cmd != "s") { printHelp(); return; }
  printStatus();
}

void setup() {
  Serial.begin(115200);
  talk.begin();
  boot.begin();
  brownedOut = esp_reset_reason() == ESP_RST_BROWNOUT;
  led(0, 0, 0);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);  // let the Serial Monitor attach

  Serial.println("\n=== Mystic Pickle: record and play back ===");
  if (brownedOut) Serial.println("The last restart was a BROWNOUT: the power dipped. Use less volume.");

  take = (int16_t *)ps_malloc(MAX_SAMPLES * sizeof(int16_t));
  last = (int16_t *)ps_malloc(MAX_SAMPLES * sizeof(int16_t));
  if (!take || !last) fail("No PSRAM: set PSRAM to Enabled in the Tools menu and upload again.");

  mic.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  if (!mic.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    fail("The mic's I2S port failed to start.");
  }
  amp.setPins(AMP_BCLK, AMP_LRC, AMP_DIN);
  if (!amp.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    fail("The amp's I2S port failed to start.");
  }
  drainMic();
  printStatus();
  printHelp();
  if (talk.update() && talk.down) Serial.println("The button reads as pressed: check its wiring.");
  showIdle();
}

void loop() {
  // The mic is read all the time, so the moment before a press is already in hand.
  static int16_t block[BLOCK];
  bool got = readMic(block);

  // Compared with what was last handled, so a press that stopped a playback still starts a recording.
  static bool wasDown = false;
  talk.update();
  if (talk.down != wasDown) {
    wasDown = talk.down;
    if (wasDown) {
      startRecording();
    } else if (recording) {
      stopRecording();
      return;  // `block` is from before the playback: keep it out of the pre-roll
    }
  }
  if (got) {
    if (recording) {
      if (takeLen + BLOCK <= MAX_SAMPLES) {
        memcpy(take + takeLen, block, sizeof(block));
        takeLen += BLOCK;
      } else {
        Serial.println("10 s: full.");
        stopRecording();
        return;
      }
    } else {
      memcpy(preRoll[preNext], block, sizeof(block));
      preNext = (preNext + 1) % PRE_BLOCKS;
      if (preCount < PRE_BLOCKS) preCount++;
    }
  }

  if (boot.update() && boot.down) {
    brownedOut = false;
    setVolume((volumeIndex + 1) % N_VOLUMES);
    playLast();
  }

  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line.trim();
      if (line.length() && !recording) handleCommand(line);
      line = "";
    } else if (line.length() < 16) {
      line += c;
    }
  }
}
