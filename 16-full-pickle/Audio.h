// Audio.h - the pieces of Experiment 10 that run beside the network code:
// (Experiment 16: plus the optional amp shutdown on GPIO13.)
// a ring buffer, a mic task (which also watches the talk button) and a speaker task.
// Both tasks run on core 0, so a slow TLS write on core 1 never drops audio.

#pragma once
#include <Arduino.h>
#include <ESP_I2S.h>
#include <atomic>

const uint8_t TALK_KEY = 1;
const int8_t MIC_SCK = 7, MIC_WS = 8, MIC_SD = 9;
const int8_t AMP_BCLK = 4, AMP_LRC = 5, AMP_DIN = 6;

// Set to 1 once a wire runs from GPIO13 to the amp's SD pin: the amp is then switched off
// (SD LOW) after 1.5 s of silence, which saves a few mA and stops its hiss.
// Left at 0, GPIO13 is not touched and SD stays open (amp always on), as in Experiments 05-13.
#define USE_AMP_SD 0
const int8_t AMP_SD = 13;
const uint32_t AMP_IDLE_MS = 1500;

const uint32_t MIC_RATE = 16000;      // what Gemini wants
const uint32_t SPEAKER_RATE = 24000;  // what Gemini sends
const size_t MIC_BLOCK = 256;         // samples, 16 ms
const float HP_R = 0.961f;            // one-pole high-pass, about 100 Hz

// One writer task and one reader task, no locks. head and tail count all bytes
// ever written and read, so the size must be a power of two.
struct Ring {
  uint8_t *buf = nullptr;
  uint32_t size = 0;
  std::atomic<uint32_t> head{0}, tail{0};

  bool begin(uint32_t bytes) {
    size = bytes;
    buf = (uint8_t *)ps_malloc(bytes);
    return buf != nullptr;
  }
  uint32_t used() const { return head.load() - tail.load(); }

  // Writer. Takes as much as fits and says how much that was.
  uint32_t write(const void *data, uint32_t n) {
    n = min(n, size - used());
    uint32_t at = head.load() & (size - 1), first = min(n, size - at);
    memcpy(buf + at, data, first);
    memcpy(buf, (const uint8_t *)data + first, n - first);
    head += n;
    return n;
  }
  // Reader.
  uint32_t read(void *out, uint32_t n) {
    n = min(n, used());
    uint32_t at = tail.load() & (size - 1), first = min(n, size - at);
    memcpy(out, buf + at, first);
    memcpy((uint8_t *)out + first, buf, n - first);
    tail += n;
    return n;
  }
  // Reader. Drops everything before this position.
  void skipTo(uint32_t pos) {
    if ((int32_t)(pos - tail.load()) > 0) tail = pos;
  }
};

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

I2SClass mic(I2S_NUM_0);
I2SClass amp(I2S_NUM_1);
Ring micRing;      // mic task writes, loop() reads
Ring speakerRing;  // loop() writes, speaker task reads

// Where in micRing the button went down and came up, with a count of each,
// so a press is not missed while loop() is busy connecting.
std::atomic<uint32_t> presses{0}, releases{0}, pressPos{0}, releasePos{0}, releaseMs{0}, pressMs{0};
std::atomic<uint32_t> soundStartMs{0};  // when the speaker last began a reply (0: not since reset)
std::atomic<uint32_t> stoppedMs{0};     // when the speaker last obeyed a stop
std::atomic<uint32_t> prebufferMs{200}; // reply audio collected before it starts
std::atomic<uint32_t> micLost{0};  // bytes that did not fit

std::atomic<int> gainStep{5};          // 1 to 5: 0 to 24 dB. g5 was best in Experiment 07.
std::atomic<int> volumePercent{90};
std::atomic<bool> speaking{false};     // reply audio is going to the speaker
std::atomic<bool> flushWanted{false};
std::atomic<uint32_t> flushPos{0};

// What the mic delivered since the last takeMicStats(), measured before the gain.
struct MicStats {
  float squares = 0, peak = 0;             // after the high-pass, full scale 32768
  int32_t rawMin = INT32_MAX, rawMax = INT32_MIN;  // the mic's own 24-bit numbers
  uint32_t samples = 0, clipped = 0;

  void add(const MicStats &o) {
    squares += o.squares;
    peak = max(peak, o.peak);
    rawMin = min(rawMin, o.rawMin);
    rawMax = max(rawMax, o.rawMax);
    samples += o.samples;
    clipped += o.clipped;
  }
  static float db(float level) { return level < 0.01f ? -130.0f : 20 * log10f(level / 32768); }
  float rmsDb() const { return samples ? db(sqrtf(squares / samples)) : -130.0f; }
  float peakDb() const { return db(peak); }
  bool flat() const { return samples && rawMin == rawMax; }  // a live mic always has some noise
};
MicStats micStats;
portMUX_TYPE micStatsLock = portMUX_INITIALIZER_UNLOCKED;
int32_t micWords[8];                         // raw I2S words, copied when micGrab is set
std::atomic<bool> micGrab{false};
std::atomic<uint32_t> micReadErrors{0};      // the I2S port gave nothing
std::atomic<int> micSlot{0}, micSlotWanted{0};  // 0 left (L/R on GND), 1 right. Only /mic changes it.

MicStats takeMicStats() {
  portENTER_CRITICAL(&micStatsLock);
  MicStats s = micStats;
  micStats = MicStats();
  portEXIT_CRITICAL(&micStatsLock);
  return s;
}

bool beginMic(int slot) {
  mic.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  return mic.begin(I2S_MODE_STD, MIC_RATE, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO,
                   slot ? I2S_STD_SLOT_RIGHT : I2S_STD_SLOT_LEFT);
}

// Stops the reply now: everything queued so far is dropped.
void stopSpeaker() {
  flushPos = speakerRing.head.load();
  flushWanted = true;
}

void micTask(void *) {
  static int32_t raw[MIC_BLOCK];
  static int16_t block[MIC_BLOCK];
  float hpIn = 0, hpOut = 0;
  Key talk{TALK_KEY};
  talk.begin();

  while (true) {
    int slot = micSlotWanted.load();
    if (slot != micSlot.load()) {
      mic.end();
      if (!beginMic(slot)) micReadErrors++;
      micSlot = slot;
    }
    if (mic.readBytes((char *)raw, sizeof(raw)) != sizeof(raw)) {
      micReadErrors++;
      delay(1);
      continue;
    }
    const float gain = 1 << (gainStep.load() - 1);
    MicStats now;
    for (size_t i = 0; i < MIC_BLOCK; i++) {
      float x = (raw[i] >> 8) / 256.0f;  // the mic's 24 bits, full scale 32768
      hpOut = x - hpIn + HP_R * hpOut;
      hpIn = x;
      now.squares += hpOut * hpOut;
      now.peak = max(now.peak, fabsf(hpOut));
      now.rawMin = min<int32_t>(now.rawMin, raw[i] >> 8);
      now.rawMax = max<int32_t>(now.rawMax, raw[i] >> 8);
      if (fabsf(hpOut * gain) > 32767.0f) now.clipped++;
      block[i] = (int16_t)constrain(hpOut * gain, -32768.0f, 32767.0f);
    }
    now.samples = MIC_BLOCK;
    portENTER_CRITICAL(&micStatsLock);
    micStats.add(now);
    if (micGrab.load()) {
      memcpy(micWords, raw, sizeof(micWords));
      micGrab = false;  // last: it tells the reader the words are there
    }
    portEXIT_CRITICAL(&micStatsLock);
    if (talk.update()) {
      if (talk.down) {
        pressPos = micRing.head.load();
        pressMs = millis();
        presses++;
      } else {
        releasePos = micRing.head.load();
        releaseMs = millis();
        releases++;
      }
    }
    micLost += sizeof(block) - micRing.write(block, sizeof(block));
  }
}

void speakerTask(void *) {
  const uint32_t CHUNK = 480;                          // samples, 20 ms
  static int16_t mono[CHUNK], stereo[2 * CHUNK];
  uint32_t waitingSince = 0;

  while (true) {
    if (flushWanted.exchange(false)) {
      speakerRing.skipTo(flushPos.load());
      if (speaking) stoppedMs = millis();
      speaking = false;
      waitingSince = 0;
    }
    uint32_t have = speakerRing.used();
    if (!speaking && have >= 2) {
      if (!waitingSince) waitingSince = millis();
      if (have >= SPEAKER_RATE * 2 * prebufferMs.load() / 1000 || millis() - waitingSince > 300) {
        speaking = true;
        if (!soundStartMs.load()) soundStartMs = millis();
      }
    }

#if USE_AMP_SD
    static bool ampOn = false;
    static uint32_t lastActive = 0;
    if (speaking || have) {
      lastActive = millis();
      if (!ampOn) digitalWrite(AMP_SD, HIGH);
      ampOn = true;
    } else if (ampOn && millis() - lastActive > AMP_IDLE_MS) {
      digitalWrite(AMP_SD, LOW);
      ampOn = false;
    }
#endif

    uint32_t n = 0;
    if (speaking) {
      n = speakerRing.read(mono, min<uint32_t>(have, sizeof(mono)) & ~1u) / 2;
      if (!n) speaking = false;
    }
    if (!speaking) {  // feed silence, so the amp never repeats old audio
      memset(mono, 0, sizeof(mono));
      n = CHUNK / 2;
    } else {
      waitingSince = 0;
    }
    const int volume = volumePercent.load();
    for (uint32_t i = 0; i < n; i++) stereo[2 * i] = stereo[2 * i + 1] = mono[i] * volume / 100;
    amp.write((const uint8_t *)stereo, n * 4);  // blocks, which paces this task
  }
}

// Returns an error text, or nullptr when both tasks are running.
const char *startAudio() {
  if (!micRing.begin(256 * 1024) || !speakerRing.begin(1024 * 1024)) {  // 8 s and 21 s
    return "No PSRAM: set PSRAM to Enabled in the Tools menu and upload again.";
  }
  if (!beginMic(0)) {
    return "The mic's I2S port failed to start.";
  }
#if USE_AMP_SD
  gpio_hold_dis((gpio_num_t)AMP_SD);  // it was held LOW through deep sleep
  pinMode(AMP_SD, OUTPUT);
  digitalWrite(AMP_SD, LOW);
#endif
  amp.setPins(AMP_BCLK, AMP_LRC, AMP_DIN);
  if (!amp.begin(I2S_MODE_STD, SPEAKER_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    return "The amp's I2S port failed to start.";
  }
  xTaskCreatePinnedToCore(micTask, "mic", 4096, nullptr, 3, nullptr, 0);
  xTaskCreatePinnedToCore(speakerTask, "speaker", 4096, nullptr, 3, nullptr, 0);
  return nullptr;
}
