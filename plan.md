# PLAN — Smart Plug IoT HEMS Anak Kos

> ## ⚠️ STATUS (30 Nov 2026)
> **Dokumen ini SUDAH DIGANTIKAN** oleh paket `docs/claude-rule/` (v4.2). Acuan kerja sekarang: `PROGRESS.md`.
> **LSTM (Pilar C): DITUNDA** atas permintaan Zidane. Kode tetap ada di `ml/` dan masih bisa dijalankan,
> tetapi tidak dikerjakan sampai ada instruksi baru. Dashboard memakai `label_true` manual.
> Lihat `MORNING_REPORT.md` untuk status terkini + langkah berikutnya.

> **Versi 1.0 · 29 November 2026**
> **Pemilik**: Zidane Surya Nugraha (NIM 607022400036) · **Anggota**: Doni Rizky Alberto Purba (NIM 607022400081) · D3TK-48-GAB 01
> **Mata kuliah**: Internet of Things & Sistem Tertanam (Embedded)
> **Judul**: "Rancang Bangun Smart Plug IoT Berbasis ESP32 dan Node-RED: Manajemen Energi & Proteksi Standby Power Perangkat Anak Kos"
> **Sumber isi**: `docs/master-plan-v4.1.md` (28 Nov 2026) + keputusan diskusi 29 Nov 2026 + **verifikasi langsung pada laptop kerja**.
> **Dokumen ini = satu-satunya acuan eksekusi.**

---

## 0. Peta dokumen

| Dokumen | Fungsi |
|---|---|
| `plan.md` (ini) | Acuan kerja harian: keputusan, pinout, backend, jadwal, TODO |
| `docs/master-plan-v4.1.md` | Rujukan lengkap: kurikulum, klaim ilmiah, referensi jurnal |
| `docs/proteus-schematic-brief.md` | Instruksi menggambar skematik (versi Proteus — lihat `tools-decision.md` untuk jalur utama EasyEDA) |
| **`docs/tools-decision.md`** | **Keputusan alat (D10)**: EasyEDA + CircuitLab + Onshape + Colab, semua cloud/tim |
| **`docs/casing-measure.md`** | Formulir M1–M7 — wajib diisi sebelum menggambar casing/PCB |
| **`docs/circuitlab-3-sirkuit.md`** | Paket 3 sirkuit simulasi AC (C1/C2/C3) + target hasil numerik |
| **`docs/easyeda-schematic-guide.md`** | Panduan skematik EasyEDA 2 sheet + aturan isolasi + DoD |
| `docs/links.md` | Daftar tautan cloud + status + hasil simulasi |
| `docs/bom.md` | Daftar belanja + status kepemilikan |
| `docs/checklist-safety-ac.md` | Gerbang wajib sebelum menyentuh 220 V |
| `render/*.png` + `review/REVIEW-HEMS.html` | Visual model 3D + hasil audit |

Aturan konflik: **plan.md menang** atas v4.1 karena memuat hasil verifikasi paling baru.

---

## 1. Ringkasan

Smart plug pass-through ESP32 untuk anak kos, tiga pilar:

| Pilar | Pertanyaan yang dijawab | Teknologi |
|---|---|---|
| **A. Sadar biaya** | "Perangkat ini sudah makan berapa rupiah?" | PZEM-004T → kWh → Rp, OLED 1,3", dashboard |
| **B. Hemat otomatis** | "Berapa yang terbuang saat standby?" | State machine + relay |
| **C. Mengenali perangkat** | "Yang dicolok itu apa?" | LSTM klasifikasi (di laptop/server, **bukan** ESP32) |
| *Keselamatan* | "Kalau arus lebih?" | Trip bertunda + fuse 10 A (proteksi primer) |

**Keluar cakupan:** auto-eject steker, LSTM on-device, peramalan daya, multi-plug.

---

## 2. Keputusan yang dikunci 29 Nov 2026

| # | Keputusan | Alasan / catatan |
|---|---|---|
| **D1** | **ESP32 = DevKit 30-pin, modul WROOM-32** (papan kiri). S3 disimpan sebagai cadangan | 30-pin memiliki GPIO16/17 (UART PZEM), 21/22 (I2C), 25/26, 18/19, 4, 34. S3 (N16R8) memakai GPIO35–37 untuk PSRAM dan GPIO22–25 tidak tersedia → pinout harus dipetakan ulang, tanpa keuntungan untuk proyek ini |
| **D2** | **OLED 1,3" 128×64** (bukan 0,96") | Active area 29,4 × 14,7 mm — cocok dengan jendela pada model 3D. **Cek chip: SH1106 (umum di 1,3") vs SSD1306** → library berbeda (Adafruit SH110X vs SSD1306) |
| **D3** | **Node-RED = akun kampus** `nrXX.smartproject.my.id` | Tidak install lokal (lokal terbukti belum ada). Akun diambil dari sheet "TUBES IOT" |
| **D4** | **Database = MySQL kampus** (`kelompokXX`) | Menggantikan Supabase/PostgreSQL pada v4.1 §10 |
| **D5** | **Broker MQTT = kampus** | HiveMQ publik hanya untuk pengembangan. Broker publik tanpa auth = siapa pun bisa kirim `OFF`/`RESET` |
| **D6** | **Simulasi + praktik, bertahap**: Wokwi (logika) → breadboard tegangan rendah → uji AC terakhir | Uji AC baru setelah kotak tertutup, fuse terpasang, foto wiring diperiksa orang kompeten |
| **D7** | **PCB bukan syarat logging** — logging 12 Des pakai Rencana B (perfboard/modul) | PCB berjalan paralel, dipesan setelah skematik beku |
| **D8** | **Beli stopkontak dulu lalu ukur manual**; PZEM dipesan sekarang | Stopkontak menentukan dimensi casing; PZEM waktu tunggunya paling lama |
| **D9** | Fokus kerja: **Zidane**; Doni di bagian lapangan & sulit dihubungi | Jadwal disusun agar bisa jalan sendiri |

### 2.1 Keputusan yang MASIH TERBUKA

| # | Terbuka | Dampak bila belum diputuskan |
|---|---|---|
| **O1** | **Casing**: 233 × 108 × 49,6 mm (model 3D "satu bodi", PCB 112 × 84 mm, terminal IN/OUT) **atau** 78 × 60 × 40 mm (v4.1 §5.1, model pass-through soket EU Type F) | Menentukan layout PCB & pemesanan 12–14 Des |
| **O2** | **Akun yang diklaim**: Node-RED `nrXX` + MySQL `kelompokXX` (baris "Belum diambil") | Tidak bisa menyusun flow & DDL final |
| ~~O3~~ | ~~Tool PCB final~~ → **DIPUTUSKAN (D10)**: EasyEDA (skematik+PCB) + CircuitLab (simulasi AC) + Onshape (casing) + Colab (LSTM) | Lihat `docs/tools-decision.md` |
| **O4** | Chip OLED: SH1106 atau SSD1306 | Menentukan library firmware |
| **O5** | Charger laptop, charger HP, kipas, lampu 5 W — spesifikasi watt nyata | Menentukan ambang standby yang realistis |
| **O6** | Pendamping uji 220 V (nama orang) | Gerbang keselamatan wajib |

---

## 3. Kondisi nyata lingkungan kerja (diverifikasi 29 Nov 2026)

| Item | Status | Detail / bukti |
|---|---|---|
| **Proteus** | ⚠️ **Demonstration 8.17 SP5** | `LicenceFamily=Demonstration`, `Product=Proteus Demonstration`, path `C:\Program Files (x86)\Labcenter Electronics\Proteus 8 Demonstration`, `proteus.ini → Program=Proteus Demonstration`. **Belum diverifikasi** apakah bisa menyimpan desain & layout PCB |
| Library Proteus | 145 file `.LIB` | **ESP32 hanya ESP32-S3 via MicroPython** (`UPYTHON.LIB` → `UPESP32S3.MDF`, `uPython.dll`; juga `NANO ESP32`, `PI PICO W`). **Tidak ada** ESP32 mode Arduino-IDE, **tidak ada** PZEM-004T, HLK-PM01, SSD1306 |
| Komponen AC & driver | ✅ **Ada semua** | `ALTERNATOR`+`POT-HG` (ACTIVE), `FUSE` (DEVICE), `2N2222`/`BC547` (BIPOLAR), `1N4007` (DIODE), `VARISTOR` (EPCOS), relay (RELAYS), lampu (ACTIVE/DEVICE), AC Voltmeter/Ammeter (SYSDVC) |
| Toolchain AVR | ✅ ada | `avr-gcc 4.9.2` bawaan Proteus (`Tools\ARDUINO\hardware\tools\avr\bin`) — untuk compile ke `.hex` |
| Node.js / npm | ✅ ada | `C:\Program Files\nodejs` |
| Node-RED lokal | ❌ tidak ada | Global: `n8n@2.41.7`, `@google/gemini-cli@0.68.0`, `pnpm@12.18.0` |
| Python | ⚠️ 3.13.17, **tanpa paket ML** | Tidak ada numpy, pandas, scikit-learn, tensorflow, torch |
| ffmpeg | ✅ ada | bawaan Proteus `BIN\ffmpeg.exe` (untuk turntable/animation) |
| Model 3D casing | ✅ terbaca sebagai kode | `three.js r128`, ±311 baris JS prosedural. Casing **233 × 108 × 49,6 mm**, PCB **112 × 84 mm**, 4 lubang M3, jendela OLED 29,4 × 14,7 mm (pas untuk 1,3") |

### 3.1 Konsekuensi langsung
1. **Proteus hari ini = skematik + (mungkin) PCB + 3D**, bukan simulator firmware ESP32 Arduino. Firmware tetap disimulasikan di **Wokwi**.
2. Model **PZEM & HLK tidak ada** → skematik memakai sumber 5 V DC dan meter AC (lihat `docs/proteus-schematic-brief.md`).
3. **Node-RED & MySQL memakai kampus** → konektivitas dari WiFi kos **wajib diuji** sebelum 12 Des.
4. Pilar C (LSTM) butuh **persiapan environment Python** (venv 3.11/3.12 + TensorFlow/PyTorch) — jangan menunggu 29 Des.

---

## 4. Arsitektur (4 layer)

```
[Layer 1 · Perangkat]        ESP32 DevKit 30-pin + PZEM-004T v3 + relay + OLED 1,3" + buzzer/LED/tombol
        │ UART2 (16/17), tingkat tegangan 5V→3.3V (pembagi 10k/20k)
        ▼
[Layer 2 · Transport]        MQTT (broker kampus) · topik hems/<id>/plug01/...
        ▼
[Layer 3 · Middleware]       Node-RED kampus (nrXX.smartproject.my.id)
                             ├─ dashboard (gauge, chart, Rp per sesi/hari/minggu/bulan/tahun)
                             ├─ kalkulasi Rp, label perangkat (ground truth)
                             └─ tulis ke MySQL
        ▼
[Layer 4 · Data & Analitik]  MySQL kampus (kelompokXX): energy_log, sessions, events
                             + skrip Python LSTM (inferensi → publish ke /device)
```

---

## 5. Hardware

### 5.1 Papan & pinout (ESP32 DevKit 30-pin, WROOM-32)

| Fungsi | GPIO | Catatan |
|---|---|---|
| PZEM RX / TX (UART2) | **16 / 17** | **PZEM TX (5 V) → GPIO16 lewat pembagi 10 kΩ / 20 kΩ** atau level shifter |
| OLED SDA / SCL (I2C) | **21 / 22** | Mutex I2C; 1,3" umumnya alamat `0x3C` |
| Relay | **26** | Aktif-high; koil 5 V via NPN 2N2222 + R 1 kΩ + dioda flyback 1N4007 |
| Buzzer aktif | **25** | Via NPN 2N2222/BC547 + R 1 kΩ |
| LED WIFI (biru) | **18** | + R 330 Ω |
| LED ALARM (merah) | **19** | + R 330 Ω |
| Tombol | **4** | Ke GND, `INPUT_PULLUP`, interupsi falling + `IRAM_ATTR` |
| Potensiometer (dummy) | **34** | Hanya mode simulasi (input-only) |
| LED PWR (hijau) | 3V3 | Langsung + R 330 Ω |

> **Cek fisik wajib (5 menit):** tulisan di perisai logam harus **WROOM-32** (bukan WROVER — WROVER memakai GPIO16/17 untuk PSRAM), jumlah pin 30, jarak header, dan jenis USB (micro/Type-C).

### 5.2 Komponen inti

| Komponen | Spesifikasi | Status |
|---|---|---|
| ESP32 DevKit | 30-pin WROOM-32 | ✅ ada |
| PZEM-004T | **v3.0, varian 10 A** (batas total ~2.200 W) | 🛒 **pesan sekarang** |
| HLK-PM01 | 220 VAC → 5 V, 3 W (atau HLK-5M05 bila arus mepet) | 🛒 |
| Relay | 1 channel 5 V, 10 A 250 VAC | 🛒 |
| OLED | **1,3" I2C 128×64** (SH1106/SSD1306 — cek) | 🛒 |
| Buzzer | aktif 5 V + NPN + R 1kΩ | 🛒 |
| Proteksi | fuse 10 A ×2 (+cadangan), fuse 1 A, MOV 14D471K, 1N5819, 100 µF + 100 nF | 🛒 |

Daftar lengkap: **`docs/bom.md`**.

### 5.3 Casing & mekanik (O1 terbuka)

| Varian | Dimensi | Konsekuensi |
|---|---|---|
| **Model 3D sekarang** | 233 × 108 × 49,6 mm, PCB 112 × 84 mm, terminal IN/OUT, kabel + steker | Ruang lega; bukan "pass-through" tapi kotak colokan. Perlu diukur ulang setelah stopkontak dibeli |
| **v4.1 §5.1** | 78 × 60 × 40 mm, soket EU Type F depan, steker belakang | Ringkas, tapi PCB 112×84 **tidak muat** → PCB harus didesain ulang 2× lebih kecil |

**Aturan:** jangan freeze skematik (12–14 Des) sebelum O1 diputuskan, karena footprint & posisi konektor mengikuti casing.

---

## 6. Firmware v3 (FreeRTOS dual-core)

| Task | Core | Prio | Fungsi |
|---|---|---|---|
| `TaskNetwork` | 0 | 2 | WiFi, MQTT, publish, terima `/cmd` & `/config`, NTP, LWT, buffer offline |
| `TaskSensing` | 1 | 4 | PZEM tiap **250 ms** (batas keras sensor), integrasi kWh, sesi, standby, trip bertunda, kirim ke queue |
| `TaskUI` | 1 | 1 | OLED (mutex), layout status + Rp sesi |
| `TaskAlarm` | 1 | 3 | LED merah + buzzer, bunyi saat cut-off |
| `TaskButton` | 1 | 3 | Debounce dari ISR; reset alarm / toggle relay |

**Aturan kode (wajib):** `vTaskDelay()`/`vTaskDelayUntil()` — **tidak ada `delay()`**; ISR hanya memberi semaphore (`IRAM_ATTR`); `xTaskCreatePinnedToCore()`; jangan menyentuh WiFi dari Core 1; pantau `uxTaskGetStackHighWaterMark`.

**Konfigurasi di NVS** (diubah dari dashboard via `/config`, berlaku tanpa WiFi setelah pernah diterima):
`tarif` (default **1444.70**), `mode` (`monitor`/`auto`), `thr_w`, `dur_min`, `trip_a` (10), `trip_ms`, `sess_on_w`, `sess_end_s`. Struct dilindungi mutex.

**Buffer offline:** LittleFS saat MQTT putus → kirim ulang; hitung kapasitas partisi, catat gap bila penuh; cadangan CSV di sisi Node-RED.

### 6.1 Celah v2 → v3 yang harus ditutup

| # | Celah v2 (Wokwi) | Perbaikan v3 |
|---|---|---|
| 1 | Trip overcurrent instan | Trip **bertunda** (`trip_a` + `trip_ms`) |
| 2 | Tidak ada sesi/standby/config | State machine + `/config` + NVS |
| 3 | Tarif terkode Rp 1.444,70 | Tarif dari `/config` |
| 4 | Tidak ada timestamp | NTP + field `ts` |
| 5 | Tidak ada buffer offline | LittleFS |
| 6 | Broker publik tanpa auth | Broker kampus |
| 7 | Relay OFF → arus 0 dianggap standby | Logika standby/sesi mengabaikan kondisi relay OFF |
| 8 | `sensor_ok=false` memakai nilai lama | Logika standby/trip berhenti bila data basi |
| 9 | `energyKwh` dari counter PZEM | Integrasi daya di ESP32 untuk sesi; counter PZEM hanya pembanding |

---

## 7. Logika: sesi, standby cut-off, overcurrent

### 7.1 Sesi (colok → lepas)
- **Mulai:** relay ON dan daya naik melewati `sess_on_w` setelah sebelumnya mendekati nol.
- **Selesai:** daya di bawah batas deteksi selama `sess_end_s`, atau relay dimatikan.
- Selama sesi ESP32 **mengintegrasikan** `P × Δt` → `session_kwh`; `session_rp = session_kwh × tarif` (counter PZEM resolusinya 1 Wh — terlalu kasar untuk beban 5 W).
- Publish `session_start` / `session_end` (kWh + Rp).

### 7.2 Standby cut-off
```
ACTIVE --(P < thr_w)--> STANDBY_PENDING (timer dur_min) --> CUT
   ^                                                        |
   +------------ (P >= thr_w, timer reset) <----------------+
```
- Mode `monitor`: `CUT` **tidak** memutus relay, hanya mencatat event `would_cut`.
- Pakai **semua sampel** di bawah ambang selama jendela (bukan rata-rata); abaikan saat relay OFF dan `sensor_ok=false`; beri masa tenggang setelah relay ON.
- **Perintah manual mengalahkan otomatis.**
- Setelah relay putus tidak ada arus → penyalaan ulang **hanya lewat tombol/dashboard**.

### 7.3 Overcurrent
Trip bertunda (arus > `trip_a` selama `trip_ms`) → **latch** + buzzer + LED merah + event `/alarm`; reset lewat tombol/dashboard. **Fuse 10 A tetap proteksi primer.**

---

## 8. Kontrak MQTT (broker kampus)

Dasar topik: `hems/zidane-doni/plug01` (nama field lama **dipertahankan** agar flow tetap cocok).

| Topik | Arah | Isi |
|---|---|---|
| `/telemetry` | ESP32 → broker | `voltage, current, power, energy_kwh, pf, freq, relay, alarm, sensor_ok, cost_rp, uptime_s` tiap 5 s |
| `/telemetry` (v3) | ESP32 → broker | tambahan `ts, mode, state, session_kwh, session_rp` |
| `/status` | ESP32 → broker (retained) | `ON` / `OFF` |
| `/lwt` | ESP32 → broker (retained) | `online` / `offline` |
| `/alarm` | ESP32 → broker | `{"type":"OVERCURRENT","current":..,"limit":..}` |
| `/cmd` | Dashboard → ESP32 | `ON` / `OFF` / `RESET` |
| `/config` | Dashboard → ESP32 (retained) | JSON parameter §6 |
| `/event` | ESP32 → broker | `{"ts","type","detail"}` — `standby_pending, would_cut, cut, manual_on, overcurrent_trip, session_start, session_end` |
| `/device` | Node-RED → ESP32 | `{"label":"charger_hp","conf":0.91,"ts":..}` |

⚠️ **Keamanan:** broker publik tanpa auth = siapa pun yang tahu topik bisa mengirim `OFF/ON/RESET`. **Wajib** pindah ke broker kampus berautentikasi sebelum alat dihubungkan ke beban 220 V.

---

## 9. Backend: Node-RED kampus + MySQL kampus

### 9.1 Akun (O2 terbuka)

| Layanan | Pola | Sumber |
|---|---|---|
| Node-RED | `nr1..nr20.smartproject.my.id`, user `admin` | Google Sheet "TUBES IOT" |
| MySQL | user `kelompok01..kelompok20` | Sheet yang sama |

**Aturan:** pilih baris berstatus **"Belum diambil"**, **ganti password** setelah klaim, **jangan menaruh password di repo/plan**. Sheet itu memuat password plaintext seluruh kelompok.

### 9.2 Skema MySQL (menggantikan Supabase/PostgreSQL v4.1 §10)

```sql
CREATE TABLE energy_log (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  ts DATETIME(3) NOT NULL,
  device_id VARCHAR(32) NOT NULL,
  v FLOAT, i FLOAT, p FLOAT, pf FLOAT, freq FLOAT,
  kwh FLOAT, relay TINYINT(1), state VARCHAR(16),
  session_id BIGINT,
  label_true VARCHAR(24),
  label_pred VARCHAR(24),
  INDEX idx_dev_ts (device_id, ts DESC)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE sessions (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  device_id VARCHAR(32) NOT NULL,
  start_ts DATETIME(3), end_ts DATETIME(3),
  kwh FLOAT, tarif FLOAT, cost_rp FLOAT,
  label_true VARCHAR(24), label_pred VARCHAR(24), conf FLOAT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE events (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  ts DATETIME(3) NOT NULL,
  device_id VARCHAR(32) NOT NULL,
  type VARCHAR(32) NOT NULL,
  detail JSON
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
```

Konversi: `timestamptz → DATETIME(3)` (simpan UTC), `real → FLOAT`, `jsonb → JSON`, `bigserial → BIGINT AUTO_INCREMENT`, `text → VARCHAR(n)`.

### 9.3 Dashboard Node-RED

- Palette: `node-red-dashboard`, node `mysql`, MQTT (broker kampus).
- **Realtime:** gauge V/I, chart daya, indikator relay, perangkat terdeteksi, Rp sesi, Rp hari ini.
- **Riwayat:** kWh & Rp per **hari/minggu/bulan/tahun** lewat SQL. Data nyata hanya ±1 minggu → bulan/tahun **proyeksi/simulasi berlabel jelas**.
- **Kontrol:** ON/OFF/RESET + input `tarif, mode, thr_w, dur_min, trip_a, trip_ms`.
- **Selama logging:** dropdown **"perangkat aktif"** sebagai `label_true` (ground truth).
- Dipantau Pak Simon → pastikan akses **read-only**.

---

## 10. Pilar C — LSTM pengenalan perangkat

| Aspek | Rencana |
|---|---|
| Label | `charger_laptop`, `charger_hp`, `kipas`, `lampu`, `tidak_ada/standby` |
| Fitur | `P, I, V, PF`, `S = V·I`, `Q ≈ √(S²−P²)`, plus perubahan daya (tanpa harmonisa) |
| Jendela | beberapa menit pertama sesi, resolusi ±5 s |
| Baseline jujur | aturan ambang sederhana & Random Forest; **bila LSTM tidak lebih baik, itu temuan sah** |
| Metrik | akurasi, **macro-F1**, confusion matrix |
| Anti-bocor | split **per sesi/blok waktu**, jangan mengacak jendela dari sesi yang sama |
| Inferensi | skrip Python subscribe MQTT → publish `/device`; ESP32 hanya menampilkan |
| ⚠️ Blocker | Python 3.13 tanpa numpy/tf/torch → **siapkan venv 3.11/3.12** atau PyTorch |

**Risiko utama:** charger HP mendekati penuh vs lampu 5 W (daya mirip) → pembeda `PF` dan pola waktu. Jangan menjanjikan akurasi sebelum melihat data.

---

## 11. Proteus

Detail teknis: **`docs/proteus-schematic-brief.md`**. Ringkasnya:

| Bisa | Tidak bisa |
|---|---|
| Skematik + simulasi analog (relay, fuse, lampu, meter AC) | Firmware ESP32 mode Arduino (hanya ESP32-S3 MicroPython) |
| Layout PCB di ARES (setelah cek batas versi Demo) | WiFi/MQTT, akurasi & isolasi PZEM |
| Visualisasi 3D | Validasi klaim pengukuran |

**Status versi:** yang terinstall **Demonstration 8.17 SP5** → cek `File > Save As` sebelum mulai menggambar.

---

## 12. Tool stack (D10 — DIPUTUSKAN 29 Nov, revisi)

Kebutuhan pengikat: **simulasi AC nyata + semua alat bisa online/lintas perangkat + tim bisa lanjut**. Detail riset: **`docs/tools-decision.md`**.

| Tahap | Alat final | Kenapa |
|---|---|---|
| Firmware | Arduino IDE + `arduino-cli` + **repo GitHub** | sudah terpasang; tim bisa lanjut dari mana saja |
| Simulasi logika | **Wokwi** | ESP32 nyata (bukan AC) |
| Simulasi AC analog | **CircuitLab** (utama) — Proteus Demo hanya cek silang | browser SPICE, transient + AC, bisa dibagi via URL |
| Skematik + PCB | **EasyEDA → JLCPCB** | cloud, kolaborasi tim, sudah login |
| Casing 3D | **Onshape (Education)** | CAD parametrik nyata, real-time collab, PDM |
| LSTM | **Google Colab** | GPU gratis, notebook bisa dibagi |

**Proteus Professional: tidak dibeli.** Desktop-only + lisensi mahal, bertentangan dengan kebutuhan tim/cloud.

**Simulasi AC dilakukan di 3 sirkuit terpisah** (C1 driver relay, C2 fuse+MOV, C3 beban AC + kontak relay) — lihat `tools-decision.md §4`. Tidak ada simulator yang bisa memvalidasi akurasi PZEM atau keamanan isolasi; itu wajib diukur fisik.

Aturan minimum zona AC PCB (usulan, verifikasi dengan dosen): jarak 220 V ke jalur logika **≥ 5 mm**, slot isolasi di bawah relay, lebar jalur fase/netral **≥ 2 mm** untuk 10 A, fuse terpisah dari jalur logika.

---

## 13. Keselamatan AC

**Gerbang wajib: `docs/checklist-safety-ac.md`.** Tidak ada uji 220 V sebelum seluruh checklist bagian A tercentang dan pendamping kompeten menyetujui foto wiring.

---

## 14. Jadwal & milestone

| Tanggal | Fokus | Keluaran |
|---|---|---|
| **Sab 29 Nov (malam ini)** | Sinkronisasi dokumen: plan.md, brief Proteus, BOM, checklist, render 3D | Folder kerja siap |
| **Sen 30 Nov** | Klaim akun Node-RED + MySQL (baris "Belum diambil"); uji akses dari WiFi kos; pesan PZEM + stopkontak; cek Proteus `Save As` | Akun aktif, pesanan jalan |
| **Sel 1 Des** | Skematik Proteus 1 halaman (blok B & C), rakit sisi tegangan rendah di breadboard (tanpa 220 V) | Skematik v1 + rangkaian LV hidup |
| **Rab 2 Des** | **PPT presentasi** + koreksi klaim §16; keputusan O1 (casing) | Slide final |
| **3–4 Des** | Firmware v3 di Wokwi (sesi, standby, trip bertunda, `/config`, `ts`) | Sketch v3 lulus skenario |
| **5–8 Des** | Firmware di ESP32 asli (LV saja); skema MySQL final; flow Node-RED kerangka | Flow `.json` + tabel dibuat |
| **9–11 Des** | Uji PZEM dengan pendamping (catu 5 V dulu, lalu AC beban kecil); ukur stopkontak & finalisasi casing | Foto wiring disetujui |
| **12–14 Des** | **Bekukan skematik**; pesan PCB (bila O1 & O3 selesai); **mulai Tahap Pantau** dengan Rencana B | Logging hari ke-1 |
| **15–21 Des** | Logging ≥ 7 hari; rakit PCB bila datang; pipeline LSTM dengan data simulasi | Dataset mentah |
| **22–28 Des** | Tahap Auto Cut-Off (`mode=auto`); kumpulkan event `cut` | Bukti penghematan |
| **29–31 Des** | Latih & evaluasi LSTM; laporan akhir | Notebook + laporan |

**Aturan jadwal:** Tahap Pantau **tidak boleh** digeser; PCB & casing tidak boleh menahan logging (D7).

---

## 15. Risiko & mitigasi

| Risiko | Mitigasi |
|---|---|
| **Proteus Demo tidak bisa menyimpan / membatasi PCB** | Uji `Save As` hari ini; bila gagal → gambar di EasyEDA, Proteus hanya simulasi |
| Keselamatan mains tanpa pengawasan | `docs/checklist-safety-ac.md`; fuse; kotak tertutup; pendamping |
| Akun kampus terlambat / tidak terjangkau dari WiFi kos | Kembangkan di HiveMQ publik + Node-RED lokal sementara; pindah sebelum 220 V |
| Data bolong / terlalu sedikit | Mulai 12 Des; buffer LittleFS; CSV cadangan; server kampus, bukan PC kos |
| Pengenalan perangkat tidak akurat (charger penuh vs lampu 5 W) | Fitur PF/Q, evaluasi per sesi, baseline RF; laporkan apa adanya |
| Trip palsu standby | Ambang dari data Tahap Pantau; jendela semua-sampel; mode monitor dulu |
| Python/TF tidak terpasang | venv 3.11/3.12 atau PyTorch; siapkan sebelum 15 Des |
| Daya kecil tak terukur akurat | Validasi dengan watt meter; jangan klaim di bawah batas sensor |
| Waktu terbatas (TA prioritas) | Weekend untuk pekerjaan berat; 1 jam/hari untuk tugas kecil |

---

## 16. Klaim & asumsi yang harus dikoreksi

| # | Klaim | Koreksi |
|---|---|---|
| 1 | "Proteus Professional 8.17" | Yang terinstall **Demonstration 8.17 SP5** |
| 2 | OLED 0,96" (v4.1) | **1,3"** (SH1106/SSD1306 — cek) |
| 3 | "Node-RED sudah ada di laptop" | Tidak ada; **pakai akun kampus** |
| 4 | Database Supabase | **MySQL kampus** |
| 5 | Broker `broker.hivemq.com` publik | Hanya pengembangan; **broker kampus** untuk alat asli |
| 6 | Casing 78 × 60 × 40 mm | Model 3D saat ini **233 × 108 × 49,6 mm** → pilih satu (O1) |
| 7 | Slide: "<0,5 W" dan ">95% penghematan" sebagai fakta | Ubah jadi **target**, atau ukur dengan alat pembanding |
| 8 | Slide "Kesimpulan" menyatakan hasil belum teruji | Ubah jadi target/indikator keberhasilan |
| 9 | Anggaran tidak konsisten (Rp 200 rb / 250–390 rb / ±300 rb) | **Satu angka** dari BOM yang benar-benar dibeli |
| 10 | 87,6 kWh ≈ Rp 150 rb menyiratkan tarif ±Rp 1.710/kWh | Cantumkan asumsi tarif; kode memakai Rp 1.444,70 |
| 11 | "Overcurrent < 50 ms" (v3) | Diganti **trip bertunda** |
| 12 | Konsumsi internal 1,0–1,5 W (belum diukur) | Ukur dan laporkan |
| 13 | Slide menaruh logika di Node-RED | Node-RED mengatur parameter; **ESP32 mengeksekusi** |

---

## 17. TODO

### Malam ini (29 Nov)
- [x] Backup master plan v4.1 → `docs/master-plan-v4.1.md`
- [x] Susun `plan.md`, `docs/proteus-schematic-brief.md`, `docs/bom.md`, `docs/checklist-safety-ac.md`
- [x] Render 6 view model 3D → `render/*.png`
- [x] Halaman audit → `review/REVIEW-HEMS.html`
- [x] BOM siap-kirim → `BOM-Komponen-HEMS.pdf` (5 halaman) + sumber `docs/bom-komponen.html`
- [x] Keputusan alat D10 → `docs/tools-decision.md`
- [x] Gambaran besar desain → `docs/design-overview.md`
- [x] Formulir ukur M1–M7 → `docs/casing-measure.md`
- [x] Paket simulasi AC C1–C3 → `docs/circuitlab-3-sirkuit.md`
- [x] Panduan skematik EasyEDA → `docs/easyeda-schematic-guide.md` + `docs/links.md`
- [ ] Cek `File > Save As` di Proteus Demo (5 menit)
- [ ] Cari link **asli** library PZEM untuk Proteus (GitHub umum tidak ada)

### Besok / Senin 30 Nov
- [ ] Klaim **satu** akun Node-RED + **satu** database MySQL (baris "Belum diambil"), lalu **ganti password**
- [ ] Uji: buka `nrXX.smartproject.my.id` dari **WiFi kos**
- [ ] Pesan **PZEM-004T v3.0 (10 A)** dan **stopkontak** (untuk diukur)
- [ ] Cek fisik ESP32: WROOM-32, 30-pin, jarak header, jenis USB
- [ ] Tulis hasil ukur stopkontak → `docs/casing-measure.md`

### Minggu ini (sampai 2 Des)
- [ ] Skematik Proteus 1 halaman + skenario simulasi
- [ ] Rakit sisi tegangan rendah di breadboard
- [ ] PPT Rabu + koreksi klaim §16

---

## 18. Riwayat versi

| Versi | Tanggal | Perubahan |
|---|---|---|
| 1.0 | 29 Nov 2026 | Dibuat dari master plan v4.1 + keputusan diskusi 29 Nov + verifikasi laptop (Proteus Demo, Node-RED/MySQL kampus, OLED 1,3", ESP32 30-pin, model 3D) |

*Acuan narasi lengkap tetap `docs/master-plan-v4.1.md`. Dokumen ini yang dipakai untuk eksekusi.*
