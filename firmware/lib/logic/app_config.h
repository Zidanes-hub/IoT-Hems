// app_config.h — struktur konfigurasi + validasi (murni C++, tanpa Arduino)
// Acuan: docs/claude-rule/05_FIRMWARE_V3.md §4
#pragma once
#include <cstdint>

namespace hems {

struct AppConfig {
  float    tarif      = 1444.70f;  // Rp/kWh (JANGAN dikode tetap di logika)
  bool     auto_mode  = false;     // false = monitor, true = auto
  float    thr_w      = 1.0f;      // ambang standby (W)   [SEMENTARA]
  float    dur_min    = 5.0f;      // jendela standby (menit) [SEMENTARA]
  uint32_t grace_s    = 10;        // masa tenggang setelah relay ON
  float    trip_a     = 10.0f;     // batas arus (A)
  uint32_t trip_ms    = 1000;      // penundaan trip (ms)
  float    sess_on_w  = 2.0f;      // mulai sesi (W)       [SEMENTARA]
  float    sess_off_w = 0.5f;      // batas akhir sesi (W) [SEMENTARA]
  uint32_t sess_end_s = 60;        // lama di bawah batas (detik)
  bool     remote_on  = false;     // izinkan ON dari dashboard (default TIDAK)
  uint32_t telem_s    = 5;         // interval telemetri (detik)
  uint8_t  rot        = 0;         // rotasi OLED 0..3
};

// Validasi rentang (docs 05 §4). Mengembalikan false + pesan bila ada yang di luar rentang.
bool config_valid(const AppConfig& c, char* err, unsigned errlen);

}  // namespace hems
