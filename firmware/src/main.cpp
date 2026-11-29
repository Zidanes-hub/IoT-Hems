// main.cpp — Smart Plug HEMS v3 (ESP32 DevKit 30-pin / WROOM-32)
// Acuan: docs/claude-rule/05_FIRMWARE_V3.md
// Aturan keselamatan: relay OFF saat boot, sebelum WiFi/MQTT dinyalakan.
#include <Arduino.h>

#include "app_state.h"
#include "config_defaults.h"
#include "drivers.h"
#include "pins.h"
#include "store.h"

// ---- deklarasi task (masing-masing di berkasnya sendiri) ----
void task_sensing(void* pv);
void task_network(void* pv);
void task_ui(void* pv);
void task_alarm(void* pv);
void task_button(void* pv);

// ============================================================ GLOBAL
hems::AppConfig        g_cfg;
hems::SessionTracker   g_session;
hems::StandbyDetector  g_standby;
hems::OvercurrentGuard g_oc;

SemaphoreHandle_t mtxData = nullptr;
SemaphoreHandle_t mtxI2C  = nullptr;
SemaphoreHandle_t mtxCfg  = nullptr;
QueueHandle_t     qSensor = nullptr;

SensorFrame     g_frame{};
volatile bool   g_btn_pressed  = false;
volatile int8_t g_relay_cmd    = -1;
volatile bool   g_cfg_dirty    = false;
volatile bool   g_reset_alarm  = false;
uint32_t        g_relay_on_at_ms = 0;
volatile uint32_t g_frame_ms     = 0;

volatile bool g_ev_sess_start = false;
volatile bool g_ev_sess_end   = false;
volatile bool g_ev_would_cut  = false;
volatile bool g_ev_cut        = false;
volatile bool g_ev_trip       = false;

char     g_dev_label[32] = "";
float    g_dev_conf      = 0.0f;
uint32_t g_dev_ts        = 0;

// ISR: hanya memberi flag (tidak boleh Serial/printf di sini)
static void IRAM_ATTR isr_button() { g_btn_pressed = true; }

// ============================================================ SETUP
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== HEMS Smart Plug v3 ===");

  // 1) RELAY OFF lebih dulu (keselamatan), sebelum apa pun
  drv::relay_begin();

  // 2) pin indikator
  pinMode(PIN_BUZZER, OUTPUT);    drv::buzzer(false);
  pinMode(PIN_LED_WIFI, OUTPUT);  drv::led_wifi(false);
  pinMode(PIN_LED_ALARM, OUTPUT); drv::led_alarm(false);
  pinMode(PIN_BTN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN), isr_button, FALLING);

#if !USE_REAL_PZEM
  pinMode(PIN_POT_DUMMY, INPUT);
#endif

  // 3) sinkronisasi
  mtxData = xSemaphoreCreateMutex();
  mtxI2C  = xSemaphoreCreateMutex();
  mtxCfg  = xSemaphoreCreateMutex();
  qSensor = xQueueCreate(8, sizeof(SensorFrame));

  // 4) penyimpanan + konfigurasi (NVS)
  store::begin();
  g_cfg = hems::AppConfig{};              // default
  store::load_config(g_cfg);              // timpa dengan nilai tersimpan (bila ada)

  g_session.configure(g_cfg.sess_on_w, g_cfg.sess_off_w, g_cfg.sess_end_s, g_cfg.tarif);
  g_standby.configure(g_cfg.thr_w, g_cfg.dur_min, g_cfg.grace_s, g_cfg.auto_mode);
  g_oc.configure(g_cfg.trip_a, g_cfg.trip_ms);

  // 5) OLED
  if (xSemaphoreTake(mtxI2C, pdMS_TO_TICKS(500)) == pdTRUE) {
    const bool ok = drv::oled_begin(0x3C, g_cfg.rot);
    if (!ok) Serial.println("[OLED] gagal init (cek alamat 0x3C / chip SH1106 vs SSD1306)");
    xSemaphoreGive(mtxI2C);
  }

  // 6) PZEM (UART2)
  drv::pzem_begin();

  // 7) frame awal
  g_frame.sensor_ok = false;
  g_frame.relay_on  = false;
  g_relay_on_at_ms  = millis();

  // 8) task
  xTaskCreatePinnedToCore(task_network, "net",    6144, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(task_sensing, "sensing", 4096, nullptr, 4, nullptr, 1);
  xTaskCreatePinnedToCore(task_alarm,   "alarm",   2560, nullptr, 3, nullptr, 1);
  xTaskCreatePinnedToCore(task_button,  "button",  2048, nullptr, 3, nullptr, 1);
  xTaskCreatePinnedToCore(task_ui,      "ui",      4096, nullptr, 1, nullptr, 1);

  Serial.println("[BOOT] task dibuat; relay OFF");
}

// ============================================================ LOOP
void loop() {
  static uint32_t last_report = 0;

  const uint32_t now = millis();

  // Watchdog lunak: bila TaskSensing berhenti (bencana task hang), paksa relay OFF.
  // (Fuse tetap proteksi primer; ini hanya pengaman tambahan.)
  if (g_frame_ms != 0 && (now - g_frame_ms) > 3000) {
    if (drv::relay_get()) {
      drv::relay_set(false);
      Serial.println("[WDT] frame sensing basi > 3 s -> relay dipaksa OFF");
    }
  }

  if (now - last_report > 30000) {
    last_report = now;
    Serial.printf("[SUP] heap=%u byte\n", static_cast<unsigned>(ESP.getFreeHeap()));
  }

  vTaskDelay(pdMS_TO_TICKS(500));
}
