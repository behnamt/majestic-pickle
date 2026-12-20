// BootHold.h - the button held while the pickle powers on.
// Released after 5 s: Wi-Fi setup. Released after 15 s: factory reset. Sooner: a normal start.
// Only the timing is here (no pins, no LED), so it can be tested on a computer.

#pragma once
#include <stdint.h>

const uint32_t BOOT_SETUP_MS = 5000;
const uint32_t BOOT_RESET_MS = 15000;
const uint32_t BOOT_STUCK_MS = 30000;   // still down: a stuck button or a shorted wire, so do nothing
const uint32_t BOOT_DEBOUNCE_MS = 50;   // a change must last this long to count

enum BootAction { BOOT_NORMAL, BOOT_SETUP, BOOT_RESET };

struct BootHold {
  enum Stage { WAITING, COUNTING, SETUP_ARMED, RESET_ARMED, RELEASED, STUCK };
  Stage stage = WAITING;
  uint32_t heldMs = 0;

  // Call every few ms with the button's level and the time. Returns true when the stage changed.
  bool update(bool low, uint32_t now) {
    Stage before = stage;
    if (done()) return false;
    if (low != lastLow_) {
      lastLow_ = low;
      changedAt_ = now;
    }
    bool settled = now - changedAt_ >= BOOT_DEBOUNCE_MS;
    if (stage == WAITING) {
      if (low && settled) {
        downAt_ = changedAt_;
        stage = COUNTING;
      }
    }
    if (stage != WAITING) {
      heldMs = (low ? now : changedAt_) - downAt_;  // a release counts from when it began
      if (!low && settled) stage = RELEASED;
      else if (heldMs >= BOOT_STUCK_MS) stage = STUCK;
      else if (heldMs >= BOOT_RESET_MS) stage = RESET_ARMED;
      else if (heldMs >= BOOT_SETUP_MS) stage = SETUP_ARMED;
    }
    return stage != before;
  }

  bool waiting() const { return stage == WAITING && !lastLow_; }  // nothing pressed, not even just now
  bool done() const { return stage == RELEASED || stage == STUCK; }

  BootAction action() const {
    if (stage != RELEASED || heldMs < BOOT_SETUP_MS) return BOOT_NORMAL;
    return heldMs < BOOT_RESET_MS ? BOOT_SETUP : BOOT_RESET;
  }

 private:
  bool lastLow_ = false;
  uint32_t changedAt_ = 0, downAt_ = 0;
};
