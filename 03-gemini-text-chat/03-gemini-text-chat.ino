// Mystic Pickle - Experiment 03: Gemini text chat
// Board: Waveshare ESP32-S3-Zero, USB CDC On Boot = Enabled, PSRAM = Enabled.
// Library: ArduinoJson 7 (Library Manager).
// Setup: copy secrets.example.h to secrets.h and fill it in.
// Serial Monitor: 115200 baud, line ending "Newline". Type a question, or /help.
//
// Gemini Live's conversational models only answer in audio. So this asks for
// AUDIO plus a transcript of it, prints the transcript and throws the audio away
// (counting how much arrived, for Experiment 10).

#include <WiFi.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include "WsClient.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copy secrets.example.h to secrets.h (in this folder) and fill it in."
#endif

const uint8_t LED_PIN = 21;  // onboard WS2812
const char *GEMINI_HOST = "generativelanguage.googleapis.com";
const char *GEMINI_PATH =
  "/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=";
const char *SYSTEM_PROMPT =
  "You are the Mystic Pickle, an ancient and slightly sarcastic pickle who lives in a jar "
  "and answers questions. Keep every answer to one to three short sentences.";
const uint32_t REPLY_TIMEOUT_MS = 30000;

// ---- State (kept above all functions for the Arduino preprocessor) -------------

struct Turn {
  uint32_t sentAt = 0, firstText = 0, firstAudio = 0;
  uint32_t audioBytes = 0, bytesIn = 0, largest = 0, messages = 0;
  long promptTokens = -1, responseTokens = -1, totalTokens = -1;
};

WsClient ws;
String model = GEMINI_MODEL;
bool ready = false;    // setupComplete received on this connection
bool waiting = false;  // a question is waiting for its answer to finish
bool showRaw = false;
int turnCount = 0;
Turn turn;
JsonDocument filter;   // the parts of server messages this sketch reads

// ---- LED and memory -------------------------------------------------------------

void led(uint8_t r, uint8_t g, uint8_t b) {
  static uint32_t shown = 0xFFFFFFFF;
  uint32_t c = (r << 16) | (g << 8) | b;
  if (c != shown) {
    rgbLedWrite(LED_PIN, r, g, b);
    shown = c;
  }
}

void showLed() {
  uint32_t now = millis();
  if (!ready)        led(30, 0, 0);                                // red: not connected
  else if (waiting)  (now / 250) % 2 ? led(30, 20, 0) : led(0, 0, 0);  // yellow blink: answering
  else               led(0, 6, 0);                                 // dim green: ready
}

void printMemory(const char *when) {
  Serial.printf("  memory %s: heap %u KB free (largest block %u KB, lowest ever %u KB), PSRAM %u KB free\n",
                when,
                (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
                (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024),
                (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024),
                (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
}

// ---- Gemini ---------------------------------------------------------------------

String setupMessage() {
  JsonDocument doc;
  JsonObject setup = doc["setup"].to<JsonObject>();
  setup["model"] = "models/" + model;
  setup["generationConfig"]["responseModalities"].add("AUDIO");
  setup["systemInstruction"]["parts"][0]["text"] = SYSTEM_PROMPT;
  setup["outputAudioTranscription"].to<JsonObject>();  // {} turns on the transcript
  String out;
  serializeJson(doc, out);
  return out;
}

void buildFilter() {
  filter["setupComplete"] = true;
  filter["serverContent"]["outputTranscription"]["text"] = true;
  filter["serverContent"]["turnComplete"] = true;
  filter["serverContent"]["interrupted"] = true;
  filter["usageMetadata"]["promptTokenCount"] = true;
  filter["usageMetadata"]["responseTokenCount"] = true;
  filter["usageMetadata"]["totalTokenCount"] = true;
  filter["goAway"] = true;
}

void printClose() {
  Serial.printf("Gemini: connection closed, code %u: %s\n", ws.closeCode(),
                ws.closeReason()[0] ? ws.closeReason() : "(no reason given)");
  Serial.println("  If the reason mentions the model, check the ID in AI Studio and try /model <id>.");
}

bool connectWifi() {
  Serial.println("Wi-Fi: joining...");
  led(30, 20, 0);
  uint32_t t0 = millis();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(50);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("Wi-Fi: failed (status %d). Check WIFI_SSID and WIFI_PASSWORD in secrets.h.\n",
                  (int)WiFi.status());
    return false;
  }
  Serial.printf("Wi-Fi: connected in %lu ms, signal %d dBm\n", (unsigned long)(millis() - t0),
                (int)WiFi.RSSI());
  return true;
}

bool connectGemini() {
  ready = waiting = false;
  if (WiFi.status() != WL_CONNECTED && !connectWifi()) return false;

  Serial.printf("\nGemini: connecting, model %s\n", model.c_str());
  led(30, 20, 0);
  printMemory("before TLS");
  uint32_t t0 = millis();
  String path = String(GEMINI_PATH) + GEMINI_API_KEY;
  if (!ws.connect(GEMINI_HOST, path.c_str())) {
    Serial.printf("Gemini: %s\n", ws.error().c_str());
    return false;
  }
  uint32_t tOpen = millis();
  Serial.printf("Gemini: WebSocket open in %lu ms\n", (unsigned long)(tOpen - t0));
  printMemory("with TLS open");

  ws.sendText(setupMessage());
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
  Serial.printf("Gemini: ready, %lu ms after starting to connect. Type a question.\n",
                (unsigned long)(millis() - t0));
  printMemory("after setup");
  return true;
}

void sendQuestion(const String &text) {
  if (!ready) {
    Serial.println("Not connected: reconnecting first (the pickle forgets the chat so far).");
    if (!connectGemini()) return;
  }
  if (waiting) Serial.println("  (the new question interrupts the answer in progress)");

  JsonDocument doc;
  JsonObject content = doc["clientContent"].to<JsonObject>();
  JsonObject userTurn = content["turns"].add<JsonObject>();
  userTurn["role"] = "user";
  userTurn["parts"][0]["text"] = text;
  content["turnComplete"] = true;
  String out;
  serializeJson(doc, out);

  turn = Turn();
  turn.sentAt = millis();
  turnCount++;
  Serial.printf("\nYou (%d): %s\n", turnCount, text.c_str());
  if (!ws.sendText(out)) {
    Serial.println("  sending failed");
    return;
  }
  waiting = true;
}

// Length of every "data" string in a message: the base64 audio.
size_t base64Chars(const char *msg) {
  size_t total = 0;
  const char *p = msg;
  while ((p = strstr(p, "\"data\"")) != nullptr) {
    const char *open = strchr(p + 6, '"');
    if (!open) break;
    const char *close = strchr(open + 1, '"');
    if (!close) break;
    total += close - open - 1;
    p = close + 1;
  }
  return total;
}

long since(uint32_t t) { return t ? (long)(t - turn.sentAt) : -1; }

void finishTurn() {
  waiting = false;
  Serial.println();
  Serial.printf("  turn %d: first words %ld ms, first audio %ld ms, done %ld ms\n", turnCount,
                since(turn.firstText), since(turn.firstAudio), since(millis()));
  Serial.printf("  received %.1f s of audio in %lu messages, %lu KB (largest message %lu KB)\n",
                turn.audioBytes / 48000.0, (unsigned long)turn.messages,
                (unsigned long)(turn.bytesIn / 1024), (unsigned long)(turn.largest / 1024));
  if (turn.totalTokens >= 0) {
    Serial.printf("  tokens: prompt %ld, response %ld, total %ld\n", turn.promptTokens,
                  turn.responseTokens, turn.totalTokens);
  }
  if (ws.skippedMessages()) {
    Serial.printf("  %lu messages were too big and skipped\n", (unsigned long)ws.skippedMessages());
  }
  printMemory("after turn");
}

void handleMessage() {
  const char *msg = ws.message();
  size_t len = ws.messageLength();
  uint32_t now = millis();
  if (showRaw) Serial.printf("  raw %u bytes: %.160s\n", (unsigned)len, msg);

  if (waiting) {
    turn.messages++;
    turn.bytesIn += len;
    if (len > turn.largest) turn.largest = len;
    size_t audio = base64Chars(msg) * 3 / 4;  // 24 kHz 16-bit mono PCM
    if (audio) {
      turn.audioBytes += audio;
      if (!turn.firstAudio) turn.firstAudio = now;
    }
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
    const char *text = content["outputTranscription"]["text"];
    if (text) {
      if (waiting && !turn.firstText) {
        turn.firstText = now;
        Serial.print("Pickle: ");
      }
      Serial.print(text);
    }
    if (content["interrupted"] | false) Serial.print(" [interrupted]");
    if ((content["turnComplete"] | false) && waiting) finishTurn();
  }

  JsonObject usage = doc["usageMetadata"];
  if (!usage.isNull()) {
    turn.promptTokens = usage["promptTokenCount"] | -1L;
    turn.responseTokens = usage["responseTokenCount"] | -1L;
    turn.totalTokens = usage["totalTokenCount"] | -1L;
  }

  if (!doc["goAway"].isNull()) {
    const char *left = doc["goAway"]["timeLeft"] | "?";
    Serial.printf("\nGemini: goAway, the server will close this connection in %s.\n", left);
  }
}

// ---- Serial ---------------------------------------------------------------------

void printHelp() {
  Serial.println(
    "\nType a question and press Enter. Commands:\n"
    "  /model [id]   show the model, or switch to another and reconnect\n"
    "  /reconnect    start a fresh session\n"
    "  /mem          print memory now\n"
    "  /raw          show or hide the start of every message from the server\n"
    "  /help         this list\n");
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

  if (cmd == "/model") {
    if (!arg.length()) {
      Serial.printf("Model: %s\n", model.c_str());
      return;
    }
    if (arg.startsWith("models/")) arg = arg.substring(7);
    model = arg;
    ws.close();
    connectGemini();
  } else if (cmd == "/reconnect") {
    ws.close();
    connectGemini();
  } else if (cmd == "/mem") {
    printMemory("now");
  } else if (cmd == "/raw") {
    showRaw = !showRaw;
    Serial.printf("Raw messages %s.\n", showRaw ? "shown" : "hidden");
  } else if (cmd == "/help") {
    printHelp();
  } else {
    Serial.printf("Unknown command %s. Type /help.\n", cmd.c_str());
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

// ---- Main -----------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  led(0, 0, 0);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);  // let the Serial Monitor attach

  Serial.println("\n=== Mystic Pickle: Gemini text chat ===");
  buildFilter();
  printMemory("at start");
  if (connectWifi()) connectGemini();
  printHelp();
}

void loop() {
  readSerial();
  while (ws.poll()) handleMessage();

  if (ready && !ws.connected()) {
    ready = waiting = false;
    printClose();
    Serial.println("Type a question to reconnect, or /reconnect.");
  }
  if (waiting && millis() - turn.sentAt > REPLY_TIMEOUT_MS) {
    waiting = false;
    Serial.printf("\n  no end of answer after %lu s\n", (unsigned long)(REPLY_TIMEOUT_MS / 1000));
  }

  showLed();
  delay(1);
}
