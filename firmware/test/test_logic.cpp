// test_logic.cpp — tes Unity untuk logika murni (docs 05 §8)
// Dijalankan: PlatformIO env native, atau Docker GCC (firmware/test/run_native_tests.ps1)
#include "unity.h"

#include "app_config.h"
#include "config_parse.h"
#include "overcurrent.h"
#include "session.h"
#include "standby.h"

using namespace hems;

void setUp(void) {}
void tearDown(void) {}

// ---------------------------------------------------------------- 1. SESI
static void test_session_start_and_end_by_power(void) {
  SessionTracker s;
  s.configure(2.0f, 0.5f, 60, 1444.70f);

  SessionInputs in{};
  in.relay_on = true;
  in.sensor_ok = true;
  in.dt_ms = 250;

  in.power_w = 0.0f; in.now_ms = 0;
  TEST_ASSERT_FALSE(s.update(in).started);
  TEST_ASSERT_FALSE(s.running());

  in.power_w = 10.0f; in.now_ms = 250;
  SessionOutputs o = s.update(in);
  TEST_ASSERT_TRUE(o.started);
  TEST_ASSERT_TRUE(s.running());

  // turun di bawah sess_off_w, belum 60 detik -> belum selesai
  in.power_w = 0.1f;
  for (uint32_t t = 500; t <= 59000; t += 250) {
    in.now_ms = t;
    TEST_ASSERT_FALSE(s.update(in).ended);
  }
  // lewat 60 detik -> selesai
  in.now_ms = 61000;
  o = s.update(in);
  TEST_ASSERT_TRUE(o.ended);
  TEST_ASSERT_FALSE(s.running());
}

static void test_session_ends_when_relay_off(void) {
  SessionTracker s;
  s.configure(2.0f, 0.5f, 60, 1444.70f);

  SessionInputs in{};
  in.relay_on = true; in.sensor_ok = true; in.dt_ms = 250;
  in.power_w = 10.0f; in.now_ms = 0;
  s.update(in);
  TEST_ASSERT_TRUE(s.running());

  in.relay_on = false;
  SessionOutputs o = s.update(in);
  TEST_ASSERT_TRUE(o.ended);
  TEST_ASSERT_FALSE(s.running());
}

// ------------------------------------------- 2. INTEGRASI ENERGI (10 W / 1 jam)
static void test_energy_integration_10w_one_hour(void) {
  SessionTracker s;
  s.configure(2.0f, 0.5f, 60, 1444.70f);

  SessionInputs in{};
  in.relay_on = true; in.sensor_ok = true; in.dt_ms = 250; in.power_w = 10.0f;

  const uint32_t steps = 3600u * 4u;   // 1 jam @250 ms
  for (uint32_t i = 0; i < steps; ++i) {
    in.now_ms = i * 250u;
    s.update(in);
  }

  // 10 W * 1 jam = 10 Wh = 0,010 kWh, toleransi 0,5 %
  const double expected = 0.010;
  const double err = (s.session_kwh() - expected) / expected;
  TEST_ASSERT_TRUE(err < 0.005 && err > -0.005);
}

// ---------------------------------------------- 8. TARIF BERUBAH -> Rp BERUBAH
static void test_tarif_change_affects_session_rp(void) {
  SessionTracker s;
  s.configure(2.0f, 0.5f, 60, 1000.0f);   // Rp 1000/kWh

  SessionInputs in{};
  in.relay_on = true; in.sensor_ok = true;

  // sampel pertama hanya MEMULAI sesi (belum ada interval untuk diintegrasikan)
  in.dt_ms = 250; in.power_w = 1000.0f; in.now_ms = 0;
  SessionOutputs o = s.update(in);
  TEST_ASSERT_TRUE(o.started);
  TEST_ASSERT_TRUE(s.session_kwh() == 0.0);   // belum ada interval yang diintegrasikan

  // sampel berikut: integrasi 1 jam penuh pada 1000 W -> 1 kWh
  in.dt_ms = 3600000u; in.now_ms = 3600250u;
  s.update(in);
  TEST_ASSERT_TRUE(s.session_kwh() > 0.99 && s.session_kwh() < 1.01);

  const double rp1 = s.session_rp();
  TEST_ASSERT_TRUE(rp1 > 999.0 && rp1 < 1001.0);   // 1 kWh x Rp1000

  // tarif berubah (mis. dari dashboard) -> Rp ikut berubah
  s.configure(2.0f, 0.5f, 60, 2000.0f);
  const double rp2 = s.session_rp();
  TEST_ASSERT_TRUE(rp2 > rp1 * 1.9 && rp2 < rp1 * 2.1);
}

// ------------------------------------------------ 3. STANDBY: CUT & RESET TIMER
static void test_standby_all_below_threshold_cuts(void) {
  StandbyDetector d;
  d.configure(1.0f, 1.0f, 10, /*auto=*/true);   // thr 1 W, jendela 1 menit, grace 10 s

  StandbyInputs in{};
  in.relay_on = true; in.sensor_ok = true; in.power_w = 0.2f;

  in.now_ms = 20000;
  d.update(in, 0);                               // lewati masa tenggang

  bool cut = false;
  for (uint32_t t = 20000; t <= 80000; t += 250) {
    in.now_ms = t;
    cut = d.update(in, 0).cut || cut;
  }
  TEST_ASSERT_TRUE(cut);
  TEST_ASSERT_TRUE(d.state() == StandbyState::kCut);
}

static void test_standby_one_sample_above_resets_timer(void) {
  StandbyDetector d;
  d.configure(1.0f, 1.0f, 10, true);

  StandbyInputs in{};
  in.relay_on = true; in.sensor_ok = true;

  in.now_ms = 20000; in.power_w = 0.2f; d.update(in, 0);
  in.now_ms = 40000; in.power_w = 0.2f; d.update(in, 0);
  TEST_ASSERT_TRUE(d.state() == StandbyState::kPending);

  in.now_ms = 41000; in.power_w = 5.0f; d.update(in, 0);   // satu sampel di atas ambang
  TEST_ASSERT_TRUE(d.state() == StandbyState::kActive);

  in.now_ms = 50000; in.power_w = 0.2f; d.update(in, 0);
  in.now_ms = 70000; in.power_w = 0.2f;
  TEST_ASSERT_FALSE(d.update(in, 0).cut);
}

// -------------------------------- 4. STANDBY DIABAIKAN (relay OFF / basi / grace)
static void test_standby_ignored_when_relay_off_or_stale_or_grace(void) {
  StandbyDetector d;
  d.configure(1.0f, 1.0f, 10, true);

  StandbyInputs in{};
  in.now_ms = 100000; in.power_w = 0.1f;

  in.relay_on = false; in.sensor_ok = true;
  TEST_ASSERT_FALSE(d.update(in, 0).cut);
  TEST_ASSERT_TRUE(d.state() == StandbyState::kActive);

  in.relay_on = true; in.sensor_ok = false;
  TEST_ASSERT_FALSE(d.update(in, 0).cut);
  TEST_ASSERT_TRUE(d.state() == StandbyState::kActive);

  in.sensor_ok = true;
  in.now_ms = 105000;                     // relay baru ON di t=100000 -> masih grace 5 s
  TEST_ASSERT_FALSE(d.update(in, 100000).cut);
  TEST_ASSERT_TRUE(d.state() == StandbyState::kActive);
}

// ------------------------------------------------ 5. MODE MONITOR: PALES would_cut
static void test_monitor_mode_only_reports_would_cut(void) {
  StandbyDetector d;
  d.configure(1.0f, 1.0f, 10, /*auto=*/false);

  StandbyInputs in{};
  in.relay_on = true; in.sensor_ok = true; in.power_w = 0.1f;

  bool would = false;
  bool cut = false;
  for (uint32_t t = 20000; t <= 100000; t += 250) {
    in.now_ms = t;
    StandbyOutputs o = d.update(in, 0);
    would = would || o.would_cut;
    cut = cut || o.cut;
  }
  TEST_ASSERT_TRUE(would);
  TEST_ASSERT_FALSE(cut);                 // monitor TIDAK memutus relay
}

// ------------------------------------------------------------ 6. OVERCURRENT
static void test_overcurrent_trips_after_delay(void) {
  OvercurrentGuard g;
  g.configure(10.0f, 1000);

  OcInputs in{};
  in.relay_on = true; in.sensor_ok = true; in.current_a = 12.0f;

  bool tripped = false;
  for (uint32_t t = 0; t <= 1200; t += 250) {
    in.now_ms = t;
    tripped = g.update(in).tripped || tripped;
  }
  TEST_ASSERT_TRUE(tripped);
  TEST_ASSERT_TRUE(g.latched());
}

static void test_overcurrent_short_spike_does_not_trip(void) {
  OvercurrentGuard g;
  g.configure(10.0f, 1000);

  OcInputs in{};
  in.relay_on = true; in.sensor_ok = true;

  in.now_ms = 0;   in.current_a = 12.0f; g.update(in);
  in.now_ms = 500; in.current_a = 12.0f; g.update(in);   // hanya 500 ms
  in.now_ms = 750; in.current_a = 2.0f;
  TEST_ASSERT_FALSE(g.update(in).tripped);
  TEST_ASSERT_FALSE(g.latched());

  in.now_ms = 1000; in.current_a = 12.0f;
  TEST_ASSERT_FALSE(g.update(in).tripped);   // timer mulai ulang
}

static void test_overcurrent_stays_latched_until_reset(void) {
  OvercurrentGuard g;
  g.configure(10.0f, 500);

  OcInputs in{};
  in.relay_on = true; in.sensor_ok = true; in.current_a = 12.0f;
  in.now_ms = 0;   g.update(in);
  in.now_ms = 500; g.update(in);
  TEST_ASSERT_TRUE(g.latched());

  in.current_a = 1.0f; in.now_ms = 1000;
  TEST_ASSERT_TRUE(g.update(in).latched);

  g.reset();
  TEST_ASSERT_FALSE(g.latched());
}

// ------------------------------------------------------ 7. VALIDASI KONFIGURASI
static void test_config_validation_rejects_out_of_range(void) {
  AppConfig c;
  char err[80];

  TEST_ASSERT_TRUE(config_valid(c, err, sizeof err));

  c.trip_a = 20.0f;                        // batas atas 16 A
  TEST_ASSERT_FALSE(config_valid(c, err, sizeof err));
  TEST_ASSERT_TRUE(err[0] != '\0');

  c = AppConfig();
  c.tarif = 0.0f;                          // tarif harus > 0
  TEST_ASSERT_FALSE(config_valid(c, err, sizeof err));

  c = AppConfig();
  c.sess_off_w = 5.0f; c.sess_on_w = 2.0f; // off > on
  TEST_ASSERT_FALSE(config_valid(c, err, sizeof err));
}

// ---------------------------------------------------------- 8. PARSING JSON
static void test_config_parse_valid_and_invalid(void) {
  AppConfig c;
  char err[80];

  const char* ok_json =
      "{\"tarif\":1500.5,\"mode\":\"auto\",\"thr_w\":1.5,\"dur_min\":3,"
      "\"grace_s\":15,\"trip_a\":8.5,\"trip_ms\":800,\"sess_on_w\":2.5,"
      "\"sess_off_w\":0.4,\"sess_end_s\":45,\"remote_on\":true,\"telem_s\":10,\"rot\":1}";
  TEST_ASSERT_TRUE(config_parse_json(ok_json, c, err, sizeof err));
  TEST_ASSERT_TRUE(c.auto_mode);
  TEST_ASSERT_TRUE(c.remote_on);
  TEST_ASSERT_EQUAL_FLOAT(1500.5f, c.tarif);
  TEST_ASSERT_EQUAL_UINT32(800, c.trip_ms);

  AppConfig c2;
  TEST_ASSERT_FALSE(config_parse_json("{\"trip_a\":20}", c2, err, sizeof err));      // > 16 A
  TEST_ASSERT_FALSE(config_parse_json("{\"tarif\":-1}", c2, err, sizeof err));
  TEST_ASSERT_FALSE(config_parse_json("{\"mode\":\"ngawur\"}", c2, err, sizeof err));
  TEST_ASSERT_FALSE(config_parse_json("bukan json", c2, err, sizeof err));
  TEST_ASSERT_TRUE(config_parse_json("{}", c2, err, sizeof err));                    // objek kosong sah

  // parsing yang gagal tidak boleh mengubah konfigurasi
  AppConfig c3;
  c3.tarif = 1234.0f;
  TEST_ASSERT_FALSE(config_parse_json("{\"tarif\":9999,\"trip_a\":99}", c3, err, sizeof err));
  TEST_ASSERT_EQUAL_FLOAT(1234.0f, c3.tarif);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_session_start_and_end_by_power);
  RUN_TEST(test_session_ends_when_relay_off);
  RUN_TEST(test_energy_integration_10w_one_hour);
  RUN_TEST(test_tarif_change_affects_session_rp);
  RUN_TEST(test_standby_all_below_threshold_cuts);
  RUN_TEST(test_standby_one_sample_above_resets_timer);
  RUN_TEST(test_standby_ignored_when_relay_off_or_stale_or_grace);
  RUN_TEST(test_monitor_mode_only_reports_would_cut);
  RUN_TEST(test_overcurrent_trips_after_delay);
  RUN_TEST(test_overcurrent_short_spike_does_not_trip);
  RUN_TEST(test_overcurrent_stays_latched_until_reset);
  RUN_TEST(test_config_validation_rejects_out_of_range);
  RUN_TEST(test_config_parse_valid_and_invalid);
  return UNITY_END();
}


