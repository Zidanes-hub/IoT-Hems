# FIRMWARE v3 — Smart Plug HEMS

Acuan: `docs/claude-rule/05_FIRMWARE_V3.md`
Board: **ESP32 DevKit 30-pin (WROOM-32)** · `esp32doit-devkit-v1` · framework Arduino-ESP32

## Struktur

```
firmware/
├─ platformio.ini          env: esp32 + native
├─ include/
│   ├─ pins.h              pinout (docs 03)
│   ├─ config_defaults.h   default & saklar kompilasi
│   └─ secrets.example.h   SALIN -> secrets.h (tidak di-commit)
├─ lib/logic/              LOGIKA MURNI (tanpa Arduino, dites native)
│   ├─ app_config.{h,cpp}  struct + validasi rentang
│   ├─ session.{h,cpp}     deteksi sesi + integrasi energi
│   ├─ standby.{h,cpp}     FSM ACTIVE -> PENDING -> CUT
│   ├─ overcurrent.{h,cpp} trip bertunda + latch
│   └─ config_parse.{h,cpp} parser JSON datar untuk /config
├─ src/
│   ├─ main.cpp            globals + setup + watchdog lunak
│   ├─ app_state.h         state bersama antar task
│   ├─ store.{h,cpp}       NVS (config) + LittleFS (buffer offline)
│   ├─ drivers.{h,cpp}     PZEM (Modbus), OLED, relay, LED, buzzer
│   ├─ task_sensing.cpp    Core 1, prio 4
│   ├─ task_network.cpp    Core 0, prio 2
│   ├─ task_ui.cpp         Core 1, prio 1
│   ├─ task_alarm.cpp      Core 1, prio 3
│   └─ task_button.cpp     Core 1, prio 3
├─ test/
│   ├─ unity/              framework Unity (vendored)
│   ├─ test_logic.cpp      13 tes (docs 05 §8)
│   ├─ Dockerfile          image tes native
│   └─ run_native_tests.ps1
└─ legacy_arduino/         sketsa Arduino lama (arsip, bukan target build)
```

## Build & tes

```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"

# 1) tes logika murni — tanpa hardware, tanpa compiler host (pakai Docker)
powershell -ExecutionPolicy Bypass -File firmware\test\run_native_tests.ps1

# 2) build firmware ESP32
& $pio run -d firmware -e esp32

# 3) upload (hanya setelah sisi 220 V aman; lihat dokumen 02)
& $pio run -d firmware -e esp32 -t upload
& $pio device monitor -b 115200
```

### Hasil tes native (30 Nov 2026)

```
13 Tests 0 Failures 0 Ignored
OK
```

Dijalankan di container `hems-native-tests:1` (Alpine + g++ 13) karena mesin ini **tidak punya**
gcc/g++/clang host.

### Hasil kompilasi ESP32 (30 Nov 2026)

```
Sketch uses 1016546 bytes (77%) of program storage space. Maximum is 1310720 bytes.
Global variables use 49916 bytes (15%) of dynamic memory, leaving 277764 bytes for local variables.
KOMPILASI BERHASIL
```

Dua jalur kompilasi:

| Jalur | Status | Catatan |
|---|---|---|
| **Arduino CLI** (cadangan, cepat) | ✅ **berhasil** — `firmware/test/build_check_arduino_cli.ps1` | memakai core `esp32:esp32 3.3.12` yang sudah terpasang di mesin |
| **PlatformIO** `pio run -e esp32` | ⚠️ belum selesai | platform dipin ke `espressif32@6.9.0`; unduhan framework (~246 MB) **terputus** karena jaringan, lalu retry. Ulangi saat jaringan stabil. |

> Catatan: PlatformIO default menarik **espressif32 v8.0.0** yang membutuhkan toolchain
> RISC-V **dan** Xtensa (> 5 GB). Karena itu versi dipin ke **6.9.0** (xtensa saja).

## Konfigurasi

Kredensial **tidak** ada di repo:
```powershell
Copy-Item firmware\include\secrets.example.h firmware\include\secrets.h
# isi WIFI_SSID / WIFI_PASS / MQTT_*
```
Tanpa `secrets.h`, build tetap jalan dengan placeholder + `#warning`.

### Saklar kompilasi (`config_defaults.h`)

| Makro | Default | Arti |
|---|---|---|
| `USE_REAL_PZEM` | 1 | 0 = potensiometer GPIO34 (simulasi) |
| `RELAY_ACTIVE_LOW` | 0 | 1 bila modul relay aktif-low |
| `OLED_SH1106` | 1 | 1 = SH1106 (1,3"), 0 = SSD1306 |

### Parameter runtime (NVS namespace `hems`, kunci ≤ 15 karakter)

| Kunci | Default | Catatan |
|---|---|---|
| `tarif` | 1444.70 | Rp/kWh |
| `mode` | `monitor` | `monitor` / `auto` |
| `thr_w` | 1.0 | ambang standby — `[SEMENTARA]` |
| `dur_min` | 5 | jendela standby — `[SEMENTARA]` |
| `grace_s` | 10 | tenggang setelah relay ON |
| `trip_a` | 10.0 | batas arus (validasi 1–16 A) |
| `trip_ms` | 1000 | penundaan trip |
| `sess_on_w` | 2.0 | mulai sesi — `[SEMENTARA]` |
| `sess_off_w` | 0.5 | akhir sesi — `[SEMENTARA]` |
| `sess_end_s` | 60 | lama di bawah batas |
| `remote_on` | false | izinkan ON dari dashboard |
| `telem_s` | 5 | interval telemetri |
| `rot` | 0 | rotasi OLED |

Diubah dari dashboard via `/config` (retained) dan **berlaku tanpa WiFi** setelah diterima.

## MQTT (dasar `hems/zidane-doni/plug01`)

| Topik | Arah | Isi |
|---|---|---|
| `/telemetry` | ESP→broker | `voltage, current, power, energy_kwh, pf, freq, relay, alarm, sensor_ok, cost_rp, uptime_s, ts, mode, state, session_kwh, session_rp` |
| `/status` | ESP→broker (retained) | `ON`/`OFF` |
| `/alarm` | ESP→broker | `{"type":"OVERCURRENT","current":..,"limit":..}` |
| `/cmd` | dashboard→ESP | `ON`/`OFF`/`RESET` |
| `/config` | dashboard→ESP (retained) | JSON parameter |
| `/event` | ESP→broker | `{"ts","type","detail"}` |
| `/device` | server→ESP | `{"label","conf","ts"}` (conf ≥ 0,6 `[SEMENTARA]`) |
| `/lwt` | ESP→broker (retained) | `online`/`offline` |

**`ON` dari dashboard hanya dijalankan bila `remote_on = true`** (docs 02 §3). `OFF` dan `RESET`
selalu diizinkan.

## Perilaku keselamatan yang diterapkan

1. **Relay OFF lebih dulu** di `setup()`, sebelum WiFi/MQTT dinyalakan.
2. Trip overcurrent **bertunda** + **latch**; reset hanya lewat tombol/dashboard.
3. `sensor_ok=false` → **tidak** auto-cut, tidak dianggap daya 0, alarm `ALARM_SENSOR`.
4. **Watchdog lunak**: frame sensing basi > 3 s → relay dipaksa OFF.
5. Mode `monitor` tidak pernah memutus relay (hanya `would_cut`).
6. Tanpa `delay()` di task; ISR hanya `g_btn_pressed = true` (`IRAM_ATTR`).

## `[VERIFIKASI]` yang masih terbuka

- Level UART PZEM (5 V → 3,3 V): pembagi **10 kΩ / 20 kΩ** diasumsikan cukup.
- Chip OLED: SH1106 vs SSD1306 (default SH1106).
- Modul relay: aktif-high atau aktif-low (default aktif-high).
- `thr_w`, `dur_min`, `sess_on_w`, `sess_off_w` masih `[SEMENTARA]` (menunggu data Tahap Pantau).
- Kapasitas LittleFS untuk buffer offline (**belum dihitung** dari partisi nyata).
- Belum ada: kirim-ulang buffer periodik (baru saat reconnect).

> Firmware ini **lulus compile & tes logika**, tetapi **belum diuji pada perangkat keras**.
