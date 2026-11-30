# PROGRESS

Format mengikuti `docs/claude-rule/08_LAPORAN_JADWAL_CHECKLIST.md` §5.
Tanda: `[VERIFIKASI]` = belum dipastikan, `[SEMENTARA]` = nilai sementara.

---

## 2026-11-30 00:40 — P0 Struktur repo

- **Selesai:**
  - Struktur folder target: `docs/`, `firmware/`(+include, lib/logic, src, src/drivers, test), `infra/`(+mosquitto, mysql, scripts), `nodered/`(+test_payloads), `ml/`, `proteus/`, `report/`, `PROGRESS.md`.
  - `.gitignore` (rahasia, `.pio`, `__pycache__`, `node_modules`, data besar, artefak build).
  - `README.md` singkat (cara jalan, prinsip, peringatan keselamatan).
  - Paket panduan Claude Rule disalin ke `docs/claude-rule/` agar struktur sesuai dokumen 00 §3.
- **Cara menjalankan:** lihat README.md.
- **Asumsi:**
  - `> Asumsi:` Folder `Claude Rule/` dipertahankan sebagai sumber asli; salinan ada di `docs/claude-rule/`.
  - `> Asumsi:` Berkas kerja lama (`plan.md`, `casing/`, `onshape/`, `render/`, `review/`, `status.json`) dipertahankan. `plan.md` tidak lagi menjadi acuan; acuan = `docs/claude-rule/`.
- **[VERIFIKASI] terbuka:** –
- **[SEMENTARA] terbuka:** –
- **TODO berikutnya:** P1 firmware + tes native.

---

## 2026-11-30 — Lingkungan kerja (fakta mesin)

| Item | Nilai |
|---|---|
| PlatformIO Core | 6.2.0 (`%USERPROFILE%\.platformio\penv\Scripts\pio.exe`) |
| Platform terpasang | `espressif32` (toolchain **xtensa belum** terunduh) |
| Compiler host (gcc/g++/clang/cl) | **tidak ada** → tes native dijalankan lewat **Docker GCC** |
| Docker | server 29.9.3 aktif |
| Python | 3.13.17 (venv lokal `ml/.venv`; numpy/pandas/sklearn dipasang di venv) |

---

## 2026-11-30 — P1 Firmware v3 + tes native

- **Selesai:**
  - Proyek PlatformIO `firmware/` (env `esp32` + `native`).
  - Logika **murni** di `lib/logic/`: `app_config`, `session`, `standby`, `overcurrent`, `config_parse` (tanpa Arduino → bisa dites di PC).
  - Driver di `src/drivers.cpp`: PZEM via **Modbus RTU** (tanpa library), OLED (SH1106/SSD1306 via makro), relay/LED/buzzer.
  - 5 task FreeRTOS pinned (`task_sensing/network/ui/alarm/button`) + `store.cpp` (NVS + LittleFS).
  - `main.cpp`: relay OFF lebih dulu, watchdog lunak (frame basi > 3 s → relay OFF), `remote_on` untuk ON jarak jauh.
  - **Tes Unity 13 kasus** (seluruh butir docs 05 §8) → **13 lulus, 0 gagal**.
- **Cara menjalankan:**
  - `powershell -ExecutionPolicy Bypass -File firmware\test\run_native_tests.ps1` (Docker GCC)
  - `powershell -ExecutionPolicy Bypass -File firmware\test\build_check_arduino_cli.ps1` (kompilasi ESP32 via Arduino CLI)
  - `$pio run -d firmware -e esp32` (PlatformIO; lihat catatan jaringan di bawah)
- **Hasil kompilasi ESP32 (Arduino CLI, core 3.3.12):** **1.016.546 byte flash (77%)**,
  **49.916 byte RAM (15%)** → **berhasil**.
- **Kendala jaringan:** `pio run -e esp32` terhenti saat mengunduh framework Arduino-ESP32
  (~246 MB, `IncompleteRead`), lalu retry. Platform dipin ke `espressif32@6.9.0` karena
  default v8.0.0 membutuhkan toolchain RISC-V + Xtensa > 5 GB. **TODO:** ulangi build
  PlatformIO saat jaringan stabil.
- **Asumsi:**
  - `> Asumsi:` Tes native dijalankan di container `hems-native-tests:1` karena **tidak ada compiler host**.
  - `> Asumsi:` PZEM dibaca langsung lewat Modbus RTU (bukan library `PZEM004Tv30`) agar tidak bergantung API library.
- **[VERIFIKASI] terbuka:** level UART PZEM (pembagi 10k/20k), chip OLED (SH1106/SSD1306), relay aktif-high/low, kapasitas LittleFS.
- **[SEMENTARA] terbuka:** `thr_w=1.0`, `dur_min=5`, `sess_on_w=2.0`, `sess_off_w=0.5`, ambang `conf` LSTM 0,6.
- **TODO berikutnya:** upload ke perangkat (setelah sisi AC aman), uji UART PZEM dengan catu 5 V.

---

## 2026-11-30 — P2 Infrastruktur

- **Selesai:** `infra/docker-compose.yml` (Mosquitto auth+ACL, Node-RED login, **MySQL tanpa `ports:`**),
  `mosquitto/mosquitto.conf`, `mosquitto/acl` (esp32_plug01 / nodered / viewer),
  `mysql/schema.sql` (3 tabel), `mysql/views.sql` (**7 view**, bulan/tahun diberi `is_proyeksi=1`),
  `.env.example`, `README.md`, `scripts/make_mosquitto_passwd.ps1`, `scripts/test_mqtt.py`.
- **Cara menjalankan:** `cd infra; Copy-Item .env.example .env; powershell -File scripts\make_mosquitto_passwd.ps1; docker compose up -d`
- **Asumsi:** `> Asumsi:` Node-RED memakai env `${HEMS_*}`; bila dijalankan tanpa Docker, nilai diisi manual di editor (tidak di-commit).
- **[VERIFIKASI] terbuka:** TLS 8883 (butuh domain), versi Node-RED di VPS.

---

## 2026-11-30 — P3 Node-RED flows

- **Selesai:** `nodered/gen_flows.py` → `nodered/flows.json` (**94 node, 8 tab**, 0 id duplikat).
  Tab: `ingest`, `sesi_dan_event`, `kontrol`, `label_kebenaran`, `dashboard`, `alarm`, `ekspor`, `cadangan_supabase`.
  Dashboard memuat gauge V/I, chart daya, Rp sesi, Rp hari ini, dan grafik riwayat (bulanan/tahunan berlabel **PROYEKSI**).
- **Data uji:** `nodered/test_payloads/` 5 berkas (normal, sesi, would_cut, overcurrent, sensor_ok=false) — semua **JSON valid**.
- **Cara menjalankan:** import `flows.json` + pasang palet `node-red-dashboard` & `node-red-node-mysql`.
- **Asumsi:** `> Asumsi:` Node-RED 4.x; `node-red-node-mysql` untuk node `MySQLdatabase`.
- **TODO berikutnya:** uji penerimaan docs 06 §4 setelah `docker compose up`.

---

## 2026-11-30 — P4 Pipeline LSTM (data sintetis)

- **Selesai:** `ml/gen_sintetis.py` (5 kelas, kolom `sumber=sintetis`), `load_data.py` (CSV/MySQL),
  `windowing.py` (fitur P,I,V,PF,S,Q,ΔP; jendela = parameter), `split.py` (**per sesi** + `assert_disjoint`),
  `baseline.py` (aturan ambang + Random Forest), `lstm.py` (PyTorch kecil, CPU),
  `evaluate.py` (akurasi, macro-F1, confusion matrix PNG + CSV dengan penanda sumber),
  `infer_mqtt.py` (publish `/device`), `tests/test_no_leak.py`, `requirements.txt`, `README.md`.
- **Cara menjalankan:** lihat `ml/README.md` (venv + `run_pipeline.py`).
- **Hasil nyata (30 Nov, data SINTETIS, 40 sesi, win=24, stride=12, seed=42):**

  | model | akurasi | macro-F1 |
  |---|---|---|
  | aturan-ambang | 1.000 | 1.000 |
  | random-forest | 1.000 | 1.000 |
  | lstm (40 epoch, loss akhir 0,175) | 1.000 | 1.000 |

  Artefak: `ml/out/confusion_*.png`, `metrics_*.json`, `metrics_ringkas.csv`, `lstm_sintetis.pt`.
  Split: 28 sesi train / 12 sesi test, **disjoint** (dijaga `tests/test_no_leak.py`).
  > **Penting:** data sintetis terlalu mudah dipisahkan → angka 1.000 **tidak membuktikan**
  > performa pada data pengukuran nyata. Harus diulang dengan data Tahap Pantau.
- **Asumsi:** `> Asumsi:` PyTorch opsional; bila tidak dipasang, pipeline tetap jalan dengan kedua baseline.
- **[VERIFIKASI] terbuka:** hyperparameter LSTM, ukuran jendela final (menunggu data nyata).

---

## 2026-11-30 — P5 Berkas Proteus

- **Selesai:** `proteus/netlist.csv` (39 net), `proteus/rencana_uji.csv` (8 skenario S1–S8 + kolom hasil),
  `proteus/CATATAN.md` (hasil pemindaian library + batas simulasi + daftar screenshot).
- **Temuan penting:** Proteus terpasang = **Demonstration 8.17 SP5**, bukan Professional →
  `File > Save As` **wajib diuji** sebelum menggambar.
- **[VERIFIKASI] terbuka:** apakah library lokal memuat PZEM/HLSL/ESP32-Arduino; sumber library PZEM.

---

## 2026-11-30 — P6 Laporan 2 Des

- **Selesai:** `report/laporan_2026-12-02.md` (8 bagian + Lampiran A klaim yang dikoreksi), hanya berisi fakta dari docs 01 + PROGRESS.
- **Tanda `[ISI ZIDANE]`:** hasil build ESP32, status `ml/`, screenshot dashboard & skematik.

---

## 2026-11-30 (malam) — Paket lanjutan + LSTM DITUNDA

- **Selesai:**
  - `onshape/HEMS-Casing.fs` **v2**: `FeatureScript 3132` + `import ... common.fs 3132.0`;
    memperbaiki 2 bug v1 (BASE/LID menyatu; target boolean kosong). 195 baris, kurung seimbang.
  - `verify_all.ps1` — 5 pemeriksaan lokal sekali jalan (tes logika, kompilasi ESP32, split ML,
    validitas flows.json, kelengkapan artefak).
  - `firmware/wokwi/` — sketch demo logika + `diagram.json` + `bundle.ps1`;
    **terkompilasi: 271.244 B flash (20%), 22.212 B RAM (6%)**.
  - `MORNING_REPORT.md` — ringkasan + 3 langkah pertama.
  - `report/laporan_2026-12-02.md` diperbarui: build **77% flash / 15% RAM**, hasil ML sintetis
    ditandai "bukan hasil nyata", tes split lulus.
- **KEPUTUSAN: LSTM DITUNDA** (permintaan Zidane). Kode tetap di `ml/` (tidak dihapus);
  dashboard memakai `label_true` manual; `label_pred` kosong di laporan.
- **Batasan yang ditemukan:** akses browser otomasi **tidak tersedia** —
  tidak ada tool browser di sesi, tidak ada port CDP (`:9222`), Playwright/Puppeteer tidak terpasang.
  Automasi kanvas Onshape tanpa pengawasan juga berisiko → **tidak dilakukan**.
- **Cara menjalankan (baru):**
  - `powershell -ExecutionPolicy Bypass -File verify_all.ps1`
  - `powershell -ExecutionPolicy Bypass -File firmware\wokwi\bundle.ps1`
- **[VERIFIKASI] terbuka:** apakah `HEMS-Casing.fs` v2 berjalan di Onshape akun Zidane
  (belum bisa diuji dari sini — menunggu hasil Run).
- **TODO berikutnya:** paste v2 di Onshape → Commit → Run; `docker compose up`; uji MQTT.

---

## 2026-11-30 07:10 — Onshape: STL BERHASIL diimpor (milestone)

- **Selesai:** `hems-casing-EXACT.stl` (ekspor dari `casing/index.html`) berhasil diimpor ke
  Onshape → Part Studio baru **`hems-casing-EXACT`** (fitur `Import 1`).
  Notifikasi Onshape: `Uploaded ✓`, `Translated ✓`, `Post-processing done ✓`,
  tetapi **"Parts with faults have been imported"**.
- **Fakta teknis:** hasil impor = **62 part mesh** (bukan 1 solid). Ini **normal**, karena model
  asli disusun dari banyak primitif terpisah (panel, soket, PCB, modul) yang saling tumpang tindih.
- **Yang SUDAH bisa dilakukan:** melihat, memutar, menyembunyikan part, dan **Measure**
  (validasi 233 × 108 × 49,6 mm) — cukup untuk lampiran laporan & presentasi.
- **Yang BELUM:** model ini **bukan solid parametrik** dan **belum tentu manifold** → belum bisa
  di-fillet/ubah ukuran, dan **belum boleh langsung dicetak 3D**.
- **Opsi lanjutan (belum dikerjakan):**
  1. `Boolean → Union` semua part di Onshape → jadi 1 bodi (mungkin gagal di area faults),
  2. atau remodel parametrik (FeatureScript masih error di blok `precondition`;
     jalur paling pasti: klik **"New feature"** di Feature Studio lalu pakai header yang benar),
  3. atau desain ulang di Onshape/Tinkercad memakai `docs/casing-dimensions.md` sebagai acuan.
- **Catatan:** `HEMS-Casing.fs` juga sudah terunggah sebagai lampiran dokumen (bukan Feature Studio) —
  tidak berbahaya, boleh dibiarkan.

| Arduino CLI (cadangan) | 1.6.0, core `esp32 3.3.12` |
