// ============================================================
//  HEMS_Plug.ino — Smart Plug IoT HEMS v3 (skeleton siap-compile)
//  FreeRTOS dual-core, ESP32 DevKit 30-pin (WROOM-32)
//  Zidane Surya Nugraha (607022400036) — D3TK-48-GAB 01
//
//  Catatan desain:
//   - Tidak ada delay() blocking; pakai vTaskDelay/vTaskDelayUntil
//   - ISR hanya memberi flag (IRAM_ATTR)
//   - WiFi/MQTT hanya di Core 0, sensing/UI di Core 1
//   - PZEM dibaca via Modbus RTU minimal (tanpa library eksternal)
// ============================================================
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <Wire.h>
#include <time.h>
#include "config.h"
#include <Adafruit_GFX.h>
#if OLED_USE_SH110X
  #include <Adafruit_SH110X.h>
#else
  #include <Adafruit_SSD1306.h>
#endif

// ---------- KONFIGURASI JARINGAN (isi sebelum upload) ----------
static const char* WIFI_SSID = "ISI_SSID";
static const char* WIFI_PASS = "ISI_PASSWORD";
static const char* MQTT_HOST = "ISI_BROKER_KAMPUS";
static const uint16_t MQTT_PORT = 1883;
static const char* MQTT_USER = "";
static const char* MQTT_PASS = "";
static const char* TOPIC_BASE = "hems/zidane-doni/plug01";

// ---------- GLOBAL ----------
AppConfig    g_cfg;
SensorData   g_sd;
Preferences  g_prefs;
WiFiClient   g_wifi;
PubSubClient g_mqtt(g_wifi);

SemaphoreHandle_t g_cfgMux  = nullptr;   // lindungi g_cfg
SemaphoreHandle_t g_i2cMux  = nullptr;   // lindungi bus I2C/OLED
SemaphoreHandle_t g_dataMux = nullptr;   // lindungi g_sd
QueueHandle_t     g_qSensor = nullptr;   // Sensing -> Network

volatile bool     g_btnPressed    = false;  // diset oleh ISR
volatile bool     g_cfgChanged    = false;  // minta tulis NVS
volatile bool     g_resetAlarm    = false;
volatile uint32_t g_tripStartMs   = 0;
uint32_t          g_relayOnAtMs   = 0;
uint32_t          g_standbyStartMs = 0;

#if OLED_USE_SH110X
  Adafruit_SH1106G g_oled(OLED_W, OLED_H, &Wire, -1);
#else
  Adafruit_SSD1306 g_oled(OLED_W, OLED_H, &Wire, -1);
#endif

// ============================================================
//  CRC16 (Modbus) + driver PZEM-004T v3
// ============================================================
static uint16_t crc16modbus(const uint8_t* buf, uint16_t len) {
  uint16_t crc = 0xFFFF;
  for (uint16_t i = 0; i < len; i++) {
    crc ^= buf[i];
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 0x0001) crc = (uint16_t)((crc >> 1) ^ 0xA001);
      else              crc >>= 1;
    }
  }
  return crc;
}

// Baca 10 input register PZEM v3 (0x0000..0x0009)
static bool pzemRead(SensorData& d) {
  uint8_t req[8] = { 0xF8, 0x04, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x00 };
  uint16_t c = crc16modbus(req, 6);
  req[6] = (uint8_t)(c & 0xFF);
  req[7] = (uint8_t)(c >> 8);

  while (Serial2.available()) Serial2.read();
  Serial2.write(req, 8);
  Serial2.flush();

  uint8_t resp[25];
  uint8_t n = 0;
  uint32_t t0 = millis();
  while ((millis() - t0) < 200 && n < 25) {
    if (Serial2.available()) resp[n++] = (uint8_t)Serial2.read();
  }
  if (n < 25) return false;

  uint16_t got = (uint16_t)(resp[23] | ((uint16_t)resp[24] << 8));
  if (got != crc16modbus(resp, 23)) return false;

  uint16_t regV  = (uint16_t)(resp[3]  | ((uint16_t)resp[4]  << 8));
  uint16_t regIL = (uint16_t)(resp[5]  | ((uint16_t)resp[6]  << 8));
  uint16_t regIH = (uint16_t)(resp[7]  | ((uint16_t)resp[8]  << 8));
  uint16_t regPL = (uint16_t)(resp[9]  | ((uint16_t)resp[10] << 8));
  uint16_t regPH = (uint16_t)(resp[11] | ((uint16_t)resp[12] << 8));
  uint16_t regEL = (uint16_t)(resp[13] | ((uint16_t)resp[14] << 8));
  uint16_t regEH = (uint16_t)(resp[15] | ((uint16_t)resp[16] << 8));
  uint16_t regHz = (uint16_t)(resp[17] | ((uint16_t)resp[18] << 8));
  uint16_t regPF = (uint16_t)(resp[19] | ((uint16_t)resp[20] << 8));

  uint32_t cur_mA = ((uint32_t)regIH << 16) | regIL;   // 0,001 A
  uint32_t pow_dW = ((uint32_t)regPH << 16) | regPL;   // 0,1 W
  uint32_t en_Wh  = ((uint32_t)regEH << 16) | regEL;   // 1 Wh

  d.voltage   = regV / 10.0f;
  d.current   = cur_mA / 1000.0f;
  d.power     = pow_dW / 10.0f;
  d.energyKwh = en_Wh / 1000.0f;
  d.freq      = regHz / 10.0f;
  d.pf        = regPF / 100.0f;
  return true;
}

// ============================================================
//  NVS — simpan/muat konfigurasi
// ============================================================
static void cfgDefaults(AppConfig& c) {
  c.tarif    = DEF_TARIF;
  c.mode     = DEF_MODE;
  c.thrW     = DEF_THR_W;
  c.durMin   = DEF_DUR_MIN;
  c.tripA    = DEF_TRIP_A;
  c.tripMs   = DEF_TRIP_MS;
  c.sessOnW  = DEF_SESS_ON_W;
  c.sessEndS = DEF_SESS_END_S;
}

static void cfgLoad() {
  AppConfig tmp;
  cfgDefaults(tmp);
  g_prefs.begin(NVS_NS, false);
  tmp.tarif    = g_prefs.getFloat("tarif",      tmp.tarif);
  tmp.mode     = (uint8_t)g_prefs.getUChar("mode", tmp.mode);
  tmp.thrW     = g_prefs.getFloat("thr_w",      tmp.thrW);
  tmp.durMin   = (uint16_t)g_prefs.getUShort("dur_min", tmp.durMin);
  tmp.tripA    = g_prefs.getFloat("trip_a",     tmp.tripA);
  tmp.tripMs   = (uint16_t)g_prefs.getUShort("trip_ms", tmp.tripMs);
  tmp.sessOnW  = g_prefs.getFloat("sess_on_w",  tmp.sessOnW);
  tmp.sessEndS = (uint16_t)g_prefs.getUShort("sess_end_s", tmp.sessEndS);
  g_prefs.end();

  if (xSemaphoreTake(g_cfgMux, pdMS_TO_TICKS(200)) == pdTRUE) {
    g_cfg = tmp;
    xSemaphoreGive(g_cfgMux);
  }
}

static void cfgSave(const AppConfig& c) {
  g_prefs.begin(NVS_NS, false);
  g_prefs.putFloat("tarif", c.tarif);
  g_prefs.putUChar("mode", c.mode);
  g_prefs.putFloat("thr_w", c.thrW);
  g_prefs.putUShort("dur_min", c.durMin);
  g_prefs.putFloat("trip_a", c.tripA);
  g_prefs.putUShort("trip_ms", c.tripMs);
  g_prefs.putFloat("sess_on_w", c.sessOnW);
  g_prefs.putUShort("sess_end_s", c.sessEndS);
  g_prefs.end();
}

static AppConfig cfgSnapshot() {
  AppConfig c;
  cfgDefaults(c);
  if (xSemaphoreTake(g_cfgMux, pdMS_TO_TICKS(50)) == pdTRUE) {
    c = g_cfg;
    xSemaphoreGive(g_cfgMux);
  }
  return c;
}

// ============================================================
//  Relay & ISR tombol
// ============================================================
static void relayApply(bool on) {
  digitalWrite(PIN_RELAY, on ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
  if (on) g_relayOnAtMs = millis();
}

static bool relayIsOn() {
  return (digitalRead(PIN_RELAY) == RELAY_ON_LEVEL);
}

static void IRAM_ATTR isrButton() {
  g_btnPressed = true;   // ISR hanya memberi flag, tanpa Serial/printf
}

// ============================================================
//  Perintah dari task lain (dipakai TaskNetwork / TaskButton)
// ============================================================
volatile int8_t g_relayCmd   = -1;    // -1 = tidak ada, 0 = OFF, 1 = ON
volatile bool   g_alarmLatched = false;
volatile bool   g_wouldCut     = false;
volatile bool   g_eventCut     = false;
volatile bool   g_eventSessStart = false;
volatile bool   g_eventSessEnd   = false;
volatile bool   g_eventWouldCut  = false;

// ============================================================
//  TASK SENSING — Core 1, prio 4
//  PZEM 250 ms, integrasi energi, sesi, FSM standby, trip bertunda
// ============================================================
static void taskSensing(void* pv) {
  (void)pv;
  TickType_t lastWake = xTaskGetTickCount();
  uint32_t lastMs = millis();

  for (;;) {
    AppConfig c = cfgSnapshot();

    SensorData s;
    if (xSemaphoreTake(g_dataMux, pdMS_TO_TICKS(50)) == pdTRUE) {
      s = g_sd;
      xSemaphoreGive(g_dataMux);
    }

    // ---- 1. baca sensor ----
    SensorData rd = s;
    bool ok = pzemRead(rd);
    uint32_t now = millis();
    if (ok) {
      s.voltage   = rd.voltage;
      s.current   = rd.current;
      s.power     = rd.power;
      s.energyKwh = rd.energyKwh;
      s.freq      = rd.freq;
      s.pf        = rd.pf;
      s.sensorOk  = true;
      s.lastOkMs  = now;
    } else {
      s.sensorOk = false;
    }
    // data dianggap sah bila baru & relay ON (saat relay OFF arus memang 0)
    bool valid = s.sensorOk && ((now - s.lastOkMs) < SENSOR_STALE_MS);

    // ---- 2. perintah relay dari tombol/dashboard ----
    int8_t cmd = g_relayCmd;
    if (cmd >= 0) {
      g_relayCmd = -1;
      relayApply(cmd == 1);
      g_standbyStartMs = 0;
      if (cmd == 1) {   // manual ON mengalahkan otomatis
        g_alarmLatched = false;
        s.alarm = ALARM_NONE;
      }
    }
    s.relayOn = relayIsOn() ? 1 : 0;

    // ---- 3. trip overcurrent BERTUNDA ----
    if (valid && s.relayOn && s.current > c.tripA) {
      if (g_tripStartMs == 0) g_tripStartMs = now;
      if ((now - g_tripStartMs) >= c.tripMs) {
        g_alarmLatched = true;
        relayApply(false);
        g_tripStartMs = 0;
      }
    } else {
      g_tripStartMs = 0;
    }
    if (g_alarmLatched) s.alarm |= ALARM_OVERCURRENT;

    // ---- 4. sesi (colok -> lepas) ----
    float dtH = (now - lastMs) / 3600000.0f;   // jam
    if (dtH < 0.01f) dtH = 0.01f;
    if (valid && s.relayOn) {
      if (s.sessState == SESS_IDLE && s.power >= c.sessOnW) {
        s.sessState   = SESS_RUNNING;
        s.sessionKwh  = 0.0f;
        s.sessionRp   = 0.0f;
        g_eventSessStart = true;
      }
      if (s.sessState == SESS_RUNNING) {
        s.sessionKwh += (s.power / 1000.0f) * dtH;
        s.costRp     += (s.power / 1000.0f) * dtH * c.tarif;
        s.sessionRp   = s.sessionKwh * c.tarif;
      }
    }
    if (s.sessState == SESS_RUNNING && (!valid || !s.relayOn || s.power < 0.2f)) {
      // akhir sesi hanya bila relay OFF atau daya benar-benar nol (bukan sekadar rendah)
      if (!s.relayOn) {
        s.sessState = SESS_IDLE;
        g_eventSessEnd = true;
      }
    }

    // ---- 5. FSM standby cut-off ----
    bool grace = s.relayOn && (now - g_relayOnAtMs) > GRACE_AFTER_ON_MS;
    if (valid && s.relayOn && grace) {
      if (s.power < c.thrW) {
        if (s.state == ST_ACTIVE) {
          s.state = ST_PENDING;
          g_standbyStartMs = now;
        } else if (s.state == ST_PENDING) {
          uint32_t need = (uint32_t)c.durMin * 60000UL;
          if ((now - g_standbyStartMs) >= need) {
            s.state = ST_CUT;
            if (c.mode == MODE_AUTO) {
              relayApply(false);
              s.alarm |= ALARM_STANDBY_CUT;
              g_eventCut = true;
            } else {
              g_wouldCut = true;
              g_eventWouldCut = true;
              g_standbyStartMs = now;   // ulangi jendela di mode monitor
            }
          }
        }
      } else {
        s.state = ST_ACTIVE;           // ada beban lagi -> reset timer
        g_standbyStartMs = 0;
      }
    }

    s.state      = (uint8_t)(s.state);
    s.uptimeS    = now / 1000UL;
    s.alarm     |= g_alarmLatched ? ALARM_OVERCURRENT : ALARM_NONE;

    // ---- 6. simpan & kirim ke network ----
    if (xSemaphoreTake(g_dataMux, pdMS_TO_TICKS(50)) == pdTRUE) {
      g_sd = s;
      xSemaphoreGive(g_dataMux);
    }
    if (g_qSensor) {
      xQueueSend(g_qSensor, &s, 0);   // non-blocking, boleh gagal
    }

    lastMs = now;
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(SENSING_PERIOD_MS));
  }
}

// ============================================================
//  MQTT — topik & helper
// ============================================================
static String topicOf(const char* sub) { return String(TOPIC_BASE) + sub; }

static void publishEvent(const char* type, const char* detail) {
  char b[180];
  snprintf(b, sizeof(b), "{\"ts\":%lu,\"type\":\"%s\",\"detail\":\"%s\"}",
           (unsigned long)time(nullptr), type, detail);
  g_mqtt.publish(topicOf("/event").c_str(), b);
}

static void mqttCallback(char* topic, byte* payload, unsigned int len) {
  String t(topic);
  String p;
  p.reserve(len + 1);
  for (unsigned int i = 0; i < len; i++) p += (char)payload[i];

  if (t.endsWith("/cmd")) {
    p.trim();
    p.toUpperCase();
    if (p == "ON")        g_relayCmd = 1;
    else if (p == "OFF")  g_relayCmd = 0;
    else if (p == "RESET") {
      g_alarmLatched = false;
      g_resetAlarm   = true;
    }
  } else if (t.endsWith("/config")) {
    JsonDocument doc;
    if (deserializeJson(doc, p) != DeserializationError::Ok) return;
    AppConfig c = cfgSnapshot();
    c.tarif    = doc["tarif"]      | c.tarif;
    c.mode     = (uint8_t)(doc["mode"] | c.mode);
    c.thrW     = doc["thr_w"]      | c.thrW;
    c.durMin   = (uint16_t)(doc["dur_min"] | c.durMin);
    c.tripA    = doc["trip_a"]     | c.tripA;
    c.tripMs   = (uint16_t)(doc["trip_ms"] | c.tripMs);
    c.sessOnW  = doc["sess_on_w"]  | c.sessOnW;
    c.sessEndS = (uint16_t)(doc["sess_end_s"] | c.sessEndS);
    if (xSemaphoreTake(g_cfgMux, pdMS_TO_TICKS(100)) == pdTRUE) {
      g_cfg = c;
      xSemaphoreGive(g_cfgMux);
    }
    g_cfgChanged = true;   // task network juga menulis NVS
  }
}

// ============================================================
//  Buffer offline (LittleFS) — sederhana: tulis baris CSV saat MQTT putus
// ============================================================
static void bufferAppend(const SensorData& s) {
  File f = LittleFS.open("/offline.csv", FILE_APPEND);
  if (!f) return;
  f.printf("%lu,%.1f,%.3f,%.1f,%.4f,%.2f\n",
           (unsigned long)time(nullptr), s.voltage, s.current, s.power,
           s.sessionKwh, s.costRp);
  f.close();
}

// ============================================================
//  TASK NETWORK — Core 0, prio 2
// ============================================================
static void taskNetwork(void* pv) {
  (void)pv;
  uint32_t lastWifiTry = 0;
  uint32_t lastMqttTry = 0;
  uint32_t lastPub     = 0;
  bool     lwtOffline  = false;

  for (;;) {
    uint32_t now = millis();

    // ---- WiFi ----
    if (WiFi.status() != WL_CONNECTED) {
      if ((now - lastWifiTry) > WIFI_RETRY_MS) {
        lastWifiTry = now;
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASS);
      }
      digitalWrite(PIN_LED_WIFI, LOW);
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    digitalWrite(PIN_LED_WIFI, HIGH);

    // ---- MQTT ----
    if (!g_mqtt.connected()) {
      if ((now - lastMqttTry) > MQTT_RETRY_MS) {
        lastMqttTry = now;
        char cid[40];
        snprintf(cid, sizeof(cid), "hems-%06X", (unsigned)(ESP.getEfuseMac() & 0xFFFFFF));

        char willTopic[64];
        snprintf(willTopic, sizeof(willTopic), "%s/lwt", TOPIC_BASE);

        bool okc;
        if (strlen(MQTT_USER) > 0) {
          okc = g_mqtt.connect(cid, MQTT_USER, MQTT_PASS, willTopic, 0, true, "offline");
        } else {
          okc = g_mqtt.connect(cid, nullptr, nullptr, willTopic, 0, true, "offline");
        }
        if (okc) {
          g_mqtt.subscribe(topicOf("/cmd").c_str());
          g_mqtt.subscribe(topicOf("/config").c_str());
          g_mqtt.publish(willTopic, "online", true);
          lwtOffline = false;
        }
      }
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    g_mqtt.loop();

    // ---- tulis NVS bila config berubah ----
    if (g_cfgChanged) {
      g_cfgChanged = false;
      AppConfig c = cfgSnapshot();
      cfgSave(c);
    }

    // ---- kirim event tertunda ----
    if (g_eventSessStart) { g_eventSessStart = false; publishEvent("session_start", ""); }
    if (g_eventSessEnd)   { g_eventSessEnd   = false; publishEvent("session_end", ""); }
    if (g_eventWouldCut)  { g_eventWouldCut  = false; publishEvent("would_cut", "monitor"); }
    if (g_eventCut)       { g_eventCut       = false; publishEvent("cut", "standby"); }
    if (g_alarmLatched)   { publishEvent("overcurrent_trip", "latched"); }

    // ---- telemetri 5 detik ----
    if ((now - lastPub) >= TELEMETRY_PERIOD_MS) {
      lastPub = now;

      SensorData s;
      if (xSemaphoreTake(g_dataMux, pdMS_TO_TICKS(50)) == pdTRUE) {
        s = g_sd;
        xSemaphoreGive(g_dataMux);
      }
      AppConfig c = cfgSnapshot();

      g_mqtt.publish(topicOf("/status").c_str(), s.relayOn ? "ON" : "OFF", true);

      char buf[460];
      int n = snprintf(buf, sizeof(buf),
        "{\"voltage\":%.1f,\"current\":%.3f,\"power\":%.1f,\"energy_kwh\":%.3f,"
        "\"pf\":%.2f,\"freq\":%.1f,\"relay\":\"%s\",\"alarm\":%u,\"sensor_ok\":%s,"
        "\"cost_rp\":%.2f,\"session_kwh\":%.5f,\"session_rp\":%.2f,"
        "\"mode\":%u,\"state\":%u,\"tarif\":%.2f,\"uptime_s\":%lu,\"ts\":%lu}",
        s.voltage, s.current, s.power, s.energyKwh,
        s.pf, s.freq, s.relayOn ? "ON" : "OFF", (unsigned)s.alarm,
        s.sensorOk ? "true" : "false",
        s.costRp, s.sessionKwh, s.sessionRp,
        (unsigned)c.mode, (unsigned)s.state, c.tarif,
        (unsigned long)s.uptimeS, (unsigned long)time(nullptr));

      if (n > 0) g_mqtt.publish(topicOf("/telemetry").c_str(), buf);
      if (!s.sensorOk) bufferAppend(s);   // catat saat sensor/MQTT bermasalah
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// ============================================================
//  TASK UI — Core 1, prio 1 (OLED via mutex I2C)
// ============================================================
#if OLED_USE_SH110X
  #define OLED_WHITE SH110X_WHITE
#else
  #define OLED_WHITE SSD1306_WHITE
#endif

static void taskUI(void* pv) {
  (void)pv;
  TickType_t lastWake = xTaskGetTickCount();

  for (;;) {
    SensorData s;
    if (xSemaphoreTake(g_dataMux, pdMS_TO_TICKS(50)) == pdTRUE) {
      s = g_sd;
      xSemaphoreGive(g_dataMux);
    }
    AppConfig c = cfgSnapshot();

    if (xSemaphoreTake(g_i2cMux, pdMS_TO_TICKS(200)) == pdTRUE) {
      g_oled.clearDisplay();
      g_oled.setTextColor(OLED_WHITE);
      g_oled.setTextSize(1);

      // baris 1: status jaringan
      g_oled.setCursor(0, 0);
      g_oled.print(WiFi.status() == WL_CONNECTED ? "WIFI OK " : "WIFI -- ");
      g_oled.print(g_mqtt.connected() ? "MQTT OK" : "MQTT --");

      // baris 2: daya
      g_oled.setCursor(0, 12);
      g_oled.setTextSize(2);
      g_oled.print(s.power, 1);
      g_oled.print(" W");

      // baris 3: V / I / PF
      g_oled.setTextSize(1);
      g_oled.setCursor(0, 30);
      g_oled.print(s.voltage, 1);
      g_oled.print("V ");
      g_oled.print(s.current, 3);
      g_oled.print("A PF");
      g_oled.print(s.pf, 2);

      // baris 4: Rp sesi
      g_oled.setCursor(0, 42);
      g_oled.print("Rp ");
      g_oled.print(s.sessionRp, 1);
      g_oled.print(" (");
      g_oled.print(s.sessionKwh * 1000.0f, 1);
      g_oled.print("Wh)");

      // baris 5: status
      g_oled.setCursor(0, 54);
      if (g_alarmLatched)             g_oled.print("ALARM TRIP");
      else if (s.state == ST_PENDING) g_oled.print("STANDBY...");
      else if (s.state == ST_CUT)     g_oled.print("CUT-OFF");
      else                            g_oled.print(c.mode == MODE_AUTO ? "AUTO" : "MONITOR");

      g_oled.setCursor(92, 54);
      g_oled.print(s.relayOn ? "ON " : "OFF");

      g_oled.display();
      xSemaphoreGive(g_i2cMux);
    }

    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(UI_PERIOD_MS));
  }
}

// ============================================================
//  TASK ALARM — Core 1, prio 3
// ============================================================
static void taskAlarm(void* pv) {
  (void)pv;
  for (;;) {
    uint8_t alarm = ALARM_NONE;
    if (xSemaphoreTake(g_dataMux, pdMS_TO_TICKS(50)) == pdTRUE) {
      alarm = g_sd.alarm;
      xSemaphoreGive(g_dataMux);
    }

    if (alarm & ALARM_OVERCURRENT) {
      digitalWrite(PIN_LED_ALARM, HIGH);
      digitalWrite(PIN_BUZZER, HIGH);
      vTaskDelay(pdMS_TO_TICKS(200));
      digitalWrite(PIN_LED_ALARM, LOW);
      digitalWrite(PIN_BUZZER, LOW);
      vTaskDelay(pdMS_TO_TICKS(200));
    } else {
      digitalWrite(PIN_LED_ALARM, LOW);
      digitalWrite(PIN_BUZZER, LOW);
      vTaskDelay(pdMS_TO_TICKS(500));
    }
  }
}

// ============================================================
//  TASK BUTTON — Core 1, prio 3 (debounce dari ISR)
// ============================================================
static void taskButton(void* pv) {
  (void)pv;
  uint32_t lastEdge = 0;

  for (;;) {
    if (g_btnPressed) {
      g_btnPressed = false;
      uint32_t now = millis();
      if ((now - lastEdge) > 250) {              // debounce 250 ms
        lastEdge = now;
        if (g_alarmLatched) {
          g_alarmLatched = false;                // tombol = reset alarm
        } else {
          g_relayCmd = relayIsOn() ? 0 : 1;      // tombol = toggle relay
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== HEMS Smart Plug v3 ===");

  // ---- pin ----
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, RELAY_OFF_LEVEL);
  pinMode(PIN_BUZZER, OUTPUT);    digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_LED_WIFI, OUTPUT);  digitalWrite(PIN_LED_WIFI, LOW);
  pinMode(PIN_LED_ALARM, OUTPUT); digitalWrite(PIN_LED_ALARM, LOW);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_POT_DUMMY, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN), isrButton, FALLING);

  // ---- mutex & queue ----
  g_cfgMux  = xSemaphoreCreateMutex();
  g_i2cMux  = xSemaphoreCreateMutex();
  g_dataMux = xSemaphoreCreateMutex();
  g_qSensor = xQueueCreate(8, sizeof(SensorData));

  // ---- NVS ----
  cfgLoad();
  g_relayOnAtMs = 0;

  // ---- I2C + OLED ----
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  if (xSemaphoreTake(g_i2cMux, pdMS_TO_TICKS(500)) == pdTRUE) {
  #if OLED_USE_SH110X
    bool ok = g_oled.begin(OLED_ADDR, true);
  #else
    bool ok = g_oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  #endif
    if (ok) {
      g_oled.clearDisplay();
      g_oled.setTextColor(OLED_WHITE);
      g_oled.setTextSize(1);
      g_oled.setCursor(0, 20);
      g_oled.println("HEMS Smart Plug v3");
      g_oled.println("booting...");
      g_oled.display();
    } else {
      Serial.println("[OLED] begin GAGAL (cek 0x3C / chip SH1106 vs SSD1306)");
    }
    xSemaphoreGive(g_i2cMux);
  }

  // ---- PZEM (UART2) ----
  Serial2.begin(9600, SERIAL_8N1, PIN_PZEM_RX, PIN_PZEM_TX);

  // ---- LittleFS ----
  if (!LittleFS.begin(true)) {
    Serial.println("[FS] mount GAGAL");
  }

  // ---- data awal ----
  memset(&g_sd, 0, sizeof(g_sd));
  g_sd.sensorOk  = false;
  g_sd.state     = (uint8_t)ST_ACTIVE;
  g_sd.sessState = (uint8_t)SESS_IDLE;
  g_relayCmd     = 1;   // relay ON saat boot

  // ---- WiFi + MQTT ----
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  g_mqtt.setServer(MQTT_HOST, MQTT_PORT);
  g_mqtt.setCallback(mqttCallback);
  g_mqtt.setBufferSize(1024);
  g_mqtt.setKeepAlive(30);

  // ---- tasks (pinned) ----
  xTaskCreatePinnedToCore(taskNetwork, "TaskNetwork", 6144, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(taskSensing, "TaskSensing", 4096, nullptr, 4, nullptr, 1);
  xTaskCreatePinnedToCore(taskAlarm,   "TaskAlarm",   2560, nullptr, 3, nullptr, 1);
  xTaskCreatePinnedToCore(taskButton,  "TaskButton",  2048, nullptr, 3, nullptr, 1);
  xTaskCreatePinnedToCore(taskUI,      "TaskUI",      4096, nullptr, 1, nullptr, 1);

  Serial.println("[BOOT] semua task dibuat");
}

// ============================================================
//  LOOP — hanya supervisor
// ============================================================
void loop() {
  static uint32_t last = 0;
  if (millis() - last > 30000) {
    last = millis();
    Serial.printf("[SUP] free heap = %u byte\n", (unsigned)ESP.getFreeHeap());
  }
  vTaskDelay(pdMS_TO_TICKS(1000));
}





