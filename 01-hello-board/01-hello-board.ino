// Mystic Pickle - Experiment 01: hello board
// Board: Waveshare ESP32-S3-Zero, USB CDC On Boot = Enabled, PSRAM = Enabled.
// No wiring: uses the onboard WS2812 LED (GPIO21) and BOOT button (GPIO0).

#include <WiFi.h>

const uint8_t LED_PIN  = 21;   // onboard WS2812 (variant sets RGB color order)
const uint8_t BUTTON_PIN = 0;  // BOOT button, LOW when pressed

void led(uint8_t r, uint8_t g, uint8_t b) { rgbLedWrite(LED_PIN, r, g, b); }

void printChipInfo() {
  Serial.println("\n=== Mystic Pickle: hello board ===");
  Serial.printf("Chip:   %s rev %d, %d cores @ %lu MHz\n",
                ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores(),
                (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Flash:  %lu KB\n", (unsigned long)(ESP.getFlashChipSize() / 1024));
  if (psramFound()) {
    Serial.printf("PSRAM:  %lu KB total, %lu KB free\n",
                  (unsigned long)(ESP.getPsramSize() / 1024),
                  (unsigned long)(ESP.getFreePsram() / 1024));
  } else {
    Serial.println("PSRAM:  NOT FOUND (check Tools > PSRAM = Enabled)");
  }
  Serial.printf("Heap:   %lu KB free\n", (unsigned long)(ESP.getFreeHeap() / 1024));
  Serial.printf("MAC:    %s\n", WiFi.macAddress().c_str());
}

void scanWifi() {
  Serial.println("\nScanning Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  int n = WiFi.scanNetworks();
  if (n <= 0) { Serial.println("No networks found."); return; }
  for (int i = 0; i < n; i++) {
    Serial.printf("%2d  %-32s  ch %2ld  %4ld dBm\n", i + 1, WiFi.SSID(i).c_str(),
                  (long)WiFi.channel(i), (long)WiFi.RSSI(i));
  }
  WiFi.scanDelete();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Color check: should be red, then green, then blue.
  led(40, 0, 0); delay(400);
  led(0, 40, 0); delay(400);
  led(0, 0, 40); delay(400);
  led(0, 0, 0);

  // Give the Serial Monitor time to attach after USB enumerates.
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);

  printChipInfo();
  scanWifi();
  Serial.println("\nPress BOOT to test the button.");
}

void loop() {
  static bool wasPressed = false;
  static uint32_t presses = 0;

  bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed && !wasPressed) {
    presses++;
    Serial.printf("BOOT pressed (%lu)\n", (unsigned long)presses);
    led(40, 0, 40);  // purple flash
    delay(150);
  }
  wasPressed = pressed;

  // Breathe pickle green.
  float phase = (millis() % 3000) / 3000.0f * TWO_PI;
  uint8_t g = 4 + (uint8_t)(18 * (0.5f - 0.5f * cosf(phase)));
  led(g / 4, g, 0);
  delay(20);
}
