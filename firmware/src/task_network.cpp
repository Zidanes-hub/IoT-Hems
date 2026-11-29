// task_network.cpp — Core 0, prio 2
// WiFi, MQTT (auth + LWT), NTP, publikasi 5 s, /cmd, /config, /device, buffer offline.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <time.h>

#include "app_state.h"
#include "config_defaults.h"
#include "config_parse.h"
#include "drivers.h"
#include "store.h"

#if __has_include("secrets.h")
  #include "secrets.h"
#else
  #warning "secrets.h tidak ada - memakai placeholder. Salin include/secrets.example.h"
  #define WIFI_SSID "ISI_SSID"
  #define WIFI_PASS "ISI_PASS"
  #define MQTT_HOST "ISI_BROKER"
  #define MQTT_PORT 1883
  #define MQTT_USER ""
  #define MQTT_PASS ""
#endif

namespace {

WiFiClient   net_client;
PubSubClient mqtt(net_client);
const char*  kBase = "hems/zidane-doni/plug01";

uint32_t last_wifi_try = 0;
uint32_t last_mqtt_try = 0;
uint32_t last_pub      = 0;

String topic(const char* sub) { return String(kBase) + sub; }

void publish_event(const char* type, const char* detail) {
  char buf[192];
  snprintf(buf, sizeof(buf), "{\"ts\":%lu,\"type\":\"%s\",\"detail\":\"%s\"}",
           static_cast<unsigned long>(time(nullptr)), type, detail ? detail : "");
  mqtt.publish(topic("/event").c_str(), buf);
}

hems::AppConfig cfg_copy() {
  hems::AppConfig c;
  if (xSemaphoreTake(mtxData, pdMS_TO_TICKS(20)) == pdTRUE) {
    c = g_cfg;
    xSemaphoreGive(mtxData);
  }
  return c;
}

void on_cmd(const String& msg) {
  if (msg == "RESET") { g_reset_alarm = true; return; }
  if (msg == "OFF")   { g_relay_cmd = 0; return; }        // selalu aman
  if (msg == "ON") {
    // docs 02 §3: ON jarak jauh hanya bila remote_on = true
    if (cfg_copy().remote_on) g_relay_cmd = 1;
    else publish_event("remote_on_ditolak", "remote_on=false");
  }
}

void on_config(const String& msg) {
  hems::AppConfig cfg = cfg_copy();
  char err[80];
  if (!hems::config_parse_json(msg.c_str(), cfg, err, sizeof(err))) {
    publish_event("config_ditolak", err);
    return;
  }
  if (xSemaphoreTake(mtxData, pdMS_TO_TICKS(50)) == pdTRUE) {
    g_cfg       = cfg;
    g_cfg_dirty = true;
    xSemaphoreGive(mtxData);
  }
  g_session.configure(cfg.sess_on_w, cfg.sess_off_w, cfg.sess_end_s, cfg.tarif);
  g_standby.configure(cfg.thr_w, cfg.dur_min, cfg.grace_s, cfg.auto_mode);
  g_oc.configure(cfg.trip_a, cfg.trip_ms);
  publish_event("config_diterima", "ok");
}

void on_device(const String& msg) {
  JsonDocument doc;
  if (deserializeJson(doc, msg) != DeserializationError::Ok) return;
  const char* label = doc["label"] | "";
  const float conf  = doc["conf"]  | 0.0f;
  if (conf < 0.6f) return;                 // [SEMENTARA] ambang keyakinan
  strncpy(g_dev_label, label, sizeof(g_dev_label) - 1);
  g_dev_conf = conf;
  g_dev_ts   = static_cast<uint32_t>(time(nullptr));
}

void mqtt_callback(char* t, uint8_t* payload, unsigned int len) {
  String msg;
  msg.reserve(len + 1);
  for (unsigned int i = 0; i < len; ++i) msg += static_cast<char>(payload[i]);

  const String ts(t);
  if      (ts.endsWith("/cmd"))    on_cmd(msg);
  else if (ts.endsWith("/config")) on_config(msg);
  else if (ts.endsWith("/device")) on_device(msg);
}

bool buffer_sender(const char* line, void* ctx) {
  (void)ctx;
  if (!mqtt.connected()) return false;
  char buf[256];
  snprintf(buf, sizeof(buf), "{\"buffered\":true,\"csv\":\"%s\"}", line);
  return mqtt.publish(topic("/telemetry").c_str(), buf);
}

void publish_telemetry(const SensorFrame& f) {
  const hems::AppConfig cfg = cfg_copy();

  char buf[480];
  const int n = snprintf(buf, sizeof(buf),
      "{\"voltage\":%.1f,\"current\":%.3f,\"power\":%.1f,\"energy_kwh\":%.4f,"
      "\"pf\":%.2f,\"freq\":%.1f,\"relay\":\"%s\",\"alarm\":%u,\"sensor_ok\":%s,"
      "\"cost_rp\":%.2f,\"uptime_s\":%lu,\"ts\":%lu,\"mode\":\"%s\",\"state\":%u,"
      "\"session_kwh\":%.5f,\"session_rp\":%.2f}",
      f.voltage, f.current, f.power, f.energy_kwh, f.pf, f.freq,
      f.relay_on ? "ON" : "OFF", static_cast<unsigned>(f.alarm),
      f.sensor_ok ? "true" : "false", f.cost_rp,
      static_cast<unsigned long>(millis() / 1000UL),
      static_cast<unsigned long>(time(nullptr)),
      hems::mode_to_string(cfg.auto_mode), static_cast<unsigned>(f.standby_state),
      f.session_kwh, f.session_rp);

  if (n > 0) mqtt.publish(topic("/telemetry").c_str(), buf);
  mqtt.publish(topic("/status").c_str(), f.relay_on ? "ON" : "OFF", true);

  if (f.alarm & ALARM_OVERCURRENT) {
    char ab[128];
    snprintf(ab, sizeof(ab), "{\"type\":\"OVERCURRENT\",\"current\":%.2f,\"limit\":%.1f}",
             f.current, cfg.trip_a);
    mqtt.publish(topic("/alarm").c_str(), ab);
  }
}

}  // namespace

void task_network(void* pv) {
  (void)pv;

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(mqtt_callback);
  mqtt.setBufferSize(1024);
  mqtt.setKeepAlive(30);
  configTime(0, 0, "pool.ntp.org", "time.google.com");

  for (;;) {
    const uint32_t now = millis();

    // ---------- WiFi ----------
    if (WiFi.status() != WL_CONNECTED) {
      if (now - last_wifi_try > WIFI_RETRY_MS) {
        last_wifi_try = now;
        WiFi.begin(WIFI_SSID, WIFI_PASS);
      }
      drv::led_wifi(false);
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    drv::led_wifi(true);

    // ---------- MQTT ----------
    if (!mqtt.connected()) {
      if (now - last_mqtt_try > MQTT_RETRY_MS) {
        last_mqtt_try = now;

        char cid[40];
        snprintf(cid, sizeof(cid), "hems-%06X",
                 static_cast<unsigned>(ESP.getEfuseMac() & 0xFFFFFF));
        char will[72];
        snprintf(will, sizeof(will), "%s/lwt", kBase);

        const bool ok = (strlen(MQTT_USER) > 0)
            ? mqtt.connect(cid, MQTT_USER, MQTT_PASS, will, 0, true, "offline")
            : mqtt.connect(cid, nullptr, nullptr, will, 0, true, "offline");

        if (ok) {
          mqtt.subscribe(topic("/cmd").c_str());
          mqtt.subscribe(topic("/config").c_str());
          mqtt.subscribe(topic("/device").c_str());
          mqtt.publish(will, "online", true);
          store::buffer_drain(buffer_sender, nullptr);   // kirim tumpukan offline
        }
      }
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    mqtt.loop();

    // ---------- event tertunda ----------
    if (g_ev_sess_start) { g_ev_sess_start = false; publish_event("session_start", ""); }
    if (g_ev_sess_end)   { g_ev_sess_end   = false; publish_event("session_end", ""); }
    if (g_ev_would_cut)  { g_ev_would_cut  = false; publish_event("would_cut", "monitor"); }
    if (g_ev_cut)        { g_ev_cut        = false; publish_event("cut", "standby"); }
    if (g_ev_trip)       { g_ev_trip       = false; publish_event("overcurrent_trip", "latch"); }

    // ---------- reset alarm dari tombol/dashboard ----------
    if (g_reset_alarm) {
      g_reset_alarm = false;
      g_oc.reset();
    }

    // ---------- telemetri ----------
    const uint32_t period_ms = cfg_copy().telem_s * 1000u;
    if (now - last_pub >= period_ms) {
      last_pub = now;

      SensorFrame f;
      if (xSemaphoreTake(mtxData, pdMS_TO_TICKS(20)) == pdTRUE) {
        f = g_frame;
        xSemaphoreGive(mtxData);
      }
      publish_telemetry(f);

      // buffer offline: catat saat sensor tidak sah (data akan dikirim ulang)
      if (!f.sensor_ok) {
        char line[128];
        snprintf(line, sizeof(line), "%lu,%.1f,%.3f,%.1f,%.5f,%.2f",
                 static_cast<unsigned long>(time(nullptr)),
                 f.voltage, f.current, f.power, f.session_kwh, f.session_rp);
        store::buffer_append(line);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

