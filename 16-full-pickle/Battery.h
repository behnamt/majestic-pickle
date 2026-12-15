// Battery.h - the LiPo's voltage, read through the 100k/100k divider on GPIO2.
// GPIO2 is on ADC1, which keeps working while Wi-Fi is on (ADC2 does not).
//
// The divider halves the battery: 4.2 V full reads 2.1 V on the pin.
// With the switch off and USB in the S3-Zero, the rail carries USB's 5 V (the 5V pin is VBUS),
// so anything above 4.3 V means "on USB, battery not in use".

#pragma once
#include <Arduino.h>

const uint8_t BATT_PIN = 2;
const uint32_t BATT_LOW_MV = 3500;       // warn, and cap the volume
const uint32_t BATT_LOW_CLEAR_MV = 3600; // back above this: the warning is over (charged)
const uint32_t BATT_EMPTY_MV = 3350;     // say goodbye and sleep
const uint32_t BATT_USB_MV = 4300;       // above this it is USB, not a LiPo
const uint32_t BATT_SAMPLE_MS = 250;
const uint32_t BATT_HOLD_MS = 10000;     // a level must last this long: loud words make the voltage dip

struct Battery {
  static const int N = 16;       // 16 readings, 250 ms apart: a 4 s average
  uint32_t samples[N] = {0};
  int count = 0, at = 0;
  float scale = 1.0f;            // calibration: true mV / measured mV (/bat <mV> sets it)
  uint32_t mv = 0;               // averaged battery voltage
  uint32_t lastSample = 0;
  uint32_t lowSince = 0, emptySince = 0;
  bool low = false;              // below BATT_LOW_MV for BATT_HOLD_MS
  bool empty = false;            // below BATT_EMPTY_MV for BATT_HOLD_MS

  uint32_t readPin() { return analogReadMilliVolts(BATT_PIN) * 2; }  // the divider halves it

  void begin(float cal) {
    scale = (cal > 0.8f && cal < 1.2f) ? cal : 1.0f;
    pinMode(BATT_PIN, INPUT);
    for (int i = 0; i < N; i++) add(readPin());  // a full average at once
    lastSample = millis();
  }

  void add(uint32_t raw) {
    samples[at] = raw;
    at = (at + 1) % N;
    if (count < N) count++;
    uint32_t sum = 0;
    for (int i = 0; i < count; i++) sum += samples[i];
    mv = (uint32_t)(sum / count * scale);
  }

  bool usb() const { return mv > BATT_USB_MV; }
  bool absent() const { return mv < 1000; }  // nothing on the divider: switch off, no USB?

  // A rough LiPo curve, resting voltage to charge left.
  int percent() const {
    static const uint16_t MV[] = {3350, 3500, 3600, 3650, 3700, 3750, 3800, 3900, 4000, 4100, 4200};
    static const uint8_t PCT[] = {0, 5, 12, 20, 30, 40, 50, 65, 80, 90, 100};
    if (mv <= MV[0]) return 0;
    for (int i = 1; i < 11; i++) {
      if (mv <= MV[i]) return PCT[i - 1] + (int)(mv - MV[i - 1]) * (PCT[i] - PCT[i - 1]) / (MV[i] - MV[i - 1]);
    }
    return 100;
  }

  // Call often. Returns true when `low` or `empty` has just changed.
  bool update() {
    uint32_t now = millis();
    if (now - lastSample < BATT_SAMPLE_MS) return false;
    lastSample = now;
    add(readPin());
    bool wasLow = low, wasEmpty = empty;
    if (usb() || absent()) {
      lowSince = emptySince = 0;
      low = empty = false;
    } else {
      if (mv < BATT_LOW_MV) {
        if (!lowSince) lowSince = now;
        if (now - lowSince >= BATT_HOLD_MS) low = true;
      } else {
        lowSince = 0;
        if (mv > BATT_LOW_CLEAR_MV) low = false;
      }
      if (mv < BATT_EMPTY_MV) {
        if (!emptySince) emptySince = now;
        if (now - emptySince >= BATT_HOLD_MS) empty = true;
      } else {
        emptySince = 0;
      }
    }
    return low != wasLow || empty != wasEmpty;
  }

  String describe() const {
    char s[64];
    if (usb()) snprintf(s, sizeof(s), "USB power (%lu mV on the rail), battery not in use", (unsigned long)mv);
    else if (absent()) snprintf(s, sizeof(s), "no reading (%lu mV): divider not wired?", (unsigned long)mv);
    else snprintf(s, sizeof(s), "%lu mV, about %d%%%s", (unsigned long)mv, percent(),
                  empty ? ", EMPTY" : low ? ", LOW" : "");
    return String(s);
  }
};

Battery battery;
