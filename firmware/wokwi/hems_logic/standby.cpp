// standby.cpp
#include "standby.h"

namespace hems {

void StandbyDetector::configure(float thr_w, float dur_min, uint32_t grace_s, bool auto_mode) {
  thr_w_   = thr_w;
  dur_min_ = dur_min;
  grace_s_ = grace_s;
  auto_    = auto_mode;
}

void StandbyDetector::reset() {
  state_         = StandbyState::kActive;
  pending_since_ = 0;
}

StandbyOutputs StandbyDetector::update(const StandbyInputs& in, uint32_t relay_on_at_ms) {
  StandbyOutputs out{};
  out.would_cut = false;
  out.cut       = false;

  // --- pengabaian wajib (docs 02 §3) ---
  if (!in.relay_on || !in.sensor_ok) {
    state_         = StandbyState::kActive;
    pending_since_ = 0;
    out.state      = state_;
    return out;
  }
  // Masa tenggang setelah relay ON: inrush / proses boot perangkat
  if ((in.now_ms - relay_on_at_ms) < (grace_s_ * 1000u)) {
    state_         = StandbyState::kActive;
    pending_since_ = 0;
    out.state      = state_;
    return out;
  }

  // --- mesin status ---
  if (in.power_w < thr_w_) {
    if (state_ == StandbyState::kActive) {
      state_         = StandbyState::kPending;
      pending_since_ = in.now_ms;
    } else if (state_ == StandbyState::kPending) {
      const uint32_t need_ms = static_cast<uint32_t>(dur_min_ * 60000.0f);
      if ((in.now_ms - pending_since_) >= need_ms) {
        if (auto_) {
          state_ = StandbyState::kCut;
          out.cut = true;
        } else {
          // Mode monitor: jangan memutus. Catat sekali per jendela.
          out.would_cut = true;
          pending_since_ = in.now_ms;   // mulai jendela baru
        }
      }
    } else {
      // sudah CUT: tetap di sana sampai reset/relay ON manual
    }
  } else {
    // satu sampel di atas ambang -> timer reset (semua-sampel, bukan rata-rata)
    state_         = StandbyState::kActive;
    pending_since_ = 0;
  }

  out.state = state_;
  return out;
}

}  // namespace hems
