// Turns a modulator's output (0..1) into MIDI messages: CC, 14-bit CC, pitch bend or
// channel pressure. Sends only when the value actually changes. Portable C++ (no JUCE).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rmod {

enum OutKind { OUT_CC = 0, OUT_CC14, OUT_PITCHBEND, OUT_PRESSURE, OUT_KIND_COUNT };

inline const char* outKindName(int k) {
  static const char* n[] = { "MIDI CC", "14-bit CC", "Pitch Bend", "Channel Pressure" };
  return n[std::max(0, std::min(OUT_KIND_COUNT - 1, k))];
}

// CCs 120..127 are channel mode messages (All Notes Off etc.), so they are never offered.
constexpr int kMaxCC = 119;
// 14-bit CCs pair a number 0..31 (coarse) with the number 32 above it (fine).
constexpr int kMaxCC14 = 31;

struct OutSettings {
  int kind = OUT_CC;
  int channel = 1;   // 1..16
  int number = 20;   // CC number
  float lo = 0.0f;   // value sent at the modulator's bottom (0..1)
  float hi = 1.0f;   // ... and at its top. lo > hi flips the movement.
};

struct OutEvent {
  uint8_t data[3] {};
  int size = 0;
};

inline int resolution(int kind) { return (kind == OUT_CC14 || kind == OUT_PITCHBEND) ? 16383 : 127; }
inline int ccNumber(const OutSettings& s) {
  return std::max(0, std::min(s.kind == OUT_CC14 ? kMaxCC14 : kMaxCC, s.number));
}

class OutputMapper {
 public:
  void reset() { last_ = -1; }  // the next update() sends, changed or not
  int lastValue() const { return last_; }

  // norm: 0..1. Writes up to 2 events into out and returns how many.
  int update(float norm, const OutSettings& s, OutEvent* out) {
    const int key = ((s.kind * 32 + s.channel) * 128) + s.number;
    if (key != key_) { key_ = key; last_ = -1; }
    norm = std::max(0.0f, std::min(1.0f, norm));
    const float v = std::max(0.0f, std::min(1.0f, s.lo + (s.hi - s.lo) * norm));
    const int q = int(std::lround(double(v) * resolution(s.kind)));
    if (q == last_) return 0;
    last_ = q;
    const uint8_t ch = uint8_t(std::max(1, std::min(16, s.channel)) - 1);
    const uint8_t cc = uint8_t(ccNumber(s));
    switch (s.kind) {
      case OUT_CC14:
        out[0] = make(uint8_t(0xB0 | ch), cc, uint8_t(q >> 7));
        out[1] = make(uint8_t(0xB0 | ch), uint8_t(cc + 32), uint8_t(q & 127));
        return 2;
      case OUT_PITCHBEND:
        out[0] = make(uint8_t(0xE0 | ch), uint8_t(q & 127), uint8_t(q >> 7));
        return 1;
      case OUT_PRESSURE:
        out[0] = make(uint8_t(0xD0 | ch), uint8_t(q), 0, 2);
        return 1;
      default:
        out[0] = make(uint8_t(0xB0 | ch), cc, uint8_t(q));
        return 1;
    }
  }

 private:
  static OutEvent make(uint8_t a, uint8_t b, uint8_t c, int size = 3) {
    OutEvent e;
    e.data[0] = a; e.data[1] = b; e.data[2] = c; e.size = size;
    return e;
  }
  int last_ = -1, key_ = -1;
};

}  // namespace rmod
