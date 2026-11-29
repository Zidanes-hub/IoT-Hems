// app_state.h — state global firmware (dipakai lintas task)
#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

#include "app_config.h"      // lib/logic (murni)
#include "overcurrent.h"
#include "session.h"
#include "standby.h"

// Bit alarm (dipakai di telemetri `alarm`)
#define ALARM_NONE        0x00
#define ALARM_OVERCURRENT 0x01
#define ALARM_STANDBY_CUT 0x02
#define ALARM_SENSOR      0x04

// Satu frame sensor: hasil TaskSensing, dikirim ke TaskNetwork lewat qSensor
struct SensorFrame {
  float    voltage;      // V
  float    current;      // A
  float    power;        // W
  float    energy_kwh;   // kWh (counter PZEM, pembanding saja)
  float    pf;
  float    freq;         // Hz
  bool     sensor_ok;
  bool     relay_on;
  uint8_t  standby_state;   // hems::StandbyState
  double   session_kwh;
  double   session_rp;
  double   cost_rp;      // total Rp sejak boot
  uint8_t  alarm;
  uint32_t ts;           // epoch (NTP) — 0 bila belum sinkron
};

// ---- objek logika (dipakai TaskSensing; dilindungi mtxData) ----
extern hems::AppConfig        g_cfg;
extern hems::SessionTracker   g_session;
extern hems::StandbyDetector  g_standby;
extern hems::OvercurrentGuard g_oc;

// ---- sinkronisasi ----
extern SemaphoreHandle_t mtxData;   // g_frame, g_cfg, objek logika
extern SemaphoreHandle_t mtxI2C;    // bus I2C/OLED
extern SemaphoreHandle_t mtxCfg;    // g_cfg saat tulis NVS
extern QueueHandle_t     qSensor;   // SensorFrame dari Sensing -> Network

// ---- state bersama ----
extern SensorFrame      g_frame;
extern volatile bool    g_btn_pressed;      // diset ISR
extern volatile int8_t  g_relay_cmd;        // -1 none, 0 OFF, 1 ON (dari tombol/dashboard)
extern volatile bool    g_cfg_dirty;        // perlu tulis NVS
extern volatile bool    g_reset_alarm;      // permintaan reset alarm
extern uint32_t         g_relay_on_at_ms;   // kapan relay terakhir ON
extern volatile uint32_t g_frame_ms;        // waktu (ms) frame terakhir diperbarui TaskSensing
extern volatile bool    g_ev_sess_start;
extern volatile bool    g_ev_sess_end;
extern volatile bool    g_ev_would_cut;
extern volatile bool    g_ev_cut;
extern volatile bool    g_ev_trip;

// label perangkat terdeteksi (dari /device)
extern char  g_dev_label[32];
extern float g_dev_conf;
extern uint32_t g_dev_ts;
