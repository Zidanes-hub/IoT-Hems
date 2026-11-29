// task_button.cpp — Core 1, prio 3: debounce dari ISR
// Aturan: trip overcurrent (latch) -> tombol = RESET; selain itu -> tombol = toggle relay.
#include <Arduino.h>

#include "app_state.h"
#include "config_defaults.h"
#include "drivers.h"

void task_button(void* pv) {
  (void)pv;
  uint32_t last_edge = 0;

  for (;;) {
    if (g_btn_pressed) {
      g_btn_pressed = false;

      const uint32_t now = millis();
      if ((now - last_edge) > 250) {          // debounce 250 ms
        last_edge = now;

        if (g_oc.latched()) {
          g_reset_alarm = true;               // reset trip (hanya lewat tombol/dashboard)
        } else {
          const bool on = drv::relay_get();
          g_relay_cmd = on ? 0 : 1;           // toggle
          if (!on) g_oc.reset();
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
