// overcurrent.h — trip bertunda + latch (proteksi sekunder; fuse tetap primer)
// Acuan: docs/claude-rule/02 §3 dan 05 §6
#pragma once
#include <cstdint>

namespace hems {

struct OcInputs {
  float    current_a;
  bool     relay_on;
  bool     sensor_ok;
  uint32_t now_ms;
};

struct OcOutputs {
  bool tripped;   // true sekali saat ambang terlampaui selama trip_ms
  bool latched;   // status latch (perlu reset manual)
};

class OvercurrentGuard {
 public:
  void configure(float trip_a, uint32_t trip_ms);
  OcOutputs update(const OcInputs& in);
  void reset();                    // hanya tombol / dashboard
  bool latched() const { return latched_; }

 private:
  float    trip_a_  = 10.0f;
  uint32_t trip_ms_ = 1000;
  bool     latched_ = false;
  bool     timing_  = false;
  uint32_t since_ms_ = 0;
};

}  // namespace hems
