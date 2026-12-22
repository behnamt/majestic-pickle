// Mystic Pickle - Experiment 16: the full pickle on the breadboard
// Board: Waveshare ESP32-S3-Zero, USB CDC On Boot = Enabled, PSRAM = Enabled,
// Partition Scheme = Minimal SPIFFS (as in Experiment 13).
// Library: ArduinoJson 7 (Library Manager).
// Wiring: docs/img/full-breadboard.png. The Experiment 08 breadboard, with the LiPo, TP4056 and
// power switch in place of the power module and diode, and the battery divider on GPIO2.
//
// Experiment 13 (setup page, personalities, push-to-talk, tap to interrupt, double-tap for the
// next personality), plus:
// - a wake clip at power-on (/wake.wav from the board's files, or a chime);
// - the battery on GPIO2: Serial every 30 s and on the status page. Below 3.5 V it warns and caps
//   the volume at 40 %; below 3.35 V it says goodbye and goes to deep sleep (a press wakes it);
// - Gemini reconnects by itself after a dropped connection or Wi-Fi;
// - the button held while powering on: 5 s opens Wi-Fi setup, 15 s is a factory reset (BootHold.h);
// - a tap while it is quiet steps the volume: 20, 40, 90 % (Taps.h);
// - optional amp shutdown on GPIO13 (USE_AMP_SD in Audio.h, off by default).
// Serial Monitor: 115200 baud, line ending "Newline". Type a question, or /help.
//
// SWITCH THE BATTERY OFF before plugging USB into the S3-Zero: its 5V pin is USB's VBUS, and USB
// would push 5 V into the TP4056's output and the LiPo.

// Set to 0 to silence the timestamped "[ms]" debug lines. /mic and /tone work either way.
#define PICKLE_DEBUG 1

#include <WiFi.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <mbedtls/base64.h>
#include "Audio.h"
#include "WsClient.h"
#include "Battery.h"
#include "BootHold.h"
#include "Taps.h"
#include "Wav.h"
#include <driver/rtc_io.h>

#include "Web.h"

const uint8_t LED_PIN = 21;  // onboard WS2812
const uint8_t BOOT_KEY = 0;
const char *GEMINI_HOST = "generativelanguage.googleapis.com";
const char *GEMINI_PATH =
  "/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=";
const uint32_t REPLY_TIMEOUT_MS = 30000;
const uint32_t EMPTY_TURN_MS = 3000;  // "turn complete" without an answer: wait this long for one
const uint32_t CHUNK_BYTES = MIC_RATE * 2 / 10;     // 100 ms of mic audio per message
const uint32_t PRE_BYTES = MIC_RATE * 2 / 5;        // 200 ms kept from before the press
const uint32_t TAP_BYTES = MIC_RATE * 2 * 3 / 10;   // shorter than 300 ms is a tap
const uint8_t VOLUMES[] = {5, 10, 20, 40, 70, 90, 100};  // percent of full scale
const int N_VOLUMES = sizeof(VOLUMES);
const int LOW_BATT_VOLUME = 3;                // on a low battery the volume stops at 40 %
const uint32_t BATT_REPORT_MS = 30000;
const uint32_t LOW_WARN_EVERY_MS = 10 * 60000; // repeat the low-battery warning this often
const uint32_t QUIET_HANGUP_MS = 100000;       // Gemini hangs up after 2 quiet minutes: don't fight that

// ---- State (kept above all functions for the Arduino preprocessor) -------------

struct Persona {
  String name = "Mystic Pickle", voice = "Charon", language = "en-US", prompt;
  int sentences = 3;
};
const int MAX_PEOPLE = 8;
Persona people[MAX_PEOPLE];
int peopleCount = 0;
int current = 0;
Taps taps;
bool pressWasBusy = false;   // it was talking or thinking when the button went down
uint32_t beepUntil = 0;      // the volume beep is playing: that is not "talking"

enum TalkState { IDLE, HELD, SENDING };  // HELD: pressed, but it may still be a tap

struct Turn {
  uint32_t sentAt = 0;      // when your part ended
  uint32_t firstText = 0, firstAudio = 0, firstSound = 0;
  uint32_t audioBytes = 0;  // reply
  uint32_t upBytes = 0, upMessages = 0, slowestSend = 0;  // your voice
  bool answered = false;    // anything at all has come back
  long totalTokens = -1;
  uint32_t messages = 0, audioMessages = 0;  // from Gemini, since the turn began
  uint32_t emptyEndAt = 0;  // Gemini said "turn complete" without having answered
};

WsClient ws;
String model = "gemini-4-live";
String wifiSsid, wifiPass, apiKey;   // saved on the board, set from the page
Preferences prefs;
WebServer server(80);
DNSServer dns;
bool setupMode = false;  // no Wi-Fi to use: the pickle runs its own network for the setup page
bool pendingConnect = false;  // the page saved a key: connect now
String gemError;          // why Gemini is not connected, for the page
int pendingTry = -1;     // a personality the page asked to hear
uint32_t restartAt = 0;  // after saving settings
String resumeHandle;     // lets a new connection carry on the same conversation
bool ready = false;      // setupComplete received on this connection
bool awaiting = false;   // an answer is due or arriving
bool dropReply = false;  // you pressed while it was answering: ignore the rest
bool goingAway = false;
bool muted = false;
bool showRaw = false;
bool brownedOut = false;
bool cancelOnTap = false;  // a tap tells Gemini to stop too (an experiment, see /cancel)
bool cancelSent = false;
uint32_t stopAt = 0;       // the press that asked for a stop, waiting to be measured
long history[20];          // first sound after release, per turn
int historyCount = 0;
TalkState talkState = IDLE;
uint32_t handled = 0;    // presses dealt with
int turnCount = 0;
int volumeIndex = 5;  // 90%
char speaker = 0;        // whose transcript is being printed: 'y' or 'p'
Turn turn;
JsonDocument filter;     // the parts of server messages this sketch reads
Key bootKey{BOOT_KEY};
uint32_t lastUse = 0;        // last turn, for telling a dropped connection from a quiet hang-up
bool wantSession = false;    // reconnect by itself
uint32_t retryAt = 0, retryDelay = 2000;
uint32_t lastBattReport = 0, lastLowWarn = 0;
MicStats heldMic;            // the mic while the button was last held
uint32_t sendFails = 0, activityStartAt = 0, activityEndAt = 0;
String lastMessage = "none";  // kind of the latest server message
uint32_t lastMessageAt = 0;

struct LedLook {
  uint8_t r, g, b;
  const char *name;
};
enum LedState { LED_OFF, LED_STARTING, LED_CONNECTING, LED_LISTENING, LED_TALKING, LED_THINKING,
                LED_DIPPED, LED_ASLEEP, LED_LOW, LED_READY, LED_ERROR, LED_SETUP, LED_VOLUME };
const LedLook LOOKS[] = {
  {0, 0, 0, "off"},
  {0, 20, 10, "teal: starting up (hold the button now for Wi-Fi setup or factory reset)"},
  {30, 20, 0, "steady yellow: connecting to Wi-Fi or Gemini"},
  {40, 0, 0, "red: button held, listening"},
  {0, 0, 30, "blue: talking"},
  {30, 20, 0, "blinking yellow: your turn was sent, waiting for Gemini's answer"},
  {20, 0, 20, "purple: the power dipped and it restarted"},
  {6, 3, 0, "steady dim amber: NOT connected to Gemini, the next press connects"},
  {30, 8, 0, "green with orange flashes: ready, battery low"},
  {0, 6, 0, "dim green: ready"},
  {40, 0, 0, "red: error or battery empty"},
  {0, 0, 30, "slow blue blink: Wi-Fi setup, join \"MysticPickle-setup\" on your phone"},
  {25, 25, 25, "white: volume changed by a tap"},
};

// One debug line, with the time in ms since power-on.
#define DBG(...) do { \
    if (PICKLE_DEBUG) { \
      endTranscript(); \
      Serial.printf("[%8lu] ", (unsigned long)millis()); \
      Serial.printf(__VA_ARGS__); \
      Serial.println(); \
    } \
  } while (0)

// ---- LED, memory, transcript ----------------------------------------------------

void led(uint8_t r, uint8_t g, uint8_t b) {
  static uint32_t shown = 0xFFFFFFFF;
  uint32_t c = (r << 16) | (g << 8) | b;
  if (c != shown) {
    rgbLedWrite(LED_PIN, r, g, b);
    shown = c;
  }
}

// Shows a state, and logs it when it changes.
void setLed(int state) {
  static int shown = -1;
  if (state != shown) {
    shown = state;
    DBG("LED %s", LOOKS[state].name);
  }
  bool on = true;
  const LedLook *look = &LOOKS[state];
  if (state == LED_THINKING) on = (millis() / 250) % 2;
  if (state == LED_SETUP) on = (millis() / 1000) % 2;
  if (state == LED_LOW && (millis() / 1000) % 4) look = &LOOKS[LED_READY];
  if (on) led(look->r, look->g, look->b);
  else led(0, 0, 0);
}

bool beeping(uint32_t at) { return beepUntil && (int32_t)(at - beepUntil) < 0; }

void showLed() {
  if (talkState != IDLE) setLed(LED_LISTENING);
  else if (beeping(millis())) setLed(LED_VOLUME);
  else if (speaking)     setLed(LED_TALKING);
  else if (awaiting)     setLed(LED_THINKING);
  else if (brownedOut)   setLed(LED_DIPPED);
  else if (setupMode)    setLed(LED_SETUP);
  else if (!ready)       setLed(LED_ASLEEP);
  else if (battery.low)  setLed(LED_LOW);
  else                   setLed(LED_READY);
}

void printLegend() {
  Serial.println("LED colors:");
  for (const LedLook &l : LOOKS) Serial.printf("  %s\n", l.name);
}

void printMemory() {
  Serial.printf("  memory: heap %u KB free (lowest ever %u KB), PSRAM %u KB free\n",
                (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
                (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024),
                (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
}

void endTranscript() {
  if (speaker) Serial.println();
  speaker = 0;
}

void transcript(char who, const char *text) {
  if (speaker != who) {
    endTranscript();
    Serial.print(who == 'y' ? "You:    " : "Pickle: ");
    speaker = who;
  }
  Serial.print(text);
}

// ---- Debugging ------------------------------------------------------------------

// The mic's level as text: RMS, peak and a bar from -70 to -10 dB.
String micText(const MicStats &m) {
  if (!m.samples) return "mic: NO SAMPLES from the I2S port";
  char bar[21], out[150];
  int n = constrain((int)((m.rmsDb() + 70) / 3), 0, 20);
  for (int i = 0; i < 20; i++) bar[i] = i < n ? '#' : '.';
  bar[20] = '\0';
  snprintf(out, sizeof(out), "mic RMS %6.1f dB, peak %6.1f dB |%s|%s%s", m.rmsDb(), m.peakDb(), bar,
           m.flat() ? " FLAT: no signal from the mic" : "", m.clipped ? " clipped" : "");
  return out;
}

// Names the parts of a server message, such as "serverContent.turnComplete", without the contents.
String messageKind(const char *msg) {
  String kind, parent;
  int depth = 0;
  const char *p = msg;
  while (*p) {
    char c = *p++;
    if (c == '{' || c == '[') depth++;
    else if (c == '}' || c == ']') depth--;
    else if (c == '"') {
      const char *start = p;
      while (*p && *p != '"') p += (*p == '\\' && p[1]) ? 2 : 1;
      if (!*p) break;
      const char *end = p++;
      if (depth > 2 || end - start > 40) continue;
      while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
      if (*p != ':') continue;  // a value, not a name
      String name;
      name.concat(start, end - start);
      if (depth == 1) {
        parent = name;
        if (name != "serverContent") kind += (kind.length() ? ", " : "") + name;
      } else if (parent == "serverContent") {
        kind += (kind.length() ? ", " : "") + parent + "." + name;
      }
    }
  }
  return kind.length() ? kind : String("(empty)");
}

void logMessage(const char *msg, size_t len, uint32_t audio) {
  static uint32_t lastAudioLog = 0;
  turn.messages++;
  lastMessage = messageKind(msg);
  lastMessageAt = millis();
  if (audio) {  // many a second: the first, then a running total
    if (turn.audioMessages++ && millis() - lastAudioLog < 500) return;
    lastAudioLog = millis();
    DBG("<- audio: %lu bytes in this message, %lu before it, %lu bytes waiting for the speaker%s",
        (unsigned long)audio, (unsigned long)turn.audioBytes, (unsigned long)speakerRing.used(),
        dropReply ? " (dropped: you cut this answer off)" : "");
    return;
  }
  // The body helps with errors. The resumption handle stays out of logs that get pasted around.
  char start[121];
  size_t n = 0;
  bool hide = strstr(msg, "sessionResumptionUpdate") != nullptr;
  for (const char *p = msg; *p && n < sizeof(start) - 1 && !hide; p++) {
    if (*p != '\n' && *p != '\r' && !(*p == ' ' && n && start[n - 1] == ' ')) start[n++] = *p;
  }
  start[n] = '\0';
  DBG("<- %s (%u bytes) %s", lastMessage.c_str(), (unsigned)len, start);
}

void dumpState() {
  Serial.println("  ---- state ----");
  Serial.printf("  Wi-Fi %s, %d dBm. Gemini session %s, socket %s\n",
                WiFi.status() == WL_CONNECTED ? "connected" : "NOT connected", (int)WiFi.RSSI(),
                ready ? "ready" : "NOT ready", ws.connected() ? "open" : "CLOSED");
  if (activityEndAt) {
    Serial.printf("  last voice turn: activityStart %lu ms ago, activityEnd %lu ms ago\n",
                  (unsigned long)(millis() - activityStartAt), (unsigned long)(millis() - activityEndAt));
  }
  Serial.printf("  sent: %lu chunks, %lu bytes of voice. Send failures since power-on: %lu\n",
                (unsigned long)turn.upMessages, (unsigned long)turn.upBytes, (unsigned long)sendFails);
  Serial.printf("  received this turn: %lu messages, %lu with audio (%lu bytes). Skipped as too large: %lu\n",
                (unsigned long)turn.messages, (unsigned long)turn.audioMessages,
                (unsigned long)turn.audioBytes, (unsigned long)ws.skippedMessages());
  if (lastMessageAt) {
    Serial.printf("  last server message: %s, %lu ms ago\n", lastMessage.c_str(),
                  (unsigned long)(millis() - lastMessageAt));
  }
  Serial.printf("  while you held the button: %s\n", micText(heldMic).c_str());
  printMemory();
  Serial.println("  ---------------");
}

// Every 250 ms while the button is held.
void watchHeldMic(bool last = false) {
  static uint32_t shownAt = 0;
  if (!last && millis() - shownAt < 250) return;
  shownAt = millis();
  MicStats now = takeMicStats();
  heldMic.add(now);
  if (last) return;
  uint32_t heldMs = millis() - pressMs.load();
  DBG("%s  held %lu ms: captured %lu of about %lu bytes, sent %lu chunks / %lu bytes, send failures %lu",
      micText(now).c_str(), (unsigned long)heldMs, (unsigned long)(micRing.head.load() - pressPos.load()),
      (unsigned long)(heldMs * (MIC_RATE / 1000) * 2), (unsigned long)turn.upMessages,
      (unsigned long)turn.upBytes, (unsigned long)sendFails);
}

// Playback and Wi-Fi changes, seen from the loop.
void watchChanges() {
  static bool wasSpeaking = false;
  static int wifiWas = -1;
  static uint32_t startedAt = 0;
  bool now = speaking;
  if (now != wasSpeaking) {
    wasSpeaking = now;
    if (now) {
      startedAt = millis();
      DBG("speaker: playback started, %lu bytes waiting", (unsigned long)speakerRing.used());
    } else {
      DBG("speaker: playback ended after %lu ms", (unsigned long)(millis() - startedAt));
    }
  }
  int wifi = WiFi.status();
  if (wifi != wifiWas) {
    wifiWas = wifi;
    DBG("Wi-Fi: %s (status %d), %d dBm", wifi == WL_CONNECTED ? "connected" : "not connected", wifi, (int)WiFi.RSSI());
  }
}

// /bat raw: what GPIO2 really sees, every 500 ms for 5 s. Only looks: the warnings are not touched.
void testBattery() {
  Serial.printf("Battery pin GPIO%d, calibration x%.3f. Under 1000 mV = no reading, over %lu = USB power.\n",
                BATT_PIN, battery.scale, (unsigned long)BATT_USB_MV);
  for (int i = 0; i < 10; i++) {
    int raw = analogRead(BATT_PIN);
    uint32_t pin = analogReadMilliVolts(BATT_PIN);
    uint32_t mv = (uint32_t)(pin * 2 * battery.scale);
    Serial.printf("  raw %4d of 4095, pin %4lu mV, battery %4lu mV -> %s\n", raw, (unsigned long)pin, (unsigned long)mv,
                  mv < 1000 ? "no reading" : mv > BATT_USB_MV ? "USB power" : mv < BATT_EMPTY_MV ? "empty"
                  : mv < BATT_LOW_MV ? "low" : "battery OK");
    delay(500);
  }
  Serial.printf("The pickle's own average: %s\n", battery.describe().c_str());
}

// /mic: five seconds of level, then one second of the other channel. Gemini is not involved.
MicStats measureMic(uint32_t ms, bool show) {
  MicStats all;
  takeMicStats();
  for (uint32_t t0 = millis(); millis() - t0 < ms;) {
    delay(250);
    MicStats now = takeMicStats();
    all.add(now);
    micRing.skipTo(micRing.head.load());
    if (show) Serial.printf("  %s\n", micText(now).c_str());
  }
  return all;
}

void setMicSlot(int slot) {
  micSlotWanted = slot;
  for (uint32_t t0 = millis(); micSlot.load() != slot && millis() - t0 < 2500;) delay(10);
  delay(400);  // the mic and the high-pass settle
}

// The next raw 32-bit words from the I2S port, as hex. A live mic gives changing words.
void printMicWords(const char *label) {
  micGrab = true;
  for (uint32_t t0 = millis(); micGrab.load() && millis() - t0 < 1500;) delay(5);
  if (micGrab.exchange(false)) {
    Serial.printf("  raw words, %s: none arrived\n", label);
    return;
  }
  Serial.printf("  raw words, %s:", label);
  for (int32_t w : micWords) Serial.printf(" %08lX", (unsigned long)(uint32_t)w);
  Serial.println();
}

// Reads SD with a weak pull up or down. A line that nobody drives follows the pull.
// Returns 0 or 1 for a steady level, -1 for anything else.
int sdLevelWith(gpio_pull_mode_t pull) {
  gpio_set_pull_mode((gpio_num_t)MIC_SD, pull);
  delay(300);
  MicStats m = measureMic(250, false);
  if (!m.flat()) return -1;
  return m.rawMin == 0 ? 0 : m.rawMin == -1 ? 1 : -1;
}

// Is our own clock really moving on the pin? A clock wire shorted to GND or 3V3 stays put.
bool pinToggles(int8_t pin) {
  gpio_input_enable((gpio_num_t)pin);  // listen to the pin while the I2S port drives it
  int high = 0;
  for (int i = 0; i < 4000; i++) high += gpio_get_level((gpio_num_t)pin);
  return high > 200 && high < 3800;
}

void testMic() {
  stopSpeaker();
  uint32_t errors = micReadErrors.load();
  Serial.println("Mic test, about 8 s: talk, clap, then stay quiet. Gemini is not used.");
  uint32_t t0 = millis();
  MicStats left = measureMic(5000, true);
  uint32_t took = millis() - t0;
  bool sckMoves = pinToggles(MIC_SCK), wsMoves = pinToggles(MIC_WS);
  printMicWords("left ");
  int up = sdLevelWith(GPIO_PULLUP_ONLY), down = sdLevelWith(GPIO_PULLDOWN_ONLY);
  gpio_set_pull_mode((gpio_num_t)MIC_SD, GPIO_FLOATING);
  setMicSlot(1);
  MicStats right = measureMic(1000, false);
  printMicWords("right");
  setMicSlot(0);
  errors = micReadErrors.load() - errors;

  uint32_t want = took * (MIC_RATE / 1000) * 4, got = left.samples * 4;
  Serial.printf("  read from I2S: %lu of about %lu bytes expected in %lu ms (%lu%%), %lu read errors\n",
                (unsigned long)got, (unsigned long)want, (unsigned long)took,
                (unsigned long)(got * 100ULL / want), (unsigned long)errors);
  Serial.printf("  clocks: SCK (GPIO7) %s, WS (GPIO8) %s\n", sckMoves ? "running" : "STUCK",
                wsMoves ? "running" : "STUCK");
  Serial.printf("  left channel (the one used): %s\n", micText(left).c_str());
  Serial.printf("  right channel:               %s\n", micText(right).c_str());
  if (left.samples) Serial.printf("  raw values %ld to %ld\n", (long)left.rawMin, (long)left.rawMax);

  if (got < want * 9ULL / 10 || errors) {
    Serial.println("  RESULT: the I2S port delivers too little. That is the board or the sketch, not your wiring.");
  } else if (!sckMoves || !wsMoves) {
    Serial.println("  RESULT: a clock line cannot move: its wire touches GND, 3V3 or another pin.");
  } else if (left.flat() && right.samples && !right.flat()) {
    Serial.println("  RESULT: the mic answers on the RIGHT channel. Connect its L/R pin to GND.");
  } else if (left.flat()) {
    Serial.println("  RESULT: the I2S port runs, but there is NO SIGNAL from the mic.");
    if (up == 1 && down == 0) {
      Serial.println("  Nothing drives the SD line (GPIO9): its wire is off or on the wrong pin, or the mic has no\n"
                     "  power or no clock.");
    } else if (up == 0 && down == 0) {
      Serial.println("  Something holds the SD line (GPIO9) at 0: a wire on GND, or a mic without power.");
    } else if (up == 1 && down == 1) {
      Serial.println("  Something holds the SD line (GPIO9) high: is it on the 3V3 or VDD row?");
    }
    Serial.println("  Go by the names printed on the mic. Measure 3.3 V between its VDD and GND pins. Then check\n"
                   "  SD to GPIO9, SCK to GPIO7, WS to GPIO8, L/R to GND, and the solder joints of its header.");
  } else if (left.rmsDb() > -12) {
    Serial.println("  RESULT: loud noise all the time. A loose wire (SD, SCK or WS) does that.");
  } else if (left.peakDb() < -60) {
    Serial.println("  RESULT: the mic is alive but heard almost nothing. Did you talk? Try again, closer.");
  } else {
    Serial.println("  RESULT: the mic works.");
  }
  handled = presses;  // forget presses made during the test
}

// /tone: the amp and speaker alone.
void testTone() {
  static const uint16_t NOTES[] = {440, 440, 440, 440, 880, 880, 880, 880};
  if (muted) {
    Serial.println("The speaker is muted: type /mute first.");
    return;
  }
  stopSpeaker();
  delay(60);
  Serial.printf("Tone test: 440 Hz, then 880 Hz, one second in all, at volume %d%%.\n", volumePercent.load());
  playNotes(NOTES, 8);
  bool started = false;
  for (uint32_t t0 = millis(); millis() - t0 < 3000 && (speaking || speakerRing.used());) {
    if (speaking) started = true;
    delay(5);
  }
  Serial.println(started ? "  The board played it. Heard nothing? Check the amp by its printed names: VIN, GND,\n"
                           "  BCLK to GPIO4, LRC to GPIO5, DIN to GPIO6, and the speaker's two wires."
                         : "  Playback never started: that is the sketch, not your wiring.");
}

// ---- Gemini ---------------------------------------------------------------------

String setupMessage() {
  JsonDocument doc;
  JsonObject setup = doc["setup"].to<JsonObject>();
  setup["model"] = "models/" + model;
  const Persona &who = people[current];
  setup["generationConfig"]["responseModalities"].add("AUDIO");
  JsonObject speech = setup["generationConfig"]["speechConfig"].to<JsonObject>();
  speech["voiceConfig"]["prebuiltVoiceConfig"]["voiceName"] = who.voice;
  speech["languageCode"] = who.language;
  setup["systemInstruction"]["parts"][0]["text"] =
    who.prompt + " You are speaking aloud: keep every answer to at most " + who.sentences + " short sentences.";
  // The button says when you start and stop, so Gemini's own voice detection is off.
  setup["realtimeInputConfig"]["automaticActivityDetection"]["disabled"] = true;
  setup["inputAudioTranscription"].to<JsonObject>();   // what it heard
  setup["outputAudioTranscription"].to<JsonObject>();  // what it said
  JsonObject resume = setup["sessionResumption"].to<JsonObject>();
  if (resumeHandle.length()) resume["handle"] = resumeHandle;
  String out;
  serializeJson(doc, out);
  return out;
}

void buildFilter() {
  filter["setupComplete"] = true;
  filter["serverContent"]["inputTranscription"]["text"] = true;
  filter["serverContent"]["outputTranscription"]["text"] = true;
  filter["serverContent"]["turnComplete"] = true;
  filter["serverContent"]["interrupted"] = true;
  filter["sessionResumptionUpdate"] = true;
  filter["usageMetadata"]["totalTokenCount"] = true;
  filter["goAway"] = true;
}

void printClose() {
  endTranscript();
  Serial.printf("Gemini: connection closed, code %u: %s\n", ws.closeCode(),
                ws.closeReason()[0] ? ws.closeReason() : "(no reason given)");
  gemError = ws.closeReason()[0] ? ws.closeReason() : "the connection closed";
}

void disconnected() {
  ready = awaiting = dropReply = goingAway = cancelSent = false;
}

bool connectWifi() {
  Serial.println("Wi-Fi: joining...");
  setLed(LED_CONNECTING);
  uint32_t t0 = millis();
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(50);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("Wi-Fi: failed (status %d). Check the name and password on the settings page.\n",
                  (int)WiFi.status());
    return false;
  }
  WiFi.setSleep(false);  // power saving adds delays to a live stream
  Serial.printf("Wi-Fi: connected in %lu ms, signal %d dBm\n", (unsigned long)(millis() - t0),
                (int)WiFi.RSSI());
  return true;
}

bool openSession() {
  disconnected();
  if (setupMode) {
    Serial.println("Setup mode: join the Wi-Fi \"MysticPickle-setup\" and fill in the page.");
    return false;
  }
  if (!apiKey.length()) {
    Serial.println("No Gemini API key yet: open the settings page and add one.");
    return false;
  }
  if (WiFi.status() != WL_CONNECTED && !connectWifi()) return false;

  Serial.printf("Gemini: connecting as %s (voice %s, %s), model %s%s\n", people[current].name.c_str(),
                people[current].voice.c_str(), people[current].language.c_str(), model.c_str(),
                resumeHandle.length() ? ", carrying on the conversation" : "");
  setLed(LED_CONNECTING);
  uint32_t t0 = millis();
  String path = String(GEMINI_PATH) + apiKey;
  if (!ws.connect(GEMINI_HOST, path.c_str())) {
    Serial.printf("Gemini: %s\n", ws.error().c_str());
    gemError = ws.error();
    return false;
  }
  uint32_t tOpen = millis();
  DBG("Gemini: WebSocket open after %lu ms, Wi-Fi %d dBm", (unsigned long)(tOpen - t0), (int)WiFi.RSSI());
  String hello = setupMessage();
  bool helloSent = ws.sendText(hello);
  DBG("-> setup (%u bytes) %s", hello.length(), helloSent ? "sent, waiting for setupComplete" : "FAILED");
  while (!ready && ws.connected() && millis() - tOpen < 15000) {
    while (ws.poll()) handleMessage();
    delay(5);
  }
  if (!ready) {
    if (ws.connected()) {
      Serial.println("Gemini: no setupComplete after 15 s.");
      ws.close();
    } else {
      printClose();
    }
    return false;
  }
  gemError = "";
  wantSession = false;
  retryAt = 0;
  retryDelay = 2000;
  Serial.printf("Gemini: ready in %lu ms. Hold the button and talk.\n", (unsigned long)(millis() - t0));
  return true;
}

bool connectGemini() {
  if (openSession()) return true;
  if (!resumeHandle.length()) return false;
  Serial.println("Gemini: could not carry on, starting a new conversation.");
  resumeHandle = "";
  return openSession();
}

bool sendJson(const char *json, size_t len) {
  if (ws.sendText(json, len)) return true;
  sendFails++;
  Serial.println("  sending failed");
  return false;
}
bool sendJson(const char *json) { return sendJson(json, strlen(json)); }

bool sendAudio(const uint8_t *pcm, size_t n) {
  static const char head[] = "{\"realtimeInput\":{\"audio\":{\"mimeType\":\"audio/pcm;rate=16000\",\"data\":\"";
  static const char tail[] = "\"}}}";
  static char out[sizeof(head) + CHUNK_BYTES * 4 / 3 + 8 + sizeof(tail)];
  size_t at = sizeof(head) - 1, written = 0;
  memcpy(out, head, at);
  mbedtls_base64_encode((unsigned char *)out + at, sizeof(out) - at, &written, pcm, n);
  at += written;
  memcpy(out + at, tail, sizeof(tail) - 1);
  return sendJson(out, at + sizeof(tail) - 1);
}

void sendQuestion(const String &text, const char *label = "typed") {
  if (!ready && !connectGemini()) return;
  stopSpeaker();

  JsonDocument doc;
  JsonObject content = doc["clientContent"].to<JsonObject>();
  JsonObject userTurn = content["turns"].add<JsonObject>();
  userTurn["role"] = "user";
  userTurn["parts"][0]["text"] = text;
  content["turnComplete"] = true;
  String out;
  serializeJson(doc, out);

  endTranscript();
  turn = Turn();
  turn.sentAt = millis();
  soundStartMs = 0;
  turnCount++;
  lastUse = millis();
  Serial.printf("\nYou (%s): %s\n", label, text.c_str());
  dropReply = false;
  activityStartAt = activityEndAt = 0;  // typed, not spoken
  heldMic = MicStats();
  awaiting = sendJson(out.c_str(), out.length());
  DBG("-> clientContent, %u bytes", out.length());
}

// ---- Reply audio ----------------------------------------------------------------

int base64Value(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

// Queues bytes for the speaker. Waits for room, unless you press the button.
void queueAudio(const uint8_t *data, uint32_t n) {
  while (n) {
    uint32_t w = speakerRing.write(data, n);
    data += w;
    n -= w;
    if (n) {
      if (presses != handled) return;
      delay(5);
    }
  }
}

// Decodes every "data" string in a message (the reply audio, base64 of 24 kHz PCM)
// straight into the speaker queue, without copying it through the JSON parser.
// Returns the number of audio bytes.
uint32_t takeAudio(const char *msg) {
  uint8_t out[768];
  size_t fill = 0;
  uint32_t total = 0;
  const bool play = !muted && !dropReply;
  const char *p = msg;
  while ((p = strstr(p, "\"data\"")) != nullptr) {
    const char *open = strchr(p + 6, '"');
    if (!open) break;
    uint32_t bits = 0;
    int count = 0;
    const char *c = open + 1;
    for (; *c && *c != '"'; c++) {
      int v = base64Value(*c);
      if (v < 0) continue;  // padding, or a JSON backslash
      bits = (bits << 6) | v;
      count += 6;
      if (count >= 8) {
        count -= 8;
        out[fill++] = bits >> count;
        total++;
        if (fill == sizeof(out)) {
          if (play) queueAudio(out, fill);
          fill = 0;
        }
      }
    }
    if (!*c) break;
    p = c + 1;
  }
  if (fill && play) queueAudio(out, fill);
  return total;
}

long after(uint32_t t) { return t ? (long)(t - turn.sentAt) : -1L; }

void finishTurn() {
  endTranscript();
  awaiting = false;
  turn.firstSound = soundStartMs.load();
  Serial.printf("  turn %d, from the moment you let go: first words %ld ms, first audio %ld ms, first sound %ld ms\n",
                turnCount, after(turn.firstText), after(turn.firstAudio), after(turn.firstSound));
  Serial.printf("  reply %.1f s of audio, whole answer received %ld ms after you let go",
                turn.audioBytes / (SPEAKER_RATE * 2.0), (long)(millis() - turn.sentAt));
  if (turn.totalTokens >= 0) Serial.printf(", %ld tokens", turn.totalTokens);
  Serial.println();
  if (turn.upMessages) {
    Serial.printf("  sent %.1f s of your voice, slowest send %lu ms, %lu bytes of mic audio lost\n",
                  turn.upBytes / (MIC_RATE * 2.0), (unsigned long)turn.slowestSend,
                  (unsigned long)micLost.load());
  }
  if (turn.firstSound && turn.firstSound > turn.sentAt && historyCount < 20) {
    history[historyCount++] = after(turn.firstSound);
  }
  printMemory();
}

void printStats() {
  if (!historyCount) {
    Serial.println("No turns timed yet.");
    return;
  }
  long lo = history[0], hi = history[0], sum = 0;
  for (int i = 0; i < historyCount; i++) {
    lo = min(lo, history[i]);
    hi = max(hi, history[i]);
    sum += history[i];
  }
  Serial.printf("First sound after you let go, %d turns: best %ld ms, average %ld ms, worst %ld ms (pre-buffer %u ms)\n",
                historyCount, lo, sum / historyCount, hi, (unsigned)prebufferMs.load());
}

void handleMessage() {
  const char *msg = ws.message();
  size_t len = ws.messageLength();
  if (showRaw) Serial.printf("  raw %u bytes: %.160s\n", (unsigned)len, msg);

  uint32_t audio = takeAudio(msg);
  logMessage(msg, len, audio);
  if (audio && !dropReply) {
    if (!turn.firstAudio) DBG("first audio %ld ms after your turn ended", (long)(millis() - turn.sentAt));
    if (talkState == IDLE) awaiting = true;  // it did answer after all
    if (!turn.firstAudio) turn.firstAudio = millis();
    turn.audioBytes += audio;
    turn.answered = true;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, msg, len, DeserializationOption::Filter(filter));
  if (err) {
    Serial.printf("  (unreadable message: %s, %u bytes)\n", err.c_str(), (unsigned)len);
    return;
  }

  if (!doc["setupComplete"].isNull()) ready = true;

  JsonObject content = doc["serverContent"];
  if (!content.isNull()) {
    const char *heard = content["inputTranscription"]["text"];
    if (heard) transcript('y', heard);
    const char *said = content["outputTranscription"]["text"];
    if (said && !dropReply) {
      transcript('p', said);
      if (!turn.firstText) turn.firstText = millis();
      turn.answered = true;
    }
    if (content["turnComplete"] | false) {
      if (dropReply) {
        dropReply = false;  // the end of the answer you cut off
        awaiting = false;
        endTranscript();
      } else if (awaiting && turn.answered) {
        finishTurn();
      } else if (awaiting && !(content["interrupted"] | false)) {
        turn.emptyEndAt = millis();  // no answer, or the late end of an older turn: loop() decides
      }
    }
  }

  JsonObject resume = doc["sessionResumptionUpdate"];
  if (!resume.isNull() && (resume["resumable"] | false)) {
    resumeHandle = resume["newHandle"] | "";
  }

  long tokens = doc["usageMetadata"]["totalTokenCount"] | -1L;
  if (tokens >= 0) turn.totalTokens = tokens;

  if (!doc["goAway"].isNull()) goingAway = true;
}

// ---- Talking --------------------------------------------------------------------

void giveUp(const char *why) {
  endTranscript();
  Serial.println(why);
  talkState = IDLE;
}

// Follows the button: starts a turn, streams the mic while it is held, ends the turn.
void handleTalk() {
  if (talkState == IDLE) {
    if (presses == handled) {
      micRing.skipTo(micRing.head.load() - PRE_BYTES);  // keep only the last moment
      return;
    }
    handled = presses;
    // While the pickle is talking the pre-roll holds its voice, not yours.
    micRing.skipTo(pressPos - (speaking ? 0 : PRE_BYTES));
    bool sound = (speaking || speakerRing.used()) && !beeping(pressMs);
    pressWasBusy = sound || (awaiting && !dropReply);
    beepUntil = 0;
    if (speaking) stopAt = pressMs;
    stopSpeaker();
    if (awaiting) dropReply = true;
    brownedOut = false;
    talkState = HELD;
    takeMicStats();
    heldMic = MicStats();
    DBG("button down (%lu ms ago)", (unsigned long)(millis() - pressMs.load()));
  }

  bool released = releases >= handled;
  if (!released) watchHeldMic();

  if (talkState == HELD) {
    uint32_t held = (released ? releasePos.load() : micRing.head.load()) - pressPos;
    if (held < TAP_BYTES) {
      if (released) {  // a tap: stops the talking, and two in a row switch personality
        talkState = IDLE;
        bool twice = taps.tap(pressMs, releaseMs, pressWasBusy);
        DBG("button up after %lu ms: %s", (unsigned long)(releaseMs.load() - pressMs.load()),
            twice ? "double tap, next personality"
            : pressWasBusy ? "tap, stop" : "tap, volume if no second one follows");
        if (twice && peopleCount > 1) {
          dropReply = awaiting = false;
          switchTo(current + 1);
          return;
        }
        if (cancelOnTap && awaiting && ready && !cancelSent) {  // and, if asked, the thinking too
          cancelSent = sendJson("{\"realtimeInput\":{\"activityStart\":{}}}");
          Serial.println("  (tap: told Gemini to stop)");
        }
      }
      return;
    }
    taps.talked();
    showLed();
    if (!ready && !connectGemini()) return giveUp("Not connected: what you said was dropped.");
    if (!cancelSent && !sendJson("{\"realtimeInput\":{\"activityStart\":{}}}")) return giveUp("Try again.");
    DBG("-> activityStart%s", cancelSent ? " (already sent by the tap)" : "");
    activityStartAt = millis();
    activityEndAt = 0;
    cancelSent = false;  // the activity a tap opened is the one this turn uses
    endTranscript();
    Serial.println();
    turn = Turn();
    micLost = 0;
    talkState = SENDING;
    return;
  }

  // One message per pass, so replies and the button are still looked after.
  static uint8_t pcm[CHUNK_BYTES];
  released = releases >= handled;
  uint32_t end = released ? releasePos.load() : micRing.head.load();
  int32_t left = (int32_t)(end - micRing.tail.load());
  if (left >= (int32_t)CHUNK_BYTES || (released && left > 0)) {
    uint32_t n = micRing.read(pcm, min<uint32_t>(left, CHUNK_BYTES));
    uint32_t t0 = millis();
    if (!sendAudio(pcm, n)) return giveUp("Try again.");
    turn.slowestSend = max<uint32_t>(turn.slowestSend, millis() - t0);
    turn.upBytes += n;
    turn.upMessages++;
  } else if (released) {
    watchHeldMic(true);
    DBG("button up after %lu ms: hold", (unsigned long)(releaseMs.load() - pressMs.load()));
    if (!sendJson("{\"realtimeInput\":{\"activityEnd\":{}}}")) return giveUp("Try again.");
    activityEndAt = millis();
    DBG("-> activityEnd, after %lu chunks / %lu bytes of voice", (unsigned long)turn.upMessages,
        (unsigned long)turn.upBytes);
    DBG("whole turn: %s", micText(heldMic).c_str());
    if (!heldMic.samples || heldMic.flat()) {
      Serial.println("  NO SOUND FROM THE MIC: Gemini got silence. Type /mic to test it.");
    }
    turn.sentAt = releaseMs;
    soundStartMs = 0;
    turnCount++;
    lastUse = millis();
    awaiting = true;
    dropReply = false;
    talkState = IDLE;
  }
}

// ---- Serial and BOOT ------------------------------------------------------------

// The chosen volume, held down to 40 % while the battery is low.
void applyVolume() {
  int i = battery.low ? min(volumeIndex, LOW_BATT_VOLUME) : volumeIndex;
  volumePercent = VOLUMES[i];
}

void setVolume(int i) {
  volumeIndex = constrain(i, 0, N_VOLUMES - 1);
  applyVolume();
  prefs.putUChar("vol", volumeIndex);
  Serial.printf("Volume %d of %d: %d%%%s\n", volumeIndex + 1, N_VOLUMES, VOLUMES[volumeIndex],
                battery.low && volumeIndex > LOW_BATT_VOLUME ? " (held at 40 % while the battery is low)" : "");
}

// Turns a JSON list into personalities. On a mistake, says where and changes nothing.
bool applyPeople(const String &json, String &why) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, json);
  if (err) {
    why = String("Not valid JSON: ") + err.c_str();
    return false;
  }
  if (!doc.is<JsonArray>() || doc.as<JsonArray>().size() == 0) {
    why = "Expected a list like [ { ... }, { ... } ]";
    return false;
  }
  static Persona fresh[MAX_PEOPLE];
  int n = 0;
  for (JsonObject o : doc.as<JsonArray>()) {
    if (n == MAX_PEOPLE) {
      why = "At most 8 personalities";
      return false;
    }
    if (o["name"].isNull() || o["prompt"].isNull()) {
      why = String("Personality ") + (n + 1) + " needs a name and a prompt";
      return false;
    }
    fresh[n] = Persona();
    fresh[n].name = o["name"] | "Pickle";
    fresh[n].voice = o["voice"] | "Charon";
    fresh[n].language = o["language"] | "en-US";
    fresh[n].prompt = o["prompt"] | "";
    fresh[n].sentences = constrain(o["sentences"] | 3, 1, 10);
    n++;
  }
  for (int i = 0; i < n; i++) people[i] = fresh[i];
  peopleCount = n;
  current = min(current, peopleCount - 1);
  return true;
}

String readPeopleFile() {
  File f = LittleFS.open("/personalities.json");
  if (!f) return "";
  String s = f.readString();
  f.close();
  return s;
}

// The saved list, or the four a fresh pickle starts with.
void loadPersonalities() {
  String why, json = LittleFS.begin(true) ? readPeopleFile() : "";
  if (!json.length() || !applyPeople(json, why)) {
    if (json.length()) Serial.printf("personalities.json: %s. Using the built-in ones.\n", why.c_str());
    applyPeople(DEFAULT_PEOPLE, why);
  }
}

void listPeople() {
  for (int i = 0; i < peopleCount; i++) {
    Serial.printf("  %s%d  %-16s voice %-8s %s, %d sentences\n", i == current ? "*" : " ", i + 1,
                  people[i].name.c_str(), people[i].voice.c_str(), people[i].language.c_str(), people[i].sentences);
  }
}

// A new personality means a new session: the voice and prompt are part of the setup.
void switchTo(int index) {
  uint32_t t0 = millis();
  stopSpeaker();
  ws.close();
  current = (index + peopleCount) % peopleCount;
  resumeHandle = "";  // a new character does not carry on the old conversation
  Serial.printf("\nSwitching to %s...\n", people[current].name.c_str());
  if (!connectGemini()) return;
  Serial.printf("  reconnected in %lu ms\n", (unsigned long)(millis() - t0));
  sendQuestion("Say hello and introduce yourself in one short sentence, in your own voice.", "switch");
}

void printHelp() {
  Serial.println(
    "\nHold the button to talk, or type a question and press Enter. Commands:\n"
    "  /v 1-7        volume: 5, 10, 20, 40, 70, 90, 100 %\n"
    "  /g 1-5        mic gain: 0, 6, 12, 18, 24 dB\n"
    "  /p            list personalities; /p 2 switches to number 2; /p reload re-reads the file\n"
    "  /web          the address of the settings page\n"
    "  /bat          battery now; /bat 3870 calibrates to what your multimeter reads, in mV\n"
    "  /bat raw      5 s of readings from the battery pin, to find a wiring fault\n"
    "  /factory      erase Wi-Fi, key and personalities, and start setup again\n"
    "  /mute         speaker off or on: answers as text only\n"
    "  /pre 0-500    ms of reply collected before it starts playing (starts at 200)\n"
    "  /cancel       a tap while it thinks also tells Gemini to stop (experiment)\n"
    "  /stats        best, average and worst time to first sound so far\n"
    "  /model [id]   show the model, or switch to another and reconnect\n"
    "  /new          start a new conversation\n"
    "  /mem          print memory now\n"
    "  /mic          5 s mic level test, without Gemini\n"
    "  /tone         test tone, for the amp and speaker\n"
    "  /state        connection, counts and last message\n"
    "  /raw          show or hide the start of every message from the server\n"
    "  /help         this list\n");
}

void reconnectFresh() {
  resumeHandle = "";
  ws.close();
  stopSpeaker();
  connectGemini();
}

void handleLine(String line) {
  line.trim();
  if (!line.length()) return;
  if (line[0] != '/') {
    sendQuestion(line);
    return;
  }
  int space = line.indexOf(' ');
  String cmd = space < 0 ? line : line.substring(0, space);
  String arg = space < 0 ? "" : line.substring(space + 1);
  arg.trim();
  cmd.toLowerCase();

  if (cmd == "/v" && arg.toInt() >= 1 && arg.toInt() <= N_VOLUMES) {
    setVolume(arg.toInt() - 1);
  } else if (cmd == "/g" && arg.toInt() >= 1 && arg.toInt() <= 5) {
    gainStep = arg.toInt();
    Serial.printf("Mic gain g%d\n", gainStep.load());
  } else if (cmd == "/mute") {
    muted = !muted;
    if (muted) stopSpeaker();
    Serial.printf("Speaker %s.\n", muted ? "off" : "on");
  } else if (cmd == "/model") {
    if (!arg.length()) {
      Serial.printf("Model: %s\n", model.c_str());
      return;
    }
    if (arg.startsWith("models/")) arg = arg.substring(7);
    model = arg;
    reconnectFresh();
  } else if (cmd == "/p") {
    if (arg == "reload") {
      loadPersonalities();
      listPeople();
    } else if (arg.toInt() >= 1 && arg.toInt() <= peopleCount) {
      switchTo(arg.toInt() - 1);
    } else {
      listPeople();
    }
  } else if (cmd == "/pre" && arg.length()) {
    prebufferMs = constrain(arg.toInt(), 0, 500);
    Serial.printf("Pre-buffer %u ms.\n", (unsigned)prebufferMs.load());
  } else if (cmd == "/cancel") {
    cancelOnTap = !cancelOnTap;
    Serial.printf("A tap %s tell Gemini to stop.\n", cancelOnTap ? "will also" : "will not");
  } else if (cmd == "/stats") {
    printStats();
  } else if (cmd == "/bat" && arg == "raw") {
    testBattery();
  } else if (cmd == "/bat") {
    if (arg.toInt() > 2500 && arg.toInt() < 4500 && !battery.usb()) {
      float cal = battery.scale * arg.toInt() / max<uint32_t>(battery.mv, 1);
      if (cal < 0.8f || cal > 1.2f) {
        Serial.println("That is more than 20 % off the reading: check the divider instead.");
        return;
      }
      battery.scale = cal;
      prefs.putFloat("bcal", cal);
      battery.begin(cal);
    }
    Serial.printf("Battery: %s (calibration x%.3f)\n", battery.describe().c_str(), battery.scale);
  } else if (cmd == "/web") {
    printAddress();
  } else if (cmd == "/factory") {
    factoryReset();
  } else if (cmd == "/new") {
    reconnectFresh();
  } else if (cmd == "/mem") {
    printMemory();
  } else if (cmd == "/mic") {
    testMic();
  } else if (cmd == "/tone") {
    testTone();
  } else if (cmd == "/state") {
    dumpState();
  } else if (cmd == "/raw") {
    showRaw = !showRaw;
    Serial.printf("Raw messages %s.\n", showRaw ? "shown" : "hidden");
  } else {
    printHelp();
  }
}

void readSerial() {
  static char buf[512];
  static size_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (len) {
        buf[len] = '\0';
        handleLine(String(buf));
        len = 0;
      }
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }
}

// ---- Settings page --------------------------------------------------------------

String addressText() {
  return setupMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
}

void sendStatus() {
  JsonDocument doc;
  doc["mode"] = setupMode ? "ap" : "sta";
  doc["ssid"] = wifiSsid;
  doc["ip"] = addressText();
  doc["rssi"] = setupMode ? 0 : WiFi.RSSI();
  doc["gemini"] = ready;
  doc["model"] = model;
  doc["who"] = people[current].name;
  doc["heap"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024;
  doc["psram"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024;
  doc["up"] = millis() / 1000;
  doc["build"] = String(__DATE__) + " " + __TIME__;
  doc["volume"] = volumeIndex;
  doc["error"] = gemError;
  doc["hasKey"] = apiKey.length() > 0;  // the key itself never leaves the board
  doc["batt"] = battery.mv;
  doc["pct"] = battery.percent();
  doc["power"] = battery.usb() ? "usb" : battery.absent() ? "none" : battery.empty ? "empty" : battery.low ? "low" : "battery";
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void sendScan() {
  int n = WiFi.scanNetworks();
  JsonDocument doc;
  JsonArray list = doc.to<JsonArray>();
  for (int i = 0; i < n && i < 20; i++) {
    String name = WiFi.SSID(i);
    if (name.length()) list.add(name);
  }
  WiFi.scanDelete();
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

// Step 1: the network. It takes a restart to join it.
void saveWifi() {
  String ssid = server.arg("ssid"), pass = server.arg("pass");
  ssid.trim();
  if (!ssid.length()) {
    server.send(400, "text/plain", "Choose a Wi-Fi network");
    return;
  }
  if (ssid != wifiSsid || pass.length()) {  // a new network starts with its own password
    wifiSsid = ssid;
    wifiPass = pass;
    prefs.putString("ssid", wifiSsid);
    prefs.putString("pass", wifiPass);
  }
  server.send(200, "text/plain", "saved");
  restartAt = millis() + 1000;
}

// Step 2: the key and model. Needs no restart: the loop connects.
void saveGemini() {
  String key = server.arg("key"), mdl = server.arg("model");
  key.trim(); mdl.trim();
  if (!key.length() && !apiKey.length()) {
    server.send(400, "text/plain", "Paste the API key first");
    return;
  }
  if (key.length()) {
    apiKey = key;
    prefs.putString("key", apiKey);
  }
  if (mdl.length()) {
    model = mdl;
    prefs.putString("model", model);
  }
  pendingConnect = true;
  server.send(200, "text/plain", "saved");
}

void savePeople() {
  String body = server.arg("plain"), why;
  if (!applyPeople(body, why)) {
    server.send(400, "text/plain", why);
    return;
  }
  File f = LittleFS.open("/personalities.json", "w");
  if (!f) {
    server.send(500, "text/plain", "Could not write the file");
    return;
  }
  f.print(body);
  f.close();
  Serial.printf("Personalities saved from the page (%d).\n", peopleCount);
  server.send(200, "text/plain", "saved");
}

void startWeb() {
  server.on("/", HTTP_GET, []() { server.send(200, "text/html", PAGE); });
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/scan", HTTP_GET, sendScan);
  server.on("/api/wifi", HTTP_POST, saveWifi);
  server.on("/api/gemini", HTTP_POST, saveGemini);
  server.on("/api/volume", HTTP_POST, []() {
    setVolume(server.arg("i").toInt());
    server.send(200, "text/plain", "ok");
  });
  server.on("/api/people", HTTP_GET, []() {
    String json = LittleFS.begin(true) ? readPeopleFile() : "";
    server.send(200, "application/json", json.length() ? json : String(DEFAULT_PEOPLE));
  });
  server.on("/api/people", HTTP_POST, savePeople);
  server.on("/api/try", HTTP_POST, []() {
    int i = server.arg("i").toInt();
    if (!ready) {
      server.send(409, "text/plain", "Not connected to Gemini yet");
    } else if (i < 0 || i >= peopleCount) {
      server.send(400, "text/plain", "No such personality (save the list first)");
    } else {
      pendingTry = i;
      server.send(200, "text/plain", "ok");
    }
  });
  server.on("/update", HTTP_POST, []() {
    bool ok = !Update.hasError();
    server.send(ok ? 200 : 500, "text/plain", ok ? "Updated. Restarting..." : "Update failed");
    if (ok) restartAt = millis() + 1000;
  }, []() {
    HTTPUpload &up = server.upload();
    if (up.status == UPLOAD_FILE_START) {
      Serial.printf("Firmware update: %s\n", up.filename.c_str());
      stopSpeaker();
      Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (up.status == UPLOAD_FILE_WRITE) {
      Update.write(up.buf, up.currentSize);
    } else if (up.status == UPLOAD_FILE_END) {
      Serial.println(Update.end(true) ? "Firmware update: done." : "Firmware update: failed.");
    }
  });
  server.onNotFound([]() {  // phones probe a made-up address to find out if a page is waiting
    if (setupMode) {
      server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/");
      server.send(302, "text/plain", "");
    } else {
      server.send(404, "text/plain", "Not found");
    }
  });
  server.begin();
}

void startSetupNetwork() {
  setupMode = true;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("MysticPickle-setup");
  dns.start(53, "*", WiFi.softAPIP());  // every name leads here, so the phone opens the page by itself
  Serial.printf("\nSetup mode: on your phone join the Wi-Fi \"MysticPickle-setup\".\n"
                "The page should open by itself; if not, open http://%s\n", WiFi.softAPIP().toString().c_str());
}

void printAddress() {
  Serial.printf("Settings page: http://%s  or  http://mysticpickle.local\n", addressText().c_str());
}

void factoryReset() {
  prefs.clear();
  LittleFS.begin(true);
  LittleFS.remove("/personalities.json");
  Serial.println("Settings erased. Restarting in setup mode...");
  delay(500);
  ESP.restart();
}

// ---- Clips, battery, sleep -----------------------------------------------------

// Queues a clip from the board's files (24 kHz, 16-bit mono WAV, as Experiment 06 makes them).
bool playClip(const char *path) {
  if (muted || !LittleFS.begin(true)) return false;
  File f = LittleFS.open(path);
  if (!f) return false;
  WavInfo info;
  bool ok = readWavHeader(f, info) && info.rate == SPEAKER_RATE;
  if (ok) {
    uint8_t buf[1024];
    uint32_t left = info.dataBytes;
    while (left) {
      int n = f.read(buf, min<uint32_t>(left, sizeof(buf)));
      if (n <= 0) break;
      queueAudio(buf, n);
      left -= n;
    }
  } else {
    Serial.printf("%s: not a 24 kHz 16-bit mono WAV, skipped.\n", path);
  }
  f.close();
  return ok;
}

// A few soft notes, when there is no clip. Frequencies in Hz, each note 120 ms.
void playNotes(const uint16_t *hz, int count) {
  if (muted) return;
  static int16_t buf[SPEAKER_RATE * 120 / 1000];
  const int n = sizeof(buf) / 2;
  for (int k = 0; k < count; k++) {
    for (int i = 0; i < n; i++) {
      float env = min(1.0f, min(i, n - i) / 240.0f);  // 10 ms fade in and out
      buf[i] = (int16_t)(9000 * env * sinf(2 * PI * hz[k] * i / SPEAKER_RATE));
    }
    queueAudio((const uint8_t *)buf, sizeof(buf));
  }
}

void wakeSound() {
  static const uint16_t CHIME[] = {523, 659, 784};
  if (!playClip("/wake.wav")) playNotes(CHIME, 3);
}

// Wi-Fi setup was asked for: two low notes and a high one, unlike the wake sound.
void setupSound() {
  static const uint16_t ASK[] = {392, 392, 784};
  playNotes(ASK, 3);
}

void lowBatterySound() {
  static const uint16_t DOWN[] = {659, 523};
  if (!playClip("/low-battery.wav")) playNotes(DOWN, 2);
}

// Waits while the speaker still has something to say, up to `ms`.
void waitForSpeaker(uint32_t ms) {
  uint32_t t0 = millis();
  delay(50);
  while (millis() - t0 < ms && (speaking || speakerRing.used())) delay(20);
}

// Deep sleep until the talk button is pressed. Uses a few mA less than awake, but it is
// not off: the LED, mic and (without USE_AMP_SD) the amp still draw. Switch off to store it.
void sleepNow() {
  stopSpeaker();
  delay(60);
  if (ws.connected()) ws.close();
  if (WiFi.getMode() != WIFI_OFF) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
  led(0, 0, 0);
#if USE_AMP_SD
  digitalWrite(AMP_SD, LOW);
  gpio_hold_en((gpio_num_t)AMP_SD);
  gpio_deep_sleep_hold_en();
#endif
  pinMode(TALK_KEY, INPUT_PULLUP);
  delay(5);
  for (uint32_t up = millis(); millis() - up < BOOT_DEBOUNCE_MS; delay(5)) {
    if (digitalRead(TALK_KEY) == LOW) up = millis();  // let go first, or it wakes at once
  }
  rtc_gpio_pullup_en((gpio_num_t)TALK_KEY);
  rtc_gpio_pulldown_dis((gpio_num_t)TALK_KEY);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)TALK_KEY, 0);
  Serial.println("Sleeping. Press the button to wake (after charging).");
  Serial.flush();
  esp_deep_sleep_start();
}

void goodbye() {
  endTranscript();
  Serial.printf("\nBattery empty: %s. Saying goodbye, then deep sleep.\n", battery.describe().c_str());
  talkState = IDLE;
  bool spoke = false;
  if (ready) {
    sendQuestion("Your battery is almost empty and you are about to fall asleep. Say a very short goodbye.",
                 "battery");
    uint32_t t0 = millis();
    while (millis() - t0 < 12000 && (awaiting || speaking || speakerRing.used())) {
      if (ws.poll()) handleMessage();
      setLed(LED_ERROR);
      delay(5);
    }
    spoke = turn.answered;
  }
  if (!spoke) {
    lowBatterySound();
    waitForSpeaker(6000);
  }
  sleepNow();
}

void watchBattery() {
  if (battery.update()) {
    applyVolume();
    if (battery.empty) return goodbye();
    if (battery.low) {
      Serial.printf("Battery LOW: %s. Volume held at 40 %%. Charge it soon.\n", battery.describe().c_str());
      lastLowWarn = 0;  // warn now
    } else {
      Serial.printf("Battery OK again: %s\n", battery.describe().c_str());
    }
  }
  if (battery.low && talkState == IDLE && !awaiting && !speaking &&
      (!lastLowWarn || millis() - lastLowWarn > LOW_WARN_EVERY_MS)) {
    lastLowWarn = millis();
    lowBatterySound();
  }
  if (millis() - lastBattReport >= BATT_REPORT_MS) {
    lastBattReport = millis();
    Serial.printf("  battery: %s\n", battery.describe().c_str());
  }
}

// Gemini dropped while in use, or could not connect at start: try again, waiting longer each time.
void scheduleRetry() {
  retryAt = millis() + retryDelay;
  Serial.printf("Gemini: trying again in %lu s.\n", (unsigned long)(retryDelay / 1000));
  retryDelay = min<uint32_t>(retryDelay * 2, 60000);
}

void autoReconnect() {
  if (!wantSession || ready || setupMode || !apiKey.length()) return;
  if (!retryAt || (int32_t)(millis() - retryAt) < 0) return;
  if (talkState != IDLE || speaking || awaiting) return;
  retryAt = 0;
  if (connectGemini()) {
    wantSession = false;
    retryDelay = 2000;
  } else if (millis() - lastUse < 10 * 60000) {
    scheduleRetry();
  } else {
    wantSession = false;  // nobody is using it: the next press connects
    Serial.println("Gemini: giving up for now. The next press tries again.");
  }
}

// A lone tap while it was quiet: low, medium, high, low... One, two or three notes at the new volume.
void stepVolume() {
  static const char *const NAMES[] = {"low", "medium", "high"};
  static const uint16_t NOTES[] = {523, 659, 784};
  int level = nextTapLevel(volumeIndex);
  endTranscript();
  Serial.printf("Tap: volume %s. ", NAMES[level]);
  setVolume(TAP_VOLUMES[level]);
  beepUntil = millis() + 400 + 120 * (level + 1);  // up to 300 ms before it starts, then the notes
  playNotes(NOTES, level + 1);
}

// ---- The button at power-on -----------------------------------------------------

// Runs before anything slow. Also gives the Serial Monitor time to attach. The LED is teal while
// a press still counts, blinks blue while held, then solid blue (5 s) and red (15 s).
BootAction watchBootHold() {
  rtc_gpio_deinit((gpio_num_t)TALK_KEY);  // after deep sleep the pin still belongs to the wake-up circuit
  pinMode(TALK_KEY, INPUT_PULLUP);
  delay(20);  // let the pull-up settle
  BootHold hold;
  uint32_t t0 = millis();
  while (!hold.done()) {
    uint32_t now = millis();
    // Nobody pressing: go on after 1 s with a Serial Monitor, after 3 s without.
    if (hold.waiting() && now - t0 >= (Serial ? 1000u : 3000u)) break;
    if (hold.update(digitalRead(TALK_KEY) == LOW, now)) {
      unsigned long ms = hold.heldMs;
      switch (hold.stage) {
        case BootHold::COUNTING:    Serial.printf("[%8lu] power-on hold: button down\n", (unsigned long)now); break;
        case BootHold::SETUP_ARMED: Serial.printf("[%8lu] power-on hold: %lu ms, let go now for Wi-Fi setup\n", (unsigned long)now, ms); break;
        case BootHold::RESET_ARMED: Serial.printf("[%8lu] power-on hold: %lu ms, let go now for FACTORY RESET\n", (unsigned long)now, ms); break;
        default: break;
      }
    }
    switch (hold.stage) {
      case BootHold::WAITING:     led(0, 20, 10); break;
      case BootHold::COUNTING:    led(0, 0, (hold.heldMs / 200) % 2 ? 0 : 30); break;
      case BootHold::SETUP_ARMED: led(0, 0, 30); break;
      case BootHold::RESET_ARMED: led(40, 0, 0); break;
      default:                    led(0, 0, 0); break;
    }
    delay(5);
  }
  while (!Serial && millis() - t0 < 3000) delay(10);  // let the Serial Monitor attach
  BootAction action = hold.action();
  if (hold.stage == BootHold::STUCK) {
    Serial.println("Power-on hold: the button is down for 30 s. Stuck or shorted? Ignored, starting normally.");
  } else if (hold.stage == BootHold::RELEASED) {
    Serial.printf("Power-on hold: released after %lu ms -> %s\n", (unsigned long)hold.heldMs,
                  action == BOOT_SETUP ? "Wi-Fi setup" : action == BOOT_RESET ? "FACTORY RESET" : "normal start");
  }
  return action;
}

// ---- Main -----------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  bootKey.begin();
  brownedOut = esp_reset_reason() == ESP_RST_BROWNOUT;
  BootAction bootAction = watchBootHold();

  Serial.println("\n=== Mystic Pickle ===");
  Serial.printf("Built %s %s, debug lines %s\n", __DATE__, __TIME__, PICKLE_DEBUG ? "on" : "off");
  if (PICKLE_DEBUG) printLegend();
  if (brownedOut) Serial.println("The last restart was a BROWNOUT: the power dipped. Use less volume.");

  prefs.begin("pickle", false);
  battery.begin(prefs.getFloat("bcal", 1.0f));
  Serial.printf("Battery: %s\n", battery.describe().c_str());
  if (!battery.usb() && !battery.absent() && battery.mv < BATT_EMPTY_MV + 50) {
    Serial.println("Still too empty to start: charge it first.");
    for (int i = 0; i < 3; i++) {
      led(40, 0, 0);
      delay(200);
      led(0, 0, 0);
      delay(200);
    }
    sleepNow();
  }
  if (bootAction == BOOT_RESET) {
    for (int i = 0; i < 5; i++) {  // fast red blinks: erasing
      led(i % 2 ? 0 : 40, 0, 0);
      delay(120);
    }
    factoryReset();  // restarts
  }

  const char *problem = startAudio();
  while (problem) {
    Serial.println(problem);
    led(40, 0, 0);
    delay(1000);
    led(0, 0, 0);
    delay(1000);
  }
  buildFilter();
  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");
  apiKey = prefs.getString("key", "");
  model = prefs.getString("model", model);
  volumeIndex = constrain((int)prefs.getUChar("vol", volumeIndex), 0, N_VOLUMES - 1);
  applyVolume();
  loadPersonalities();
  listPeople();
  setLed(LED_STARTING);
  if (bootAction == BOOT_SETUP) setupSound();
  else wakeSound();  // plays while Wi-Fi connects

  bool online = bootAction != BOOT_SETUP && wifiSsid.length() && connectWifi();
  if (online) {
    MDNS.begin("mysticpickle");
    MDNS.addService("http", "tcp", 80);
  } else {
    startSetupNetwork();
  }
  startWeb();
  if (online) {
    printAddress();
    lastUse = millis();
    if (apiKey.length() && !connectGemini()) {
      wantSession = true;
      scheduleRetry();
    } else if (!apiKey.length()) Serial.println("No Gemini API key yet: open the settings page and add one.");
  }
  handled = presses;  // forget presses made while starting up
  printHelp();
  lastBattReport = millis();
}

void loop() {
  server.handleClient();
  if (setupMode) dns.processNextRequest();
  if (restartAt && millis() > restartAt) ESP.restart();
  if (pendingConnect && talkState == IDLE && !setupMode) {
    pendingConnect = false;
    ws.close();
    resumeHandle = "";
    connectGemini();
  }
  if (pendingTry >= 0 && talkState == IDLE) {
    int i = pendingTry;
    pendingTry = -1;
    switchTo(i);
  }
  if (talkState == IDLE) readSerial();
  handleTalk();
  if (talkState == IDLE && presses == handled && taps.volumeStep(millis())) stepVolume();
  if (ws.poll()) handleMessage();  // one per pass, so a tap stops a long answer at once

  if (ready && !ws.connected()) {
    disconnected();
    printClose();
    if (millis() - lastUse < QUIET_HANGUP_MS) {  // in use: a real drop, not the quiet hang-up
      wantSession = true;
      retryDelay = 1000;
      scheduleRetry();
    } else {
      Serial.println("The next press reconnects. (Gemini hangs up after 2 quiet minutes.)");
    }
  }
  autoReconnect();
  watchBattery();
  watchChanges();
  if (awaiting && talkState == IDLE && turn.emptyEndAt && !turn.answered &&
      millis() - turn.emptyEndAt > EMPTY_TURN_MS) {
    awaiting = false;
    endTranscript();
    Serial.println("  Gemini ended the turn without an answer: it probably heard nothing it understood.");
    dumpState();
  }
  if (goingAway && talkState == IDLE && !awaiting) {
    Serial.println("Gemini: this connection is about to end, moving to a new one.");
    ws.close();
    connectGemini();
  }
  if (awaiting && talkState == IDLE && millis() - turn.sentAt > REPLY_TIMEOUT_MS) {
    awaiting = dropReply = false;
    endTranscript();
    Serial.printf("  no end of answer after %lu s\n", (unsigned long)(REPLY_TIMEOUT_MS / 1000));
    dumpState();
  }
  if (stopAt && stoppedMs.load() >= stopAt) {
    Serial.printf("  stopped: the speaker obeyed %lu ms after the press (the amp's own buffer adds a few more)\n",
                  (unsigned long)(stoppedMs.load() - stopAt));
    stopAt = 0;
  }
  if (bootKey.update() && bootKey.down) {
    brownedOut = false;
    setVolume((volumeIndex + 1) % N_VOLUMES);
  }

  showLed();
  delay(1);
}
