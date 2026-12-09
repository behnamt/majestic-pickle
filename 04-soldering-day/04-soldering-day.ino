// Mystic Pickle - Experiment 04: solder check
// Board: Waveshare ESP32-S3-Zero with freshly soldered headers, pushed into the
// breadboard with NOTHING else plugged in. USB CDC On Boot = Enabled.
//
// 1. Bridge test, at start: finds header pins shorted to each other, to GND, or
//    to 3V3/5V. Only the chip's weak pull-up currents flow, so it is safe.
// 2. Touch test: push one end of a jumper wire into the GND pin's row. Push the
//    other end into each GPIO pin's row in turn: every pin that answers has a
//    working joint. Then move the wire from the GND row to the 3V3 row and touch
//    any GPIO row, which proves the 3V3 joint.
// Never touch the wire to the 5V row. Press BOOT to start over.

const uint8_t LED_PIN    = 21;  // onboard WS2812
const uint8_t BUTTON_PIN = 0;   // BOOT button, LOW when pressed

// Header GPIOs in board order, from the USB-C end: left row (after 5V, GND, 3V3), then right row.
const uint8_t PINS[] = {1, 2, 3, 4, 5, 6, 43, 44, 13, 12, 11, 10, 9, 8, 7};
const int N = sizeof(PINS);

enum Problem : uint8_t { NONE, TO_POWER, TO_GND };
enum Phase : uint8_t { GND_TOUCH, V3_TOUCH, DONE };

Problem problem[N];
bool touched[N];
int problems = 0, touchedCount = 0, testable = 0;
Phase phase = GND_TOUCH;
uint32_t flashUntil = 0;

void led(uint8_t r, uint8_t g, uint8_t b) {
  static uint32_t shown = 0xFFFFFFFF;
  uint32_t c = (r << 16) | (g << 8) | b;
  if (c != shown) {
    rgbLedWrite(LED_PIN, r, g, b);
    shown = c;
  }
}

// Pins with a short to power or GND are left floating, so nothing fights them.
void setTestablePins(uint8_t mode) {
  for (int i = 0; i < N; i++) pinMode(PINS[i], problem[i] == NONE ? mode : INPUT);
  delay(5);
}

void bridgeTest() {
  problems = 0;
  for (int i = 0; i < N; i++) problem[i] = NONE;
  Serial.println("\nBridge test (nothing else may be plugged into the breadboard)...");

  // 1. With pull-downs every pin should read LOW. HIGH means it touches 3V3 or 5V.
  setTestablePins(INPUT_PULLDOWN);
  for (int i = 0; i < N; i++) {
    if (digitalRead(PINS[i]) == HIGH) {
      problem[i] = TO_POWER;
      problems++;
      Serial.printf("  PROBLEM: GPIO%d is shorted to 3V3 or 5V. Unplug USB and fix this first!\n", PINS[i]);
    }
  }

  // 2. With pull-ups every pin should read HIGH. LOW means it touches GND.
  setTestablePins(INPUT_PULLUP);
  for (int i = 0; i < N; i++) {
    if (problem[i] == NONE && digitalRead(PINS[i]) == LOW) {
      problem[i] = TO_GND;
      problems++;
      Serial.printf("  PROBLEM: GPIO%d is shorted to GND.\n", PINS[i]);
    }
  }

  // 3. Pull one pin LOW at a time. Any other pin that follows it is bridged to it.
  for (int i = 0; i < N; i++) {
    if (problem[i] != NONE) continue;
    pinMode(PINS[i], OUTPUT);
    digitalWrite(PINS[i], LOW);
    delay(1);
    for (int j = i + 1; j < N; j++) {
      if (problem[j] == NONE && digitalRead(PINS[j]) == LOW) {
        problems++;
        Serial.printf("  PROBLEM: GPIO%d and GPIO%d are connected (a solder bridge?)\n", PINS[i], PINS[j]);
      }
    }
    pinMode(PINS[i], INPUT_PULLUP);
  }

  setTestablePins(INPUT_PULLUP);
  if (problems == 0) {
    Serial.println("  No shorts found.");
  } else {
    Serial.printf("  %d problem%s found. Fix, then press BOOT to test again.\n", problems,
                  problems == 1 ? "" : "s");
  }
}

void printRemaining() {
  Serial.print("  Still to touch:");
  for (int i = 0; i < N; i++) {
    if (problem[i] == NONE && !touched[i]) Serial.printf(" GPIO%d", PINS[i]);
  }
  Serial.println();
}

void startTouchTest() {
  phase = GND_TOUCH;
  touchedCount = testable = 0;
  for (int i = 0; i < N; i++) {
    touched[i] = false;
    if (problem[i] == NONE) testable++;
  }
  setTestablePins(INPUT_PULLUP);
  Serial.println("\nTouch test, part 1: push one end of a jumper wire into a free hole in the GND row.");
  Serial.println("Push the other end into each GPIO row in turn. Keep it away from the 5V and 3V3 rows.");
  printRemaining();
}

void pollTouch() {
  if (phase == GND_TOUCH) {
    for (int i = 0; i < N; i++) {
      if (problem[i] != NONE || touched[i] || digitalRead(PINS[i]) != LOW) continue;
      touched[i] = true;
      touchedCount++;
      flashUntil = millis() + 200;
      Serial.printf("  GPIO%d ok (%d of %d)\n", PINS[i], touchedCount, testable);
      if (touchedCount < testable) printRemaining();
    }
    if (touchedCount == testable) {
      phase = V3_TOUCH;
      setTestablePins(INPUT_PULLDOWN);
      Serial.println("\nAll GPIO joints conduct, and so does GND: every touch went through it.");
      Serial.println("Touch test, part 2: move the wire's end from the GND row to the 3V3 row,");
      Serial.println("then touch the other end to any GPIO row. Never the 5V row.");
    }
  } else if (phase == V3_TOUCH) {
    for (int i = 0; i < N; i++) {
      if (problem[i] != NONE || digitalRead(PINS[i]) != HIGH) continue;
      phase = DONE;
      flashUntil = millis() + 200;
      Serial.printf("  3V3 reached GPIO%d: the 3V3 joint is good.\n", PINS[i]);
      if (problems) {
        Serial.println("\nDone, but the bridge test found problems: fix them and press BOOT.");
      } else {
        Serial.println("\nDone: every header joint works except 5V, which Experiment 05 uses for the amp.");
      }
      break;
    }
  }
}

void showLed() {
  if ((int32_t)(flashUntil - millis()) > 0) led(0, 40, 0);  // green flash: a pin answered
  else if (problems)                         led(40, 0, 0);  // red: the bridge test found something
  else if (phase == GND_TOUCH)               led(0, 0, 12);  // blue: touch the GPIO rows
  else if (phase == V3_TOUCH)                led(12, 8, 0);  // yellow: touch with 3V3
  else                                       led(0, 25, 0);  // green: all good
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  led(0, 0, 0);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);  // let the Serial Monitor attach

  Serial.println("\n=== Mystic Pickle: solder check ===");
  bridgeTest();
  startTouchTest();
}

void loop() {
  static bool bootWasDown = false;
  bool bootDown = digitalRead(BUTTON_PIN) == LOW;
  if (bootDown && !bootWasDown) {
    delay(30);  // let the button settle
    bridgeTest();
    startTouchTest();
  }
  bootWasDown = bootDown;

  pollTouch();
  showLed();
  delay(5);
}
