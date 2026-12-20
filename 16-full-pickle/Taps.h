// Taps.h - what a short press means: two in a row switch personality; one alone, while nothing was
// being said, steps the volume. A single tap has to wait until a second one can no longer come.
// Only the decisions are here (no pins, no sound), so it can be tested on a computer.

#pragma once
#include <stdint.h>

const uint32_t DOUBLE_TAP_MS = 500;  // a second press this soon after a tap makes it a double tap

// Steps into VOLUMES: 20, 40 and 90 %. The other steps stay on BOOT, /v and the settings page.
const int TAP_VOLUMES[] = {2, 3, 5};
const int N_TAP_VOLUMES = 3;

// The next louder level, or back to low.
inline int nextTapLevel(int volumeIndex) {
  for (int i = 0; i < N_TAP_VOLUMES; i++) {
    if (TAP_VOLUMES[i] > volumeIndex) return i;
  }
  return 0;
}

struct Taps {
  // A tap ended. `busy`: the pickle was talking or thinking when it began, so it meant "stop".
  // Returns true for the second of two.
  bool tap(uint32_t pressAt, uint32_t releaseAt, bool busy) {
    bool twice = armed_ && pressAt - lastRelease_ < DOUBLE_TAP_MS;
    armed_ = !twice;
    volumeDue_ = !twice && !busy;
    lastRelease_ = releaseAt;
    return twice;
  }

  // The press turned into talking: forget the tap before it.
  void talked() { armed_ = volumeDue_ = false; }

  // True once, when a lone tap should step the volume. Ask only while the button is not in use.
  bool volumeStep(uint32_t now) {
    if (!volumeDue_ || now - lastRelease_ < DOUBLE_TAP_MS) return false;
    volumeDue_ = false;
    return true;
  }

 private:
  bool armed_ = false, volumeDue_ = false;
  uint32_t lastRelease_ = 0;
};
