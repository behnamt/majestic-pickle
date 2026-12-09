// Mystic Pickle - Experiment 02: gesture lab
// Board: Waveshare ESP32-S3-Zero, USB CDC On Boot = Enabled.
// No wiring: the BOOT button (GPIO0) stands in for the pickle's button and the
// onboard WS2812 LED (GPIO21) shows what was recognised.
// Serial Monitor: 115200 baud, line ending "Newline". Type "help" for commands.

#include "Button.h"

const uint8_t LED_PIN    = 21;  // onboard WS2812
const uint8_t BUTTON_PIN = 0;   // BOOT button, LOW when pressed

// ---- Types and state (kept above all functions for the Arduino preprocessor) --

struct Rgb { uint8_t r, g, b; };

const Rgb OFF    = {0, 0, 0};
const Rgb IDLE   = {1, 5, 0};     // dim pickle green
const Rgb DOWN   = {8, 8, 8};     // pressed, gesture not decided yet
const Rgb TAP    = {40, 40, 40};  // white
const Rgb DOUBLE = {0, 0, 50};    // blue
const Rgb TRIPLE = {30, 0, 40};   // purple
const Rgb SENT   = {30, 20, 0};   // yellow: question sent
const Rgb WARN   = {50, 0, 0};    // red

enum Gesture { G_NONE = -1, G_TAP, G_DOUBLE, G_TRIPLE, G_HOLD, G_LONG, G_COUNT };
const char *GESTURE_NAMES[G_COUNT] = {"tap", "double", "triple", "hold", "long"};
const char *GESTURE_HOW[G_COUNT] = {
  "single taps", "double taps", "triple taps",
  "holds (about 1 s, then let go)", "long holds (keep holding until it blinks red)"};

Button button(BUTTON_PIN);

bool holding = false;   // HoldStart seen during this press
bool warned = false;    // HoldWarning seen during this press
bool longDone = false;  // LongHold seen during this press
Rgb flashColor = OFF;
uint32_t flashUntil = 0;

int drillTarget = G_NONE;
int drillTries = 0, drillDone = 0, drillHits = 0;

// ---- LED --------------------------------------------------------------------

void flash(Rgb c) {
  flashColor = c;
  flashUntil = millis() + 300;
}

void showLed() {
  static uint32_t lastUpdate = 0;
  static Rgb shown = {1, 1, 1};  // not a colour used below, so the first call writes
  uint32_t now = millis();
  if (now - lastUpdate < 20) return;  // 50 Hz is plenty and keeps loop() fast
  lastUpdate = now;

  Rgb c;
  if ((int32_t)(flashUntil - now) > 0) c = flashColor;
  else if (!button.isDown())           c = IDLE;
  else if (longDone)                   c = (now / 100) % 2 ? WARN : OFF;  // powering off
  else if (warned)                     c = WARN;
  else if (holding) {                  // listening: green breathing
    float phase = (now % 1500) / 1500.0f * TWO_PI;
    c = Rgb{0, (uint8_t)(8 + 40 * (0.5f - 0.5f * cosf(phase))), 0};
  }
  else                                 c = DOWN;

  if (c.r != shown.r || c.g != shown.g || c.b != shown.b) {
    rgbLedWrite(LED_PIN, c.r, c.g, c.b);
    shown = c;
  }
}

// ---- Log ----------------------------------------------------------------------

void say(const char *text) { Serial.printf("%8.2f  %s\n", millis() / 1000.0, text); }

void logPress() {
  static uint32_t glitchesSeen = 0;
  uint32_t glitches = button.glitches() - glitchesSeen;
  glitchesSeen = button.glitches();

  Serial.printf("%8.2f    press %4lu ms", millis() / 1000.0, (unsigned long)button.lastPressMs());
  if (button.lastGapMs()) Serial.printf(", after a %lu ms gap", (unsigned long)button.lastGapMs());
  if (glitches) Serial.printf(", %lu glitches filtered", (unsigned long)glitches);
  Serial.println();
}

void printTiming() {
  const ButtonTiming &t = button.timing;
  Serial.printf("Timing: debounce %lu ms, hold %lu ms, gap %lu ms, warn %lu ms, long %lu ms\n",
                (unsigned long)t.debounceMs, (unsigned long)t.holdMs, (unsigned long)t.tapGapMs,
                (unsigned long)t.warnMs, (unsigned long)t.longHoldMs);
  if (!(t.holdMs < t.warnMs && t.warnMs < t.longHoldMs)) {
    Serial.println("  Note: expected hold < warn < long.");
  }
}

void printHelp() {
  Serial.println(
    "\nCommands (Serial Monitor line ending: Newline):\n"
    "  show                                     current timings\n"
    "  debounce | hold | gap | warn | long <ms>  change one timing, e.g. \"gap 350\"\n"
    "  drill <tap|double|triple|hold|long> [n]  score n tries of one gesture (default 20)\n"
    "  stop                                     end the drill\n"
    "  help                                     this list\n");
}

// ---- Drills -------------------------------------------------------------------

// The gesture an event finishes, for scoring. HoldStart and HoldWarning finish nothing.
Gesture finishedGesture(ButtonEvent e) {
  switch (e) {
    case ButtonEvent::Tap:       return G_TAP;
    case ButtonEvent::DoubleTap: return G_DOUBLE;
    case ButtonEvent::TripleTap: return G_TRIPLE;
    case ButtonEvent::HoldEnd:   return G_HOLD;
    case ButtonEvent::LongHold:  return G_LONG;
    default:                     return G_NONE;
  }
}

void startDrill(String arg) {
  int space = arg.indexOf(' ');
  String name = space < 0 ? arg : arg.substring(0, space);
  long tries = space < 0 ? 20 : arg.substring(space + 1).toInt();
  for (int g = 0; g < G_COUNT; g++) {
    if (name == GESTURE_NAMES[g]) {
      drillTarget = g;
      drillTries = tries > 0 ? tries : 20;
      drillDone = drillHits = 0;
      Serial.printf("\nDrill: do %d %s, one at a time. Wait for the flash between tries.\n\n",
                    drillTries, GESTURE_HOW[g]);
      return;
    }
  }
  Serial.println("Drill which gesture? tap, double, triple, hold or long.");
}

void scoreDrill(Gesture g) {
  if (drillTarget == G_NONE || g == G_NONE) return;
  drillDone++;
  if (g == drillTarget) {
    drillHits++;
    Serial.printf("            drill %d/%d: ok\n", drillDone, drillTries);
  } else {
    Serial.printf("            drill %d/%d: MISS (wanted %s)\n", drillDone, drillTries,
                  GESTURE_NAMES[drillTarget]);
  }
  if (drillDone == drillTries) {
    Serial.printf("\nDrill %s: %d/%d recognised. %s\n\n", GESTURE_NAMES[drillTarget], drillHits,
                  drillTries, drillHits == drillTries ? "PASS" : "Adjust a timing and try again.");
    drillTarget = G_NONE;
  }
}

// ---- Gestures -----------------------------------------------------------------

void onEvent(ButtonEvent e) {
  switch (e) {
    case ButtonEvent::Tap:         flash(TAP);      say("TAP          -> interrupt the answer"); break;
    case ButtonEvent::DoubleTap:   flash(DOUBLE);   say("DOUBLE TAP   -> next personality"); break;
    case ButtonEvent::TripleTap:   flash(TRIPLE);   say("TRIPLE TAP   -> speak web address"); break;
    case ButtonEvent::HoldStart:   holding = true;  say("HOLD START   -> listening..."); break;
    case ButtonEvent::HoldWarning: warned = true;   say("HOLD WARNING -> yawn; let go now to keep it a question"); break;
    case ButtonEvent::LongHold:    longDone = true; say("LONG HOLD    -> power off (simulated)"); break;
    case ButtonEvent::HoldEnd:     flash(SENT);     say("HOLD END     -> send the question"); break;
    default: return;
  }
  scoreDrill(finishedGesture(e));
}

// ---- Serial commands ----------------------------------------------------------

void handleCommand(String line) {
  line.trim();
  line.toLowerCase();
  int space = line.indexOf(' ');
  String cmd = space < 0 ? line : line.substring(0, space);
  String arg = space < 0 ? "" : line.substring(space + 1);
  arg.trim();

  ButtonTiming &t = button.timing;
  uint32_t *field = nullptr;
  if (cmd == "debounce")  field = &t.debounceMs;
  else if (cmd == "hold") field = &t.holdMs;
  else if (cmd == "gap")  field = &t.tapGapMs;
  else if (cmd == "warn") field = &t.warnMs;
  else if (cmd == "long") field = &t.longHoldMs;

  if (field) {
    long ms = arg.toInt();
    if (ms <= 0) {
      Serial.println("Give a time in ms, e.g. \"gap 350\".");
      return;
    }
    *field = ms;
    printTiming();
  } else if (cmd == "show") {
    printTiming();
  } else if (cmd == "drill") {
    startDrill(arg);
  } else if (cmd == "stop") {
    if (drillTarget != G_NONE) {
      Serial.printf("Drill stopped: %d/%d so far.\n", drillHits, drillDone);
      drillTarget = G_NONE;
    }
  } else if (cmd == "help") {
    printHelp();
  } else {
    Serial.printf("Unknown command \"%s\". Type help.\n", line.c_str());
  }
}

void readSerial() {
  static char buf[48];
  static uint8_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (len) {
        buf[len] = '\0';
        handleCommand(String(buf));
        len = 0;
      }
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }
}

// ---- Main ---------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  button.begin();
  rgbLedWrite(LED_PIN, 0, 0, 0);

  // Give the Serial Monitor time to attach after USB enumerates.
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);

  Serial.println("\n=== Mystic Pickle: gesture lab ===");
  Serial.println("BOOT is the pickle's button: tap, double tap, triple tap, hold, or hold 10 s.");
  printTiming();
  printHelp();
}

void loop() {
  ButtonEvent e = button.update();
  if (button.justPressed()) holding = warned = longDone = false;
  if (button.justReleased()) logPress();
  onEvent(e);

  readSerial();
  showLed();
  delay(1);
}
