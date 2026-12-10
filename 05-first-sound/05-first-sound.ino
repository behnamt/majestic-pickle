// Mystic Pickle - Experiment 05: first sound
// Board: Waveshare ESP32-S3-Zero, USB CDC On Boot = Enabled.
// Wiring (see README.md): GPIO4 = BCLK, GPIO5 = LRC, GPIO6 = DIN of the MAX98357A.
//
// BOOT tap: chime, then a 440 Hz tone. BOOT hold: next volume step.
// Serial Monitor: 115200 baud, line ending "Newline". Type "help" for commands.

#include <ESP_I2S.h>
#include "Button.h"

const uint8_t LED_PIN    = 21;  // onboard WS2812
const uint8_t BUTTON_PIN = 0;   // BOOT button, LOW when pressed
const int8_t  AMP_BCLK = 4, AMP_LRC = 5, AMP_DIN = 6;

const uint32_t RATE = 24000;  // Gemini's output rate

// Percent of full scale. Starts quiet; the top step can pull more than the power module gives.
const uint8_t VOLUMES[] = {5, 10, 20, 40, 70, 100};
const int N_VOLUMES = sizeof(VOLUMES);
int volumeIndex = 1;

I2SClass i2s;
Button button(BUTTON_PIN);
bool brownedOut = false;  // the last restart was a power dip

void led(uint8_t r, uint8_t g, uint8_t b) { rgbLedWrite(LED_PIN, r, g, b); }

void showIdle() {
  if (brownedOut) led(40, 0, 0);  // red until the next press
  else            led(0, 4, 0);
}

// One note with a 10 ms fade at each end, so it starts and stops without a click.
// The same sample goes to both channels: the amp mixes left and right by default.
void tone16(float hz, uint32_t ms) {
  static int16_t buf[2 * 240];
  const uint32_t total = RATE * ms / 1000, fade = RATE / 100;
  const float amp = 32767.0f * VOLUMES[volumeIndex] / 100;
  float phase = 0;
  for (uint32_t done = 0; done < total;) {
    uint32_t n = min<uint32_t>(240, total - done);
    for (uint32_t i = 0; i < n; i++, done++) {
      float gain = min(1.0f, min(done, total - 1 - done) / (float)fade);
      int16_t s = (int16_t)(amp * gain * sinf(phase));
      buf[2 * i] = buf[2 * i + 1] = s;
      phase += TWO_PI * hz / RATE;
      if (phase > TWO_PI) phase -= TWO_PI;
    }
    i2s.write((uint8_t *)buf, n * 4);
  }
}

void silence(uint32_t ms) {
  static const int16_t zero[2 * 240] = {0};
  for (uint32_t left = RATE * ms / 1000; left > 0;) {
    uint32_t n = min<uint32_t>(240, left);
    i2s.write((const uint8_t *)zero, n * 4);
    left -= n;
  }
}

void chime() {  // C5, E5, G5, C6 rising
  tone16(523.25f, 120);
  tone16(659.25f, 120);
  tone16(783.99f, 120);
  tone16(1046.50f, 300);
}

void play(bool withChime, uint32_t toneMs) {
  led(0, 0, 30);
  Serial.printf("Playing at %d%%\n", VOLUMES[volumeIndex]);
  if (withChime) {
    chime();
    silence(150);
  }
  if (toneMs) tone16(440.0f, toneMs);
  silence(100);  // pushes the last of the sound out of the DMA buffers
  showIdle();
}

void setVolume(int i) {
  volumeIndex = constrain(i, 0, N_VOLUMES - 1);
  Serial.printf("Volume %d of %d: %d%%\n", volumeIndex + 1, N_VOLUMES, VOLUMES[volumeIndex]);
}

void printHelp() {
  Serial.println(
    "\nCommands:\n"
    "  c        chime\n"
    "  t        440 Hz tone, 2 s\n"
    "  1 to 6   volume: 5, 10, 20, 40, 70, 100 %\n"
    "  f        stress test: 5 s tone at 100 % (loud!)\n"
    "  help     this list\n");
}

void handleCommand(const String &cmd) {
  if (cmd == "c") {
    play(true, 0);
  } else if (cmd == "t") {
    play(false, 2000);
  } else if (cmd == "f") {
    int old = volumeIndex;
    setVolume(N_VOLUMES - 1);
    play(false, 5000);
    Serial.println("Still running: no reset at full volume.");
    setVolume(old);
  } else if (cmd.length() == 1 && cmd[0] >= '1' && cmd[0] <= '0' + N_VOLUMES) {
    setVolume(cmd[0] - '1');
    play(false, 500);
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

  Serial.println("\n=== Mystic Pickle: first sound ===");
  if (brownedOut) Serial.println("The last restart was a BROWNOUT: the power dipped. Use less volume.");

  i2s.setPins(AMP_BCLK, AMP_LRC, AMP_DIN);
  if (!i2s.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("I2S failed to start.");
    while (true) {
      led(40, 0, 0);
      delay(200);
      led(0, 0, 0);
      delay(200);
    }
  }
  printHelp();
  play(true, 0);
}

void loop() {
  switch (button.update()) {
    case ButtonEvent::Tap:
    case ButtonEvent::DoubleTap:
    case ButtonEvent::TripleTap:
      brownedOut = false;
      play(true, 1000);
      break;
    case ButtonEvent::HoldStart:
      brownedOut = false;
      setVolume((volumeIndex + 1) % N_VOLUMES);
      play(false, 400);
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
