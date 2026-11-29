// ============================================================
//  config.h — Smart Plug HEMS v3
//  Pin, default parameter, tipe data, dan konstanta global
//  Target: ESP32 DevKit 30-pin (WROOM-32), core esp32 3.x
// ============================================================
#pragma once

#include <Arduino.h>

// ---------- PILIH DRIVER OLED (keputusan O4) ----------
// 1 = SH1106 (umum untuk OLED 1,3")  |  0 = SSD1306 (0,96")
#define OLED_USE_SH110X 1
#define OLED_ADDR       0x3C
#define OLED_W          128
#define OLED_H          64

// ---------- PIN (lihat plan.md §5.1) ----------
#define PIN_PZEM_RX   16   // ESP32 terima  <- TX PZEM (lewat pembagi 10k/20k)
#define PIN_PZEM_TX   17   // ESP32 kirim   -> RX PZEM
#define PIN_I2C_SDA   21
#define PIN_I2C_SCL   22
#define PIN_RELAY     26
#define PIN_BUZZER    25
#define PIN_LED_WIFI  18
#define PIN_LED_ALARM 19
#define PIN_BTN        4
#define PIN_POT_DUMMY 34   // input-only, hanya mode simulasi

// Relay modul murah umumnya AKTIF-LOW. Ubah ke 1 bila modulmu aktif-high.
#define RELAY_ACTIVE_LOW 1
#if RELAY_ACTIVE_LOW
  #define RELAY_ON_LEVEL  LOW
  #define RELAY_OFF_LEVEL HIGH
#else
  #define RELAY_ON_LEVEL  HIGH
  #define RELAY_OFF_LEVEL LOW
#endif

// ---------- DEFAULT PARAMETER (bisa diubah dari dashboard via /config) ----------
#define DEF_TARIF        1444.70f   // Rp/kWh
#define DEF_MODE         0          // 0 = monitor, 1 = auto
#define DEF_THR_W        2.0f       // ambang daya standby (W)
#define DEF_DUR_MIN      10         // menit di bawah ambang sebelum cut-off
#define DEF_TRIP_A       10.0f      // ambang overcurrent (A)
#define DEF_TRIP_MS      300        // penundaan trip (ms) -> bukan instan
#define DEF_SESS_ON_W    1.0f       // daya minimum untuk mulai sesi
#define DEF_SESS_END_S   60         // detik daya ~0 untuk akhiri sesi

// ---------- KONSTANTA WAKTU ----------
#define SENSING_PERIOD_MS   250     // batas keras PZEM
#define TELEMETRY_PERIOD_MS 5000
#define UI_PERIOD_MS        500
#define WIFI_RETRY_MS       10000
#define MQTT_RETRY_MS       5000
#define SENSOR_STALE_MS     2000    // data dianggap basi setelah ini
#define GRACE_AFTER_ON_MS   3000    // masa tenggang setelah relay ON

// ---------- TIPE DATA ----------
enum RunMode : uint8_t { MODE_MONITOR = 0, MODE_AUTO = 1 };

enum StandbyState : uint8_t {
  ST_ACTIVE = 0,
  ST_PENDING,
  ST_CUT
};

enum SessionState : uint8_t { SESS_IDLE = 0, SESS_RUNNING };

struct AppConfig {
  float tarif;      // Rp/kWh
  uint8_t mode;     // MODE_MONITOR / MODE_AUTO
  float thrW;       // W
  uint16_t durMin;  // menit
  float tripA;      // A
  uint16_t tripMs;  // ms
  float sessOnW;    // W
  uint16_t sessEndS; // detik
};

struct SensorData {
  float voltage;    // V
  float current;    // A
  float power;      // W
  float energyKwh;  // kWh (counter PZEM)
  float pf;
  float freq;       // Hz
  bool  sensorOk;
  uint32_t lastOkMs;

  // turunan / status
  float sessionKwh;
  float sessionRp;
  float costRp;        // Rp kumulatif sejak boot
  uint8_t relayOn;     // 0/1
  uint8_t state;       // StandbyState
  uint8_t sessState;   // SessionState
  uint8_t alarm;       // bitmask: 1=overcurrent
  uint32_t uptimeS;
};

// bitmask alarm
#define ALARM_NONE        0x00
#define ALARM_OVERCURRENT 0x01
#define ALARM_STANDBY_CUT 0x02

// ---------- NAMESPACE NVS ----------
#define NVS_NS "hems"
