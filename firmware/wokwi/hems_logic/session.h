// session.h — deteksi sesi (colok -> lepas) + integrasi energi
// Acuan: docs/claude-rule/05 §6
#pragma once
#include <cstdint>

namespace hems {

struct SessionInputs {
  float    power_w;     // daya terukur (W)
  bool     relay_on;    // status relay
  bool     sensor_ok;   // data sensor masih baru?
  uint32_t now_ms;      // waktu sekarang (ms, monotonic)
  uint32_t dt_ms;       // selang sejak sampel sebelumnya
};

struct SessionOutputs {
  bool   started;       // sesi baru dimulai (publish session_start)
  bool   ended;         // sesi berakhir   (publish session_end)
  double session_kwh;   // energi sesi berjalan
  double session_rp;    // rupiah sesi berjalan
};

class SessionTracker {
 public:
  void configure(float sess_on_w, float sess_off_w, uint32_t sess_end_s, float tarif);

  // Satu langkah; panggil tiap sampel (±250 ms).
  SessionOutputs update(const SessionInputs& in);

  // Paksa selesai (mis. relay dimatikan manual / trip).
  void force_end();

  bool   running() const   { return running_; }
  double session_kwh() const { return kwh_; }
  double session_rp() const  { return kwh_ * tarif_; }
  void   reset_all();

 private:
  float    on_w_   = 2.0f;
  float    off_w_  = 0.5f;
  float    tarif_  = 1444.70f;
  uint32_t end_s_  = 60;

  bool     running_       = false;
  double   kwh_           = 0.0;
  bool     low_active_    = false;
  uint32_t low_since_ms_  = 0;
};

}  // namespace hems
