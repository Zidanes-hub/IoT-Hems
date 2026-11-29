// pins.h — pinout tetap (docs/claude-rule/03 §2). Jangan diubah tanpa alasan.
#pragma once

// PZEM-004T v3 (UART2)
#define PIN_PZEM_RX2   16   // ESP32 terima  <- TX PZEM (lewat pembagi 10k/20k)
#define PIN_PZEM_TX2   17   // ESP32 kirim   -> RX PZEM

// OLED I2C
#define PIN_I2C_SDA    21
#define PIN_I2C_SCL    22

// Aktuator & indikator
#define PIN_RELAY      26   // aktif-high; modul aktif-low: set RELAY_ACTIVE_LOW=1
#define PIN_BUZZER     25   // lewat NPN + R 1k
#define PIN_LED_WIFI   18   // biru  = status MQTT
#define PIN_LED_ALARM  19   // merah = trip
#define PIN_BTN         4   // INPUT_PULLUP, falling edge

// Hanya mode simulasi (USE_REAL_PZEM=0)
#define PIN_POT_DUMMY  34   // input-only

// LED power hijau: langsung 3V3 lewat resistor (tidak pakai GPIO)
