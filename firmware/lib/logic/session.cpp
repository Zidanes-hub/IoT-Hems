// session.cpp
#include "session.h"

namespace hems {

void SessionTracker::configure(float sess_on_w, float sess_off_w, uint32_t sess_end_s, float tarif) {
  on_w_  = sess_on_w;
  off_w_ = sess_off_w;
  end_s_ = sess_end_s;
  tarif_ = tarif;
}

void SessionTracker::reset_all() {
  running_      = false;
  kwh_          = 0.0;
  low_active_   = false;
  low_since_ms_ = 0;
}

void SessionTracker::force_end() {
  // Catatan: kWh tidak direset, supaya pemanggil masih bisa melaporkan nilai terakhir.
  running_    = false;
  low_active_ = false;
}

SessionOutputs SessionTracker::update(const SessionInputs& in) {
  SessionOutputs out{};
  out.started     = false;
  out.ended       = false;

  // Relay OFF: tidak ada arus. Sesi yang sedang berjalan -> selesai.
  if (!in.relay_on) {
    if (running_) {
      running_    = false;
      low_active_ = false;
      out.ended   = true;
    }
  } else if (!in.sensor_ok) {
    // Data basi: JANGAN mengubah state dan JANGAN mengintegrasikan (docs 02 §3).
    // Biarkan apa adanya; keputusan diambil menunggu data valid.
  } else if (!running_) {
    // Mulai sesi bila daya melewati ambang "on" (setelah sebelumnya rendah).
    if (in.power_w >= on_w_) {
      running_    = true;
      kwh_        = 0.0;
      low_active_ = false;
      out.started = true;
    }
  } else {
    // Integrasi energi: kWh += P(W) * dt(ms) / 3.6e9
    if (in.dt_ms > 0) {
      kwh_ += (static_cast<double>(in.power_w) * static_cast<double>(in.dt_ms)) / 3.6e9;
    }
    // Akhir sesi: daya < sess_off_w selama sess_end_s
    if (in.power_w < off_w_) {
      if (!low_active_) {
        low_active_   = true;
        low_since_ms_ = in.now_ms;
      } else if ((in.now_ms - low_since_ms_) >= (end_s_ * 1000u)) {
        running_    = false;
        low_active_ = false;
        out.ended   = true;
      }
    } else {
      low_active_ = false;
    }
  }

  out.session_kwh = kwh_;
  out.session_rp  = kwh_ * tarif_;
  return out;
}

}  // namespace hems
