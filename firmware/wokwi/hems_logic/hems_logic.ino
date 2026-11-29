// =============================================================
//  hems_logic.ino — demo logika murni di WOKWI (tanpa hardware)
//  Tujuan: membuktikan FSM standby, sesi, dan trip overcurrent bekerja.
//  Tidak memakai WiFi/MQTT/PZEM (itu diuji di perangkat asli).
//
//  Cara pakai: lihat firmware/wokwi/README.md
//  Parameter dibuat CEPAT agar bisa dilihat dalam hitungan detik:
//    dur_min = 0.05 menit (3 s), trip_ms = 1000 ms, sess_end_s = 3 s
// =============================================================
#include "app_config.h"
#include "session.h"
#include "standby.h"
#include "overcurrent.h"

using namespace hems;

SessionTracker   sess;
StandbyDetector  stby;
OvercurrentGuard oc;

static uint32_t lastMs = 0;
static uint32_t startMs = 0;

static const char* stateName(StandbyState s) {
  switch (s) {
    case StandbyState::kActive:  return "ACTIVE";
    case StandbyState::kPending: return "STANDBY_PENDING";
    case StandbyState::kCut:     return "CUT";
  }
  return "?";
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("=== DEMO LOGIKA HEMS (Wokwi) ===");
  Serial.println("skenario: 10 W -> 0,2 W (cut-off) -> arus 12 A (trip) -> reset");
  Serial.println();

  // parameter dipercepat untuk demo
  sess.configure(2.0f, 0.5f, 3, 1444.70f);          // sesi: mulai >=2 W, akhir <0,5 W selama 3 s
  stby.configure(1.0f, 0.05f, 0, true);              // ambang 1 W, jendela 3 s, tanpa grace, mode AUTO
  oc.configure(10.0f, 1000);                         // trip >10 A selama 1000 ms

  lastMs  = millis();
  startMs = lastMs;
}

void loop() {
  const uint32_t now = millis();
  const uint32_t dt  = now - lastMs;
  lastMs = now;
  const uint32_t t   = now - startMs;

  // ---------------- skenario daya & arus ----------------
  float power = 0.0f;
  float current = 0.0f;
  const char* fase = "";

  if (t < 5000) {                      // 0-5 s : beban 10 W
    power = 10.0f; current = 0.045f; fase = "beban 10 W";
  } else if (t < 9000) {               // 5-9 s : standby 0,2 W -> harus CUT
    power = 0.2f;  current = 0.002f; fase = "standby 0,2 W";
  } else if (t < 13000) {              // 9-13 s : arus 12 A -> trip bertunda
    power = 2600.0f; current = 12.0f; fase = "overcurrent 12 A";
  } else {                             // 13 s+ : reset alarm, beban normal
    if (oc.latched()) {
      oc.reset();
      Serial.println("[RESET] alarm overcurrent direset (seperti tombol)");
    }
    power = 8.0f; current = 0.04f; fase = "normal kembali";
  }

  const bool relayOn = !oc.latched();   // trip = relay lepas
  const bool sensorOk = true;

  // ---------------- jalankan logika murni ----------------
  SessionInputs si{};
  si.power_w = power; si.relay_on = relayOn; si.sensor_ok = sensorOk;
  si.now_ms = now;    si.dt_ms = dt;
  const SessionOutputs so = sess.update(si);

  StandbyInputs bi{};
  bi.power_w = power; bi.relay_on = relayOn; bi.sensor_ok = sensorOk; bi.now_ms = now;
  const StandbyOutputs bo = stby.update(bi, 0);

  OcInputs oi{};
  oi.current_a = current; oi.relay_on = relayOn; oi.sensor_ok = sensorOk; oi.now_ms = now;
  const OcOutputs oo = oc.update(oi);

  // ---------------- laporkan perubahan ----------------
  static StandbyState lastState = StandbyState::kActive;
  static bool lastLatched = false;

  if (bo.state != lastState) {
    Serial.printf("[FSM ] %-15s -> %-15s (P=%.2f W, t=%.1f s)\n",
                  stateName(lastState), stateName(bo.state), power, t / 1000.0f);
    lastState = bo.state;
  }
  if (oo.latched && !lastLatched) {
    Serial.printf("[TRIP] overcurrent latch! I=%.2f A (batas 10 A) -> relay OFF\n", current);
    lastLatched = true;
  }
  if (!oo.latched) lastLatched = false;

  if (so.started) Serial.printf("[SESI] session_start (P=%.2f W)\n", power);
  if (so.ended)   Serial.printf("[SESI] session_end  kwh=%.5f  Rp=%.2f\n",
                                so.session_kwh, so.session_rp);

  // ringkasan tiap 2 detik
  static uint32_t lastPrint = 0;
  if (now - lastPrint > 2000) {
    lastPrint = now;
    Serial.printf("      t=%5.1fs | %-16s | P=%7.2f W | state=%-15s | kWh=%.5f | Rp=%6.2f | %s\n",
                  t / 1000.0f, fase, power, stateName(bo.state),
                  sess.session_kwh(), sess.session_rp(),
                  oc.latched() ? "ALARM" : "ok");
  }

  delay(250);
}
