// Button.h - one-button gestures for the Mystic Pickle.
// Non-blocking and millis-based. Copy this file unchanged into any sketch that
// uses the pickle's button.
//
//   Button button(BUTTON_PIN);         // button wired from the pin to GND
//   void setup() { button.begin(); }
//   void loop()  { switch (button.update()) { case ButtonEvent::Tap: ... } }
//
// Call update() at least every 5 ms. It returns one event per call; events that
// happen at the same moment are queued and come out on the next calls.
//
// Events:
//   Tap, DoubleTap, TripleTap  Short presses (under holdMs), each one starting
//                within tapGapMs of the previous release. A tap or double tap is
//                reported tapGapMs after the last release, once no further tap
//                can follow; a triple tap is reported at once.
//   HoldStart    The press has lasted holdMs. Taps just before it come first.
//   HoldWarning  The press has lasted warnMs.
//   LongHold     The press has lasted longHoldMs. No HoldEnd follows.
//   HoldEnd      Released after HoldStart, before LongHold.
//
// justPressed() and justReleased() are true for the one update() call in which
// the debounced press starts or ends. Use them to react at once (start
// recording, stop playback) without waiting for the gesture to be decided.
//
// A button already held when begin() runs counts as a press starting then,
// because the pickle is switched on by pressing it.

#pragma once
#include <Arduino.h>

enum class ButtonEvent : uint8_t {
  None, Tap, DoubleTap, TripleTap, HoldStart, HoldWarning, LongHold, HoldEnd
};

struct ButtonTiming {
  uint32_t debounceMs = 25;     // input must stay steady this long to count
  uint32_t holdMs     = 300;    // a press this long is a hold, not a tap
  uint32_t tapGapMs   = 400;    // longest gap between the taps of a double or triple tap
  uint32_t warnMs     = 7000;   // hold length that gives the warning
  uint32_t longHoldMs = 10000;  // hold length that triggers the long-hold action
};

class Button {
 public:
  ButtonTiming timing;

  // activeLow: the button connects the pin to GND, using the internal pull-up.
  explicit Button(uint8_t pin, bool activeLow = true) : pin_(pin), activeLow_(activeLow) {}

  void begin() {
    pinMode(pin_, activeLow_ ? INPUT_PULLUP : INPUT_PULLDOWN);
    delay(1);  // let the pull-up settle
    stable_ = rawLast_ = readRaw();
    rawSince_ = downAt_ = upAt_ = millis();
  }

  ButtonEvent update() {
    uint32_t now = millis();
    justPressed_ = justReleased_ = false;

    // Debounce: a new level counts once it has stayed steady for debounceMs.
    bool raw = readRaw();
    if (raw != rawLast_) {
      if (rawLast_ != stable_) glitches_++;  // it changed back before settling
      rawLast_ = raw;
      rawSince_ = now;
    }
    if (raw != stable_ && now - rawSince_ >= timing.debounceMs) {
      stable_ = raw;
      if (stable_) pressed(rawSince_); else released(rawSince_);
    }

    if (stable_ && raw) {
      // Still held. (While raw is up a release may be settling: don't count it as held.)
      uint32_t held = now - downAt_;
      if (!holding_ && held >= timing.holdMs) startHold();
      if (holding_ && !warned_ && !longDone_ && held >= timing.warnMs) {
        warned_ = true;
        push(ButtonEvent::HoldWarning);
      }
      if (holding_ && !longDone_ && held >= timing.longHoldMs) {
        longDone_ = true;
        push(ButtonEvent::LongHold);
      }
    } else if (!stable_ && !raw && taps_ > 0 && now - upAt_ >= timing.tapGapMs) {
      pushTaps();  // no further tap came in time
    }
    return pop();
  }

  bool isDown() const { return stable_; }
  bool justPressed() const { return justPressed_; }
  bool justReleased() const { return justReleased_; }
  uint32_t downMs() const { return stable_ ? millis() - downAt_ : 0; }
  uint32_t lastPressMs() const { return pressMs_; }  // length of the last finished press
  uint32_t lastGapMs() const { return gapMs_; }      // gap before the latest press if it followed a tap, else 0
  uint32_t glitches() const { return glitches_; }    // input changes too short to count, since begin()

  static const char *name(ButtonEvent e) {
    switch (e) {
      case ButtonEvent::Tap:         return "Tap";
      case ButtonEvent::DoubleTap:   return "DoubleTap";
      case ButtonEvent::TripleTap:   return "TripleTap";
      case ButtonEvent::HoldStart:   return "HoldStart";
      case ButtonEvent::HoldWarning: return "HoldWarning";
      case ButtonEvent::LongHold:    return "LongHold";
      case ButtonEvent::HoldEnd:     return "HoldEnd";
      default:                       return "None";
    }
  }

 private:
  static const uint8_t kQueueSize = 6;

  uint8_t pin_;
  bool activeLow_;
  bool stable_ = false, rawLast_ = false;
  bool justPressed_ = false, justReleased_ = false;
  bool holding_ = false, warned_ = false, longDone_ = false;
  uint8_t taps_ = 0;
  uint32_t rawSince_ = 0, downAt_ = 0, upAt_ = 0;
  uint32_t pressMs_ = 0, gapMs_ = 0, glitches_ = 0;
  ButtonEvent queue_[kQueueSize];
  uint8_t qHead_ = 0, qLen_ = 0;

  bool readRaw() const { return (digitalRead(pin_) == LOW) == activeLow_; }

  void pressed(uint32_t t) {
    justPressed_ = true;
    if (taps_ > 0 && t - upAt_ >= timing.tapGapMs) pushTaps();  // update() came late
    gapMs_ = taps_ > 0 ? t - upAt_ : 0;
    downAt_ = t;
    holding_ = warned_ = longDone_ = false;
  }

  void released(uint32_t t) {
    justReleased_ = true;
    pressMs_ = t - downAt_;
    upAt_ = t;
    if (!holding_ && pressMs_ >= timing.holdMs) startHold();  // update() came late
    if (longDone_) return;
    if (holding_) {
      push(ButtonEvent::HoldEnd);
      return;
    }
    if (++taps_ >= 3) pushTaps();
  }

  void startHold() {
    holding_ = true;
    pushTaps();
    push(ButtonEvent::HoldStart);
  }

  void pushTaps() {
    if (taps_ == 0) return;
    push(taps_ == 1 ? ButtonEvent::Tap : taps_ == 2 ? ButtonEvent::DoubleTap : ButtonEvent::TripleTap);
    taps_ = 0;
  }

  void push(ButtonEvent e) {
    if (qLen_ < kQueueSize) queue_[(qHead_ + qLen_++) % kQueueSize] = e;
  }

  ButtonEvent pop() {
    if (qLen_ == 0) return ButtonEvent::None;
    ButtonEvent e = queue_[qHead_];
    qHead_ = (qHead_ + 1) % kQueueSize;
    qLen_--;
    return e;
  }
};
