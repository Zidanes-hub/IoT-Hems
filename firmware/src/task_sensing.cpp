// task_sensing.cpp — Core 1, prio 4
// Baca PZEM tiap 250 ms, jalankan logika murni, kirim frame ke TaskNetwork.
#include <Arduino.h>

#include "app_state.h"
#include "config_defaults.h"
#include "drivers.h"
#include "store.h"

void task_sensing(void* pv) {
  (void)pv;
  TickType_t  last_wake = xTaskGetTickCount();
  uint32_t    last_ms   = millis();

  for (;;) {
    const uint32_t now = millis();
    const uint32_t dt  = now - last_ms;
    last_ms = now;

    // ---------- 1. baca sensor ----------
    PzemReading rd{};
    const bool ok = drv::pzem_read(rd);

    // ---------- 2. perintah relay manual (tombol / dashboard) ----------
    int8_t cmd = g_relay_cmd;
    if (cmd >= 0) {
      g_relay_cmd = -1;
      drv::relay_set(cmd == 1);
      g_relay_on_at_ms = millis();
      if (cmd == 1) g_oc.reset();     // manual ON tidak membatalkan latch trip? -> lihat catatan
    }

    const bool relay_on = drv::relay_get();

    // ---------- 3. siapkan konfigurasi (salinan) ----------
    hems::AppConfig cfg;
    if (xSemaphoreTake(mtxData, pdMS_TO_TICKS(20)) == pdTRUE) {
      cfg = g_cfg;
      xSemaphoreGive(mtxData);
    }

    // ---------- 4. logika murni ----------
    hems::SessionInputs si{};
    si.power_w   = rd.power;
    si.relay_on  = relay_on;
    si.sensor_ok = ok;
    si.now_ms    = now;
    si.dt_ms     = dt;
    const hems::SessionOutputs so = g_session.update(si);
    if (so.started) g_ev_sess_start = true;
    if (so.ended)   g_ev_sess_end   = true;

    hems::StandbyInputs bi{};
    bi.power_w   = rd.power;
    bi.relay_on  = relay_on;
    bi.sensor_ok = ok;
    bi.now_ms    = now;
    const hems::StandbyOutputs bo = g_standby.update(bi, g_relay_on_at_ms);
    if (bo.would_cut) g_ev_would_cut = true;
    if (bo.cut) {
      drv::relay_set(false);          // mode auto: putuskan
      g_ev_cut = true;
    }

    hems::OcInputs oi{};
    oi.current_a = rd.current;
    oi.relay_on  = relay_on;
    oi.sensor_ok = ok;
    oi.now_ms    = now;
    const hems::OcOutputs oo = g_oc.update(oi);
    if (oo.tripped) {
      drv::relay_set(false);          // proteksi sekunder
      g_ev_trip = true;
    }

    // ---------- 5. susun frame ----------
    SensorFrame f{};
    f.voltage       = rd.voltage;
    f.current       = rd.current;
    f.power         = rd.power;
    f.energy_kwh    = rd.energy_kwh;
    f.pf            = rd.pf;
    f.freq          = rd.freq;
    f.sensor_ok     = ok;
    f.relay_on      = drv::relay_get();
    f.standby_state = static_cast<uint8_t>(g_standby.state());
    f.session_kwh   = g_session.session_kwh();
    f.session_rp    = g_session.session_rp();
    f.alarm         = ALARM_NONE;
    if (g_oc.latched())                    f.alarm |= ALARM_OVERCURRENT;
    if (bo.state == hems::StandbyState::kCut) f.alarm |= ALARM_STANDBY_CUT;
    if (!ok)                               f.alarm |= ALARM_SENSOR;
    f.ts = 0;   // diisi TaskNetwork (NTP)

    if (xSemaphoreTake(mtxData, pdMS_TO_TICKS(20)) == pdTRUE) {
      g_frame = f;
      if (g_cfg_dirty) {                 // simpan config yang baru diterima
        g_cfg_dirty = false;
        store::save_config(g_cfg);
      }
      xSemaphoreGive(mtxData);
    }
    g_frame_ms = now;                    // heartbeat untuk watchdog lunak

    if (qSensor) xQueueSend(qSensor, &f, 0);   // non-blocking, boleh gagal

    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SENSING_PERIOD_MS));
  }
}
