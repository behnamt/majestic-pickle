// Reads the header of a PCM WAV file. F is anything with read, seek, position and size (an Arduino File).
#pragma once
#include <stdint.h>
#include <string.h>

struct WavInfo {
  uint32_t rate;
  uint32_t dataBytes;  // the file is left positioned at the first sample
};

// Accepts 16-bit mono PCM only. Returns false for anything else.
template <typename F>
bool readWavHeader(F &f, WavInfo &info) {
  auto u16 = [](const uint8_t *p) { return (uint32_t)(p[0] | (p[1] << 8)); };
  auto u32 = [](const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
  };

  uint8_t h[16];
  if (f.read(h, 12) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) return false;

  bool formatOk = false;
  while (f.read(h, 8) == 8) {  // walk the chunks: some tools add extras before "data"
    uint32_t len = u32(h + 4);
    if (!memcmp(h, "data", 4)) {
      uint32_t left = f.size() - f.position();
      info.dataBytes = (len < left ? len : left) & ~1u;
      return formatOk;
    }
    if (len > f.size()) return false;
    uint32_t next = f.position() + len + (len & 1);  // chunks are padded to even sizes
    if (!memcmp(h, "fmt ", 4)) {
      if (len < 16 || f.read(h, 16) != 16) return false;
      info.rate = u32(h + 4);
      formatOk = u16(h) == 1 && u16(h + 2) == 1 && u16(h + 14) == 16 && info.rate >= 8000 && info.rate <= 48000;
    }
    if (!f.seek(next)) return false;
  }
  return false;
}
