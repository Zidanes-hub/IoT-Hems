# 05 — FIRMWARE V3 (ESP32, FreeRTOS dual-core)

Baca dulu `02_KESELAMATAN_AC.md`. Framework: PlatformIO + Arduino-ESP32, board `esp32doit-devkit-v1`.

## 1. Aturan kode
- Tidak ada `delay()` yang memblokir; pakai `vTaskDelay()`/`vTaskDelayUntil()`, queue, mutex, `xTaskCreatePinnedToCore()`.
- ISR hanya memberi semaphore (`IRAM_ATTR`). Jangan menyentuh WiFi dari Core 1.
- Pantau stack (`uxTaskGetStackHighWaterMark`) dan catat saat debug.
- Kode modular: logika murni di `lib/logic/` (tanpa Arduino) agar bisa dites di env `native`.
- Nama field MQTT/JSON **tidak diubah** dari v2 (lihat bagian 5).
- Tarif dan semua ambang berasal dari konfigurasi, **bukan konstanta**.

## 2. Struktur proyek
```
firmware/
├─ platformio.ini            (env: esp32, native)
├─ include/pins.h            (pinout dari dokumen 03)
├─ include/config_defaults.h
├─ lib/logic/                (murni C++)
│   ├─ session.{h,cpp}       (deteksi sesi + integrasi energi)
│   ├─ standby.{h,cpp}       (mesin status standby)
│   ├─ overcurrent.{h,cpp}   (trip bertunda + latch)
│   └─ config_parse.{h,cpp}  (validasi JSON /config)
├─ src/
│   ├─ main.cpp
│   ├─ task_sensing.cpp  task_network.cpp  task_ui.cpp
│   ├─ task_alarm.cpp    task_button.cpp
│   ├─ config_store.cpp  (NVS, mutex)
│   ├─ offline_buffer.cpp (LittleFS)
│   └─ drivers/ (pzem, oled, relay)
└─ test/                     (Unity, env native)
```
Saklar kompilasi: `USE_REAL_PZEM` (0 = potensiometer GPIO34, 1 = PZEM), `RELAY_ACTIVE_LOW`, `OLED_SH1106` (0/1).

## 3. Task
| Task | Core | Prio | Fungsi |
|---|---|---|---|
| `TaskSensing` | 1 | 4 | Baca PZEM tiap 250 ms; integrasi energi; sesi; standby; trip; kirim ke `qSensor` |
| `TaskNetwork` | 0 | 2 | WiFi, MQTT (auth), NTP, publikasi 5 s, `/cmd`, `/config`, `/device`, LWT, buffer offline, simpan kWh tiap 60 s |
| `TaskUI` | 1 | 1 | OLED (mutex I2C) |
| `TaskAlarm` | 1 | 3 | LED merah + buzzer; bunyi saat cut-off |
| `TaskButton` | 1 | 3 | Debounce dari ISR; reset alarm / toggle relay |
Mutex: `mtxData`, `mtxI2C`, `mtxCfg`. Queue: `qSensor` (sensing → network).

## 4. Konfigurasi (NVS, kunci ≤ 15 karakter)
| Kunci | Tipe | Default | Catatan |
|---|---|---|---|
| `tarif` | float | 1444.70 | Rp/kWh |
| `mode` | string | `monitor` | `monitor`/`auto` |
| `thr_w` | float | 1.0 `[SEMENTARA]` | ambang standby |
| `dur_min` | float | 5 `[SEMENTARA]` | jendela standby |
| `grace_s` | int | 10 | masa tenggang setelah relay ON |
| `trip_a` | float | 10.0 | batas arus |
| `trip_ms` | int | 1000 | penundaan trip |
| `sess_on_w` | float | 2.0 `[SEMENTARA]` | mulai sesi |
| `sess_off_w` | float | 0.5 `[SEMENTARA]` | batas deteksi akhir sesi |
| `sess_end_s` | int | 60 | lama di bawah batas |
| `remote_on` | bool | false | izinkan ON dari dashboard |
| `telem_s` | int | 5 | interval telemetri |
| `rot` | int | 0 | rotasi OLED |
Validasi saat menerima `/config`: tolak nilai di luar rentang wajar (mis. `trip_a` 1–16, `tarif` > 0). Konfigurasi berlaku **tanpa WiFi** setelah pernah diterima.

## 5. Kontrak MQTT (dasar `hems/zidane-doni/plug01`)
| Topik | Arah | Isi |
|---|---|---|
| `/telemetry` | ESP→broker | JSON: `voltage, current, power, energy_kwh, pf, freq, relay ("ON"/"OFF"), alarm, sensor_ok, cost_rp, uptime_s` + `ts, mode, state, session_kwh, session_rp` tiap 5 s |
| `/status` | ESP→broker (retained) | `ON`/`OFF` |
| `/alarm` | ESP→broker | `{"type":"OVERCURRENT","current":..,"limit":..}` |
| `/cmd` | dashboard→ESP | teks `ON`/`OFF`/`RESET` |
| `/config` | dashboard→ESP (retained) | JSON parameter (bagian 4) |
| `/event` | ESP→broker | `{"ts","type","detail"}`; type: `standby_pending`, `would_cut`, `cut`, `manual_on`, `overcurrent_trip`, `session_start`, `session_end` |
| `/device` | server→ESP | `{"label":"charger_hp","conf":0.91,"ts":..}`; tampilkan bila `conf` ≥ 0,6 `[SEMENTARA]` dan pesan baru (< 60 s) |
| `/lwt` | ESP→broker (retained) | `online`/`offline` (terpisah dari `/status`) |
Koneksi MQTT memakai user/password dan LWT. Kredensial dari NVS atau `secrets.h` yang **tidak** ikut git.

## 6. Logika inti
**Sesi:** mulai bila relay ON dan `P ≥ sess_on_w` setelah sebelumnya < `sess_on_w`. Akhir bila `P < sess_off_w` selama `sess_end_s`, atau relay dimatikan. Selama sesi: `session_kwh += P × Δt / 3.6e6` (Δt dalam ms ÷ 1000 → detik), `session_rp = session_kwh × tarif`. Bandingkan dengan counter energi PZEM (resolusi ±1 Wh `[VERIFIKASI]`). Publikasi `session_start`/`session_end` dengan kWh dan Rp.

**Standby (`ACTIVE → STANDBY_PENDING → CUT`):** `P < thr_w` pada **semua sampel** selama `dur_min` → `CUT`. Jika `P ≥ thr_w` di tengah, kembali ke `ACTIVE` dan timer direset. Abaikan relay OFF, `sensor_ok=false`, dan `grace_s` setelah relay ON. Mode `monitor`: tidak memutus relay, hanya event `would_cut`. Setelah `CUT`, relay mati dan **hanya hidup lagi lewat tombol/dashboard**.

**Overcurrent:** `arus > trip_a` selama `trip_ms` → relay OFF, **latch**, buzzer + LED merah + `/alarm` + event; reset hanya tombol/dashboard.

**Prioritas:** manual mengalahkan otomatis (pola Tsai et al. 2016), kecuali trip overcurrent (latch).

## 7. Buffer offline (LittleFS)
Rekaman ringkas ditulis saat MQTT putus lalu dikirim ulang. **Hitung kapasitas** dari ukuran partisi: pada interval 5 s dan ±90 byte/baris ≈ 1,5 MB/hari. Bila penuh, catat **gap** dan hentikan penulisan (jangan menimpa tanpa tanda).

## 8. Tes wajib di env native (Unity)
1. Sesi: naik dari 0 → mulai; 0 lama → selesai; relay OFF → selesai.
2. Integrasi energi: beban 10 W selama 1 jam → 0,010 kWh (toleransi 0,5%).
3. Standby: semua sampel di bawah ambang → CUT; satu sampel di atas → reset timer.
4. Standby diabaikan saat relay OFF, `sensor_ok=false`, dan masa tenggang.
5. Mode monitor → hanya `would_cut`, tidak ada pemutusan.
6. Trip: arus > batas selama `trip_ms` → trip; lonjakan singkat → tidak trip; setelah trip tetap latch.
7. Validasi konfigurasi: menolak nilai di luar rentang.
8. Tarif berubah → `session_rp` ikut berubah.

## 9. Celah v2 → v3 yang harus tertutup
| # | Celah | Perbaikan |
|---|---|---|
| 1 | Trip instan | Trip bertunda |
| 2 | Tak ada sesi/standby/config | Mesin status + `/config` + NVS |
| 3 | Tarif terkode | Dari `/config` |
| 4 | Tak ada timestamp | NTP + `ts` |
| 5 | Tak ada buffer offline | LittleFS |
| 6 | Broker publik | Broker berautentikasi |
| 7 | Relay OFF → arus 0 | Logika mengabaikan relay OFF |
| 8 | `sensor_ok=false` memakai nilai lama | Logika tidak jalan pada data basi |
| 9 | `energyKwh` dari counter PZEM menimpa NVS | Integrasi sendiri untuk sesi; bandingkan dengan counter |

## 10. Keluaran yang diharapkan dari Cline
Proyek yang **terkompilasi** untuk `esp32` dan tes `native` yang lulus, plus `firmware/README.md` (cara build, flash, konfigurasi, daftar `[VERIFIKASI]`). Jangan melakukan upload ke perangkat.
