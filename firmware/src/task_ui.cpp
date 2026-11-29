// task_ui.cpp — Core 1, prio 1 (OLED via mutex I2C)
#include <Arduino.h>

#include "app_state.h"
#include "config_defaults.h"
#include "drivers.h"

void task_ui(void* pv) {
  (void)pv;
  TickType_t last_wake = xTaskGetTickCount();

  for (;;) {
    SensorFrame f;
    if (xSemaphoreTake(mtxData, pdMS_TO_TICKS(20)) == pdTRUE) {
      f = g_frame;
      xSemaphoreGive(mtxData);
    }
    const hems::AppConfig cfg = g_cfg;

    if (xSemaphoreTake(mtxI2C, pdMS_TO_TICKS(200)) == pdTRUE) {
      drv::oled_clear();

      // baris 1: perangkat + status jaringan
      char dev[24];
      if (g_dev_label[0] != '\0') snprintf(dev, sizeof(dev), "%s", g_dev_label);
      else                        snprintf(dev, sizeof(dev), "Mengenali...");
      drv::oled_printf(0, 0, 1, "%s", dev);

      // baris 2: daya
      drv::oled_printf(0, 12, 2, "%.1f W", f.power);

      // baris 3: V / I / PF
      drv::oled_printf(0, 30, 1, "%.1fV %.3fA PF%.2f", f.voltage, f.current, f.pf);

      // baris 4: Rp sesi + kWh
      drv::oled_printf(0, 42, 1, "Rp %.1f (%.1fWh)", f.session_rp, f.session_kwh * 1000.0);

      // baris 5: status
      const char* st = "MONITOR";
      if (f.alarm & ALARM_OVERCURRENT)        st = "ALARM TRIP";
      else if (f.standby_state == 1)          st = "STANDBY...";
      else if (f.standby_state == 2)          st = "CUT-OFF";
      else if (cfg.auto_mode)                 st = "AUTO";
      drv::oled_printf(0, 54, 1, "%s %s", st, f.relay_on ? "ON " : "OFF");

      drv::oled_flush();
      xSemaphoreGive(mtxI2C);
    }

    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(UI_PERIOD_MS));
  }
}
