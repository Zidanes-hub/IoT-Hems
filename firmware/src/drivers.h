// drivers.h — pembungkus PZEM, OLED, dan relay
#pragma once

#include <Arduino.h>

struct PzemReading {
  float voltage   = 0.0f;
  float current   = 0.0f;
  float power     = 0.0f;
  float energy_kwh = 0.0f;
  float pf        = 0.0f;
  float freq      = 0.0f;
  bool  ok        = false;
};

namespace drv {

// ---- PZEM-004T v3 (Modbus RTU di Serial2, 9600 8N1) ----
void pzem_begin();
bool pzem_read(PzemReading& out);

// ---- OLED (SH1106/SSD1306, I2C) ----
bool oled_begin(uint8_t addr, uint8_t rotation);
void oled_clear();
void oled_print(int x, int y, uint8_t size, const char* text);
void oled_printf(int x, int y, uint8_t size, const char* fmt, ...);
void oled_flush();   // display()

// ---- relay (aktif-high/aktif-low sesuai build flag) ----
void relay_begin();
void relay_set(bool on);
bool relay_get();

// ---- indikator ----
void led_wifi(bool on);
void led_alarm(bool on);
void buzzer(bool on);

}  // namespace drv
