// overcurrent.cpp
#include "overcurrent.h"

namespace hems {

void OvercurrentGuard::configure(float trip_a, uint32_t trip_ms) {
  trip_a_  = trip_a;
  trip_ms_ = trip_ms;
}

void OvercurrentGuard::reset() {
  latched_  = false;
  timing_   = false;
  since_ms_ = 0;
}

OcOutputs OvercurrentGuard::update(const OcInputs& in) {
  OcOutputs out{};
  out.tripped = false;
  out.latched = latched_;

  // Sudah latch: tidak ada aksi lanjutan sampai reset manual.
  if (latched_) return out;

  // Data tidak sah / relay OFF: timer dibatalkan (jangan trip dari data basi).
  if (!in.relay_on || !in.sensor_ok) {
    timing_   = false;
    since_ms_ = 0;
    return out;
  }

  if (in.current_a > trip_a_) {
    if (!timing_) {
      timing_   = true;
      since_ms_ = in.now_ms;
    } else if ((in.now_ms - since_ms_) >= trip_ms_) {
      latched_      = true;
      timing_       = false;
      out.tripped   = true;
      out.latched   = true;
    }
  } else {
    // lonjakan singkat tidak boleh memicu trip
    timing_   = false;
    since_ms_ = 0;
  }

  return out;
}

}  // namespace hems
