// standby.h — mesin status standby cut-off (ACTIVE -> PENDING -> CUT)
// Acuan: docs/claude-rule/05 §6
#pragma once
#include <cstdint>

namespace hems {

enum class StandbyState : uint8_t { kActive = 0, kPending = 1, kCut = 2 };

struct StandbyInputs {
  float    power_w;
  bool     relay_on;
  bool     sensor_ok;
  uint32_t now_ms;
};

struct StandbyOutputs {
  StandbyState state;
  bool         would_cut;   // mode monitor: hanya mencatat
  bool         cut;         // mode auto: relay harus diputus
};

class StandbyDetector {
 public:
  void configure(float thr_w, float dur_min, uint32_t grace_s, bool auto_mode);
  void reset();

  // relay_on_at_ms: kapan relay terakhir dinyalakan (untuk masa tenggang).
  StandbyOutputs update(const StandbyInputs& in, uint32_t relay_on_at_ms);

  StandbyState state() const { return state_; }

 private:
  float    thr_w_   = 1.0f;
  float    dur_min_ = 5.0f;
  uint32_t grace_s_ = 10;
  bool     auto_    = false;

  StandbyState state_          = StandbyState::kActive;
  uint32_t     pending_since_  = 0;
};

}  // namespace hems
