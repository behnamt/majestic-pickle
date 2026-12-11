// Mystic Pickle - Experiment 07: mic level meter
// Board: Waveshare ESP32-S3-Zero, USB CDC On Boot = Enabled, PSRAM = Enabled.
// Wiring (see README.md): GPIO7 = SCK, GPIO8 = WS, GPIO9 = SD of the INMP441, L/R to GND, VDD to 3V3.
//
// The Serial Monitor shows a live loudness bar, and the LED goes from green to red with it.
// Serial Monitor: 115200 baud, line ending "Newline". Type "help" for commands.
// To hear what the mic hears: close the Serial Monitor and run python3 record.py

#include <ESP_I2S.h>

const uint8_t LED_PIN = 21;  // onboard WS2812
const int8_t  MIC_SCK = 7, MIC_WS = 8, MIC_SD = 9;

const uint32_t RATE = 16000;  // what Gemini takes in
const size_t BLOCK = 512;     // 32 ms
const uint32_t REC_SECONDS = 3;
const float HP_R = 0.961f;    // one-pole high-pass, about 100 Hz at 16 kHz

I2SClass i2s(I2S_NUM_0);  // port 1 is the amp's, from Experiment 08

int gainStep = 3;  // 1 to 5: 0, 6, 12, 18, 24 dB
bool highPass = true;
bool meterOn = true;

static int32_t raw[BLOCK];
float hpIn = 0, hpOut = 0;

struct Level {
  float rms, peak, offset;  // in 16-bit steps; offset is the average before the filter
  uint32_t clipped;
  bool allZero;
};

// Reads one block, filters it and applies the gain. Writes the 16-bit samples to out if given.
bool readBlock(Level &level, int16_t *out = nullptr) {
  if (i2s.readBytes((char *)raw, sizeof(raw)) != sizeof(raw)) return false;

  const float gain = 1 << (gainStep - 1);
  float sum = 0, squares = 0, peak = 0;
  level.clipped = 0;
  level.allZero = true;
  for (size_t i = 0; i < BLOCK; i++) {
    if (raw[i]) level.allZero = false;
    float x = (raw[i] >> 8) / 256.0f;  // the mic's 24 bits, scaled so full scale is 32768
    sum += x;
    hpOut = x - hpIn + HP_R * hpOut;  // always running, so switching it on does not thump
    hpIn = x;
    float y = (highPass ? hpOut : x) * gain;
    if (y > 32767) { y = 32767; level.clipped++; }
    if (y < -32768) { y = -32768; level.clipped++; }
    squares += y * y;
    peak = max(peak, fabsf(y));
    if (out) out[i] = (int16_t)y;
  }
  level.rms = sqrtf(squares / BLOCK);
  level.peak = peak;
  level.offset = sum / BLOCK;
  return true;
}

float toDb(float v) { return v < 1 ? -90.3f : 20 * log10f(v / 32768.0f); }  // dB below full scale

void led(uint8_t r, uint8_t g, uint8_t b) { rgbLedWrite(LED_PIN, r, g, b); }

void showLevel(float db) {  // -60 dB and below: faint green. -10 dB and above: red.
  float t = constrain((db + 60) / 50, 0.0f, 1.0f);
  led((uint8_t)(40 * t), (uint8_t)(2 + 30 * t * (1 - t)), 0);
}

void meter() {
  // Three blocks make one line, about ten a second.
  static float squares = 0, peak = 0, offset = 0;
  static uint32_t clipped = 0;
  static int blocks = 0;
  static bool allZero = true;
  Level level;
  if (!readBlock(level)) return;
  squares += level.rms * level.rms;
  peak = max(peak, level.peak);
  offset += level.offset;
  clipped += level.clipped;
  allZero = allZero && level.allZero;
  if (++blocks < 3) return;

  float db = toDb(sqrtf(squares / blocks));
  showLevel(db);
  char bar[41];
  int n = constrain((int)((db + 80) / 2), 0, 40);  // 2 dB a mark, from -80
  memset(bar, '#', n);
  memset(bar + n, ' ', 40 - n);
  bar[40] = 0;
  Serial.printf("%6.1f dB |%s| peak %6.1f  offset %5.0f%s%s\n", db, bar, toDb(peak), offset / blocks,
                clipped ? "  CLIPPED" : "", allZero ? "  ALL ZEROS: check SD, VDD and L/R" : "");
  squares = peak = offset = 0;
  clipped = 0;
  blocks = 0;
  allZero = true;
}

void measureNoise() {
  Serial.println("Stay quiet for 3 s...");
  bool wasOn = highPass;
  Level level;
  for (int i = 0; i < 15; i++) readBlock(level);  // half a second to let the room settle
  for (int pass = 0; pass < 2; pass++) {
    highPass = pass == 1;
    float squares = 0;
    int n = 0;
    for (int i = 0; i < 47; i++) {
      if (readBlock(level)) {
        squares += level.rms * level.rms;
        n++;
      }
    }
    Serial.printf("  noise floor %s the high-pass filter: %.1f dB\n", pass ? "with   " : "without",
                  toDb(sqrtf(squares / max(n, 1))));
  }
  highPass = wasOn;
}

// Records 3 s into PSRAM, then sends it as raw bytes for record.py to save.
void recordAndSend() {
  const size_t blocks = RATE * REC_SECONDS / BLOCK;
  const size_t bytes = blocks * BLOCK * sizeof(int16_t);
  int16_t *audio = (int16_t *)ps_malloc(bytes);
  if (!audio) {
    Serial.println("No PSRAM for the recording: enable PSRAM in the Tools menu.");
    return;
  }
  Serial.println("REC");
  led(0, 0, 40);
  Level level;
  for (int i = 0; i < 3; i++) readBlock(level);  // drop what was waiting in the buffers
  size_t done = 0;
  while (done < blocks && readBlock(level, audio + done * BLOCK)) done++;
  led(0, 4, 0);

  const size_t got = done * BLOCK * sizeof(int16_t);
  Serial.printf("PCM %u %lu\n", (unsigned)got, (unsigned long)RATE);
  const uint8_t *p = (const uint8_t *)audio;
  uint32_t lastProgress = millis();
  for (size_t sent = 0; sent < got && millis() - lastProgress < 2000;) {
    size_t n = Serial.write(p + sent, min<size_t>(512, got - sent));
    if (n) lastProgress = millis();
    else delay(2);
    sent += n;
  }
  Serial.println("\nEND");
  free(audio);
}

void printSettings() {
  Serial.printf("Gain %d of 5 (+%d dB), high-pass %s, meter %s\n", gainStep, 6 * (gainStep - 1),
                highPass ? "on" : "off", meterOn ? "on" : "off");
}

void printHelp() {
  Serial.println(
    "\nCommands:\n"
    "  g1 to g5  gain: 0, 6, 12, 18, 24 dB\n"
    "  h         high-pass filter on or off\n"
    "  n         measure the noise floor (3 s of quiet)\n"
    "  m         meter on or off\n"
    "  r         record 3 s and send it (for record.py)\n"
    "  help      this list\n");
}

void handleCommand(const String &cmd) {
  if (cmd == "r") {
    recordAndSend();
    return;
  }
  if (cmd == "n") {
    measureNoise();
    return;
  }
  if (cmd == "h") highPass = !highPass;
  else if (cmd == "m") meterOn = !meterOn;
  else if (cmd.length() == 2 && cmd[0] == 'g' && cmd[1] >= '1' && cmd[1] <= '5') gainStep = cmd[1] - '0';
  else {
    printHelp();
    return;
  }
  printSettings();
}

void setup() {
  Serial.begin(115200);
  led(0, 0, 0);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);  // let the Serial Monitor attach

  Serial.println("\n=== Mystic Pickle: mic level meter ===");
  i2s.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  if (!i2s.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    while (true) {
      Serial.println("I2S failed to start.");
      led(40, 0, 0);
      delay(500);
      led(0, 0, 0);
      delay(500);
    }
  }
  Level level;
  for (int i = 0; i < 8; i++) readBlock(level);  // the mic needs a moment to wake up
  printSettings();
  printHelp();
}

void loop() {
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
  if (meterOn) meter();
  else delay(10);
}
