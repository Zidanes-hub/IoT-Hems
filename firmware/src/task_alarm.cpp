// task_alarm.cpp — Core 1, prio 3: LED merah + buzzer
#include <Arduino.h>

#include "app_state.h"
#include "config_defaults.h"
#include "drivers.h"

void task_alarm(void* pv) {
  (void)pv;

  for (;;) {
    uint8_t alarm = ALARM_NONE;
    if (xSemaphoreTake(mtxData, pdMS_TO_TICKS(20)) == pdTRUE) {
      alarm = g_frame.alarm;
      xSemaphoreGive(mtxData);
    }

    if (alarm & ALARM_OVERCURRENT) {
      // pola cepat: trip overcurrent
      drv::led_alarm(true);
      drv::buzzer(true);
      vTaskDelay(pdMS_TO_TICKS(200));
      drv::led_alarm(false);
      drv::buzzer(false);
      vTaskDelay(pdMS_TO_TICKS(200));
    } else if (alarm & ALARM_STANDBY_CUT) {
      // pola lambat: cut-off standby (bunyi singkat lalu LED tetap)
      drv::led_alarm(true);
      drv::buzzer(true);
      vTaskDelay(pdMS_TO_TICKS(400));
      drv::buzzer(false);
      vTaskDelay(pdMS_TO_TICKS(1600));
    } else if (alarm & ALARM_SENSOR) {
      // data sensor tidak sah: LED kedip pelan, buzzer diam (jangan berisik terus)
      drv::buzzer(false);
      drv::led_alarm(true);
      vTaskDelay(pdMS_TO_TICKS(300));
      drv::led_alarm(false);
      vTaskDelay(pdMS_TO_TICKS(1700));
    } else {
      drv::led_alarm(false);
      drv::buzzer(false);
      vTaskDelay(pdMS_TO_TICKS(500));
    }
  }
}
