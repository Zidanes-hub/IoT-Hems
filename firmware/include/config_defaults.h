// config_defaults.h — nilai awal & saklar kompilasi (docs 05 §4)
#pragma once

// ---------- saklar kompilasi ----------
#ifndef USE_REAL_PZEM
  #define USE_REAL_PZEM 1     // 0 = potensiometer GPIO34 (dummy), 1 = PZEM asli
#endif
#ifndef RELAY_ACTIVE_LOW
  #define RELAY_ACTIVE_LOW 0  // 1 bila modul relay aktif-low
#endif
#ifndef OLED_SH1106
  #define OLED_SH1106 1       // 1 = SH1106 (biasa di 1,3"), 0 = SSD1306
#endif

// ---------- default parameter (boleh diubah lewat /config + NVS) ----------
#define DEF_TARIF        1444.70f   // Rp/kWh
#define DEF_MODE_AUTO    0          // 0 = monitor, 1 = auto
#define DEF_THR_W        1.0f       // [SEMENTARA] ambang standby
#define DEF_DUR_MIN      5.0f       // [SEMENTARA] jendela standby (menit)
#define DEF_GRACE_S      10         // masa tenggang setelah relay ON
#define DEF_TRIP_A       10.0f      // batas arus (A)
#define DEF_TRIP_MS      1000       // penundaan trip
#define DEF_SESS_ON_W    2.0f       // [SEMENTARA] mulai sesi
#define DEF_SESS_OFF_W   0.5f       // [SEMENTARA] akhir sesi
#define DEF_SESS_END_S   60
#define DEF_REMOTE_ON    0          // izinkan ON dari dashboard (default: TIDAK)
#define DEF_TELEM_S      5
#define DEF_ROT          0

// ---------- perioda task & batas waktu ----------
#define SENSING_PERIOD_MS    250    // PZEM tidak bisa lebih cepat dari ±250 ms
#define WIFI_RETRY_MS        10000
#define MQTT_RETRY_MS        5000
#define SENSOR_STALE_MS      2000
#define UI_PERIOD_MS         500
#define KWH_SAVE_PERIOD_MS   60000
