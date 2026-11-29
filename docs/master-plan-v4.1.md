> **📌 SALINAN LOKAL — disimpan 29 Nov 2026 21:5x dari cache Chrome**
> Asal: tab Claude "Validasi rencana node-red dan MySQL" (akun Surya). Dokumen asli tetap v4.1 (28 Nov 2026).
> **Jangan edit berkas ini.** Semua perubahan/verifikasi 29 Nov masuk ke `plan.md` dan `docs/proteus-schematic-brief.md`.
> Patch yang sudah diterapkan di `plan.md`: OLED 0,96" → **1,3"** · ESP32 **DevKit 30-pin WROOM-32** · Supabase → **MySQL kampus** · Node-RED **kampus** · Proteus = **versi Demonstration 8.17 SP5** (bukan Professional).

---


# MASTER PROJECT PLAN & CONTEXT GUIDE FOR CLAUDE (AI ASSISTANT) — V4.1
## Smart Plug IoT HEMS Anak Kos: Sadar Biaya (kWh → Rp), Standby Cut-Off, dan Pengenalan Perangkat dengan LSTM
### Mata kuliah: Internet of Things & Sistem Tertanam (Embedded)

> **Dokumen acuan utama untuk Claude** (akun/sesi mana pun, termasuk project Claude inti). Baca seluruhnya sebelum membantu.
> **Versi**: v4.1, 28 Nov 2026. Menggantikan v3 dan v4.
> **Pemilik rancangan**: Zidane Surya Nugraha (NIM 607022400036). **Anggota**: Doni Rizky Alberto Purba (NIM 607022400081), kelas D3TK-48-GAB 01.
> **Peran Claude**: asisten pembimbing lapangan AI (teknis, akademis, keselamatan kelistrikan, kejujuran klaim).
> **Folder pengetahuan**: https://drive.google.com/drive/folders/1JuvqQiZfkIFOj9LIeaBsn2PhgCQBnkO- ("IoT Embedded"; ringkasan di Bagian 13).
> **Proyek Wokwi**: https://wokwi.com/projects/481563602008978433

---

## 0. Ringkasan Perubahan

| Versi | Perubahan utama |
|---|---|
| v3 → v4 | Cakupan dikunci (fitur inti + standby cut-off + LSTM; **auto-eject keluar**). Rencana B untuk logging. Tahap Pantau dan Tahap Auto Cut-Off. Overcurrent "<50 ms" diganti trip bertunda. |
| v4 → **v4.1** | (1) **LSTM = pengenalan perangkat**, bukan peramalan daya. (2) **Pilar sadar biaya** ditegaskan: OLED menampilkan daya, perangkat terhubung, dan **Rp sejak dicolok**; dashboard menampilkan hari/minggu/bulan/tahun. (3) **Empat perangkat uji**: charger laptop, charger HP, kipas, lampu belajar 5 W. (4) **Tarif jadi parameter** (default Rp 1.444,70/kWh), bukan terkode di firmware. (5) Konsep **sesi** (colok → lepas). (6) MQTT dan Node-RED disediakan kampus (detail akses belum dicek). (7) Doni disisihkan dulu, fokus Zidane. |

---

## 1. Visi, Skop, Peran Claude

### 1.1 Tujuan
Smart plug pass-through berbasis ESP32 untuk anak kos yang membuat pemakai **tahu berapa rupiah yang dikeluarkan tiap perangkat**, **menghentikan beban standby secara otomatis**, dan **mengenali perangkat yang sedang tercolok** dari pola dayanya.

### 1.2 Tiga pilar + lapisan keselamatan

| Pilar | Pertanyaan yang dijawab | Teknologi |
|---|---|---|
| **A. Sadar biaya** | "Perangkat ini sudah menghabiskan berapa rupiah?" | PZEM → kWh → Rp, OLED, dashboard |
| **B. Hemat otomatis** | "Berapa yang terbuang saat standby, dan bisa dihentikan?" | Standby cut-off, relay |
| **C. Mengenali perangkat** | "Perangkat apa yang sedang dicolok?" | LSTM (klasifikasi) di PC/laptop/server |
| Lapisan keselamatan | "Bagaimana bila arus berlebih?" | Trip overcurrent bertunda + sekering 10 A |

Relay saja sudah cukup untuk memutus arus; **nilai proyek ada pada data yang diubah menjadi keputusan anak kos** (biaya per perangkat, pola, penghematan terukur).

### 1.3 Cakupan terkunci
**Masuk:** pengukuran PZEM-004T v3 → ESP32 → MQTT → Node-RED → Supabase; relay (tombol + dashboard); kWh → Rp; sesi per perangkat; standby cut-off (pantau lalu auto); trip overcurrent; notifikasi (buzzer, LED, panel alarm); logging ±1 minggu dengan empat perangkat; pelatihan dan evaluasi LSTM pengenalan perangkat.
**Keluar (pengembangan lanjut):** auto-eject steker; LSTM di ESP32; peramalan daya; multi-plug skala besar.

### 1.4 Catatan bisnis yang jujur
Standby 10 W terus-menerus = 87,6 kWh/tahun ≈ **Rp 127 ribu/tahun** dengan tarif Rp 1.444,70 (slide menulis ±Rp 150 ribu; itu menyiratkan tarif ±Rp 1.710/kWh, jadi asumsi tarif harus dicantumkan). Charger menganggur biasanya di bawah 1 W (perkiraan; ukur dari data), sekitar **Rp 13 ribu/tahun per watt**. Klaim "balik modal dalam hitungan bulan" hanya masuk akal untuk beban standby besar (dispenser, rice cooker mode hangat). **Nilai terkuat proyek adalah kesadaran biaya per perangkat.** Referensi: Al-Hassan et al. (2018) mengutip bahwa umpan balik informasi pemakaian dapat menurunkan konsumsi hingga sekitar 20%.

### 1.5 Peran Claude
1. Menghubungkan solusi teknis dengan materi IoT (Topik 1–8) dan Sistem Tertanam (RTOS, multicore, interupsi, dll).
2. Memberi kode C++/FreeRTOS, flow Node-RED, SQL, dan Python (LSTM) yang modular dan bersih.
3. Menjaga keselamatan kelistrikan dan kejujuran klaim ilmiah.
4. **Tidak membuat berkas tanpa diminta**; perencanaan dilakukan lewat diskusi dulu.

---

## 2. Identitas & Status Akademis

| Item | Isi |
|---|---|
| **Judul yang berlaku** (dikonfirmasi Zidane) | "Rancang Bangun Smart Plug IoT Berbasis ESP32 dan Node-RED: Manajemen Energi & Proteksi Standby Power Perangkat Anak Kos" |
| Form Pengajuan Judul (2 Okt 2026) | **Draf awal, tidak berlaku** (memuat LSTM dan Auto-Eject). Arsip di folder "Approval Dospem". |
| Mata kuliah | **IoT & Sistem Tertanam (Embedded) saja** |
| LSTM | Inisiatif/rancangan Zidane, nilai tambah untuk belajar mengenali pola; bukan syarat judul |
| Dosen (dari form) | Pembimbing 1: Devie Ryana Suchendra, S.T., M.T.; Pembimbing 2: Gita Indah Hapsari, S.T., M.T.; Dosen mata kuliah: Giva Andriana Mutiara, S.T., M.T., Ph.D |
| Pemantauan | **Pak Simon memantau real-time** lewat layanan yang disediakan kampus |
| Tenggat | **Akhir Desember**, alat sudah jadi; **tanggal persis belum tercatat** (Zidane isi) |

---

## 3. Pemetaan Kurikulum

### 3.1 Internet of Things

| Topik | Implementasi | Luaran |
|---|---|---|
| Pengenalan IoT | Arsitektur 4-layer | Laporan + diagram |
| T1 Server MQTT | Mosquitto/broker (disediakan kampus; HiveMQ untuk pengembangan) | Broker aktif |
| T2 Node-RED | Middleware/orkestrator | Runtime aktif |
| T3 Switch, Function, Dashboard | Routing, JSON, UI, **hitung Rp** | Flow `.json` |
| T4 Node-RED untuk IoT | MQTT in/out, alarm, kirim `/config`, panggil klasifikasi perangkat | Pipeline |
| Assessment 1 | PZEM → ESP32 → MQTT → Dashboard | Milestone 1 |
| T5 Protokol IoT | MQTT, UART, HTTP REST (Supabase) | Stack multi-protokol |
| T6 Database IoT | Supabase PostgreSQL, time-series + sesi | Tabel + query |
| T7 Visualisasi | Gauge, chart daya, Rp sesi/hari/minggu/bulan/tahun, biaya per perangkat | Dashboard |
| T8 Notifikasi | Buzzer, LED alarm, panel alert | Notifikasi |
| Ekstensi | LSTM pengenalan perangkat | Notebook Python + evaluasi |

### 3.2 Sistem Tertanam

| Topik | Implementasi | Kode |
|---|---|---|
| Konsep perancangan | Co-design HW/SW; konsumsi internal diukur | Proteksi, hemat daya |
| Arsitektur ESP32 | Dual-core LX6, UART2, I2C, NVS | BSP/driver |
| FreeRTOS | Scheduler, tick 1000 Hz | Task |
| Manajemen task | 5 task dipin ke core | `xTaskCreatePinnedToCore()` |
| Manajemen memori | NVS (config, tarif, kWh); LittleFS (buffer offline) | `Preferences.h`, LittleFS |
| Komunikasi antar task | Queue sensing → network | `xQueue*` |
| Sumber daya bersama | Mutex I2C dan data | `xSemaphoreCreateMutex()` |
| Interupsi | Tombol (falling edge) | `attachInterrupt()`, `IRAM_ATTR` |
| Multicore | Core 0 jaringan; Core 1 sensing/logika/UI | Pinned core |
| Logika real-time | Mesin status standby, deteksi sesi, trip bertunda | `TaskSensing` |

---

## 4. Tim dan Kendala Kerja

- **Fokus saat ini: Zidane.** Doni masih anggota tetapi berposisi di **bagian lapangan** dan **sulit dihubungi**; soal Doni **disisihkan dulu**. Jadwal disusun agar Zidane bisa jalan sendiri.
- **Waktu:** 2 hari akhir pekan penuh; hari kerja ±1 jam/hari (prioritas ke Tugas Akhir). Akhir pekan untuk pekerjaan berat (firmware, uji hardware, layout PCB); 1 jam harian untuk tugas kecil.
- **Dua perangkat kerja:** **PC kos** (desain PCB, pengembangan; **tidak menyala terus**) dan **laptop kelas** (**Node-RED sudah ada**). Semua berkas disimpan di Drive.
- **Hardware saat ini:** baru **ESP32**. Casing dan PCB **belum didesain**.
- **Keselamatan sisi AC (220 V):** uji dan perakitan wajib didampingi orang yang kompeten (siapa orangnya **belum ditentukan**). Desain PCB sebaiknya diperiksa orang kompeten sebelum dicetak.
- **Server:** karena PC kos tidak bisa menyala terus, logging 1 minggu dan dashboard real-time memakai **MQTT dan Node-RED yang disediakan kampus** (konfirmasi ada; alamat, akun, dan keterjangkauan dari WiFi kos **belum dicek di grup**). ESP32 tersambung ke **WiFi kos**.

---

## 5. Spesifikasi Hardware

### 5.1 Casing (dari v3, **perlu diverifikasi**)
78 × 60 × 40 mm, ABS V0 matte white, sudut R4. Panel depan: OLED 0,96", 3 LED (PWR hijau, WIFI biru, ALARM merah), soket AC betina EU Type F. Kanan: push button dan kisi buzzer. Kiri: fuse holder 10 A. Belakang: steker jantan EU Type F. ⚠ Sketsa panel depan di Drive tampak memuat angka dimensi yang berbeda; cocokkan dengan gambar aslinya.

### 5.2 Komponen
ESP32 DevKit, PZEM-004T v3.0 (+CT), relay 1 channel 5 V, OLED SSD1306 0,96", buzzer aktif, 3 LED, push button; catu **Hi-Link HLK-PM01**, varistor (MOV), fuse holder (menurut layout PCB). **Saran PCB:** ESP32 DevKit dan modul PZEM di soket header, bukan chip ESP32 disolder langsung.
Relay 1 channel cukup (satu steker). Periksa rating relay (biasanya 10 A 250 VAC) di atas beban; pastikan pemasangan fase/netral di sisi 220 V benar.

### 5.3 Pinout GPIO

| Komponen | GPIO | Catatan |
|---|---|---|
| PZEM-004T v3 (UART2) | RX2=16, TX2=17 | Task Sensing |
| OLED (I2C) | SDA=21, SCL=22 | Task UI, mutex |
| Relay | 26 | Aktif-high (makro) |
| Buzzer aktif | 25 | Task Alarm |
| LED WIFI (biru) | 18 | Status MQTT |
| LED ALARM (merah) | 19 | Trip |
| Push button | 4 | Interrupt falling |
| Potensiometer (dummy) | 34 | Hanya mode simulasi |
| LED PWR (hijau) | 3,3 V langsung | Indikator |

### 5.4 Rencana A dan B
- **Rencana A:** PCB 2-layer + casing ABS (target; PCB idealnya dipesan **12–14 Des**).
- **Rencana B (logging):** perfboard/modul jadi, tanpa menunggu PCB.
- ⛔ **Aturan keselamatan:** jalur 220 V **tidak boleh melewati breadboard**. Sisi mains wajib: terminal block/solder rapi, **sekering 10 A**, di dalam kotak tertutup, tanpa konduktor terbuka, dan diperiksa orang yang paham sebelum dibiarkan menyala tanpa pengawasan. Beban yang dibiarkan saat Zidane di kampus hanya yang berdaya rendah.

---

## 6. Firmware (FreeRTOS Dual-Core)

### 6.1 Status v2 (Wokwi) dan target v3

| Task | Core | Prio | Fungsi (v2) | Tambahan v3 |
|---|---|---|---|---|
| `TaskNetwork` | 0 | 2 | WiFi, MQTT, publikasi, terima `cmd`, simpan kWh/60 s | `/config`, `/device`, NTP, LWT, buffer offline |
| `TaskSensing` | 1 | 4 | PZEM tiap 250 ms, kWh, overcurrent, queue | **Sesi**, standby cut-off, trip bertunda, `ts` |
| `TaskUI` | 1 | 1 | OLED (mutex) | Layout baru (Bagian 8) |
| `TaskAlarm` | 1 | 3 | LED merah + buzzer | + bunyi saat cut-off |
| `TaskButton` | 1 | 3 | Debounce dari ISR; reset alarm / toggle relay | — |

Lainnya: queue `qSensor`; mutex data dan I2C; ISR `IRAM_ATTR`; relay aktif-high; **PZEM tidak dapat dibaca lebih cepat dari ±250 ms** (karena itu klaim "<50 ms" v3 tidak berlaku).

### 6.2 Konfigurasi di NVS (diatur dari dashboard via `/config`)
`tarif` (Rp/kWh, default **1444,70**), `mode` (`monitor`/`auto`), `thr_w`, `dur_min`, `trip_a` (default 10 A), `trip_ms` (penundaan), `sess_on_w`, `sess_end_s`. Struct konfigurasi dilindungi mutex. Berlaku **tanpa WiFi** setelah pernah diterima.

### 6.3 Buffer offline
Rekaman ringkas ditulis ke LittleFS saat MQTT putus lalu dikirim ulang. Kapasitas partisi terbatas, jadi **hitung kapasitas** dan catat gap bila penuh. Cadangan CSV di sisi Node-RED/server.

### 6.4 Aturan kode
`vTaskDelay()`/`vTaskDelayUntil()`, bukan `delay()`; ISR hanya memberi semaphore; pantau stack (`uxTaskGetStackHighWaterMark`); jangan sentuh WiFi dari Core 1.

---

## 7. Standby Cut-Off, Overcurrent, dan Sesi

### 7.1 Sesi (colok → lepas)
- **Mulai sesi:** relay ON dan daya naik melewati `sess_on_w` setelah sebelumnya mendekati nol.
- **Akhir sesi:** daya di bawah batas deteksi selama `sess_end_s`, atau relay dimatikan.
- Selama sesi, ESP32 **mengintegrasikan daya** (P × Δt) menjadi `session_kwh`, lalu `session_rp = session_kwh × tarif`. Alasan memakai integrasi sendiri: counter energi PZEM sepengetahuanku beresolusi 1 Wh (**verifikasi datasheet**), terlalu kasar untuk beban 5 W atau standby.
- Event `session_start` dan `session_end` dipublikasikan (dengan kWh dan Rp), dicatat di tabel `sessions`.

### 7.2 Standby cut-off
**Aturan:** `P < thr_w` terus-menerus selama `dur_min` → relay putus.
**Mesin status:** `ACTIVE` → (P < thr_w) → `STANDBY_PENDING` (timer) → (timer habis) → `CUT`. Jika P ≥ thr_w di tengah, kembali ke `ACTIVE` dan timer direset. Pada **mode pantau**, `CUT` tidak memutus relay; hanya mencatat event virtual `would_cut`.
**Prinsip:** pakai **semua sampel di bawah ambang selama jendela** (bukan rata-rata); abaikan keadaan relay OFF dan data `sensor_ok=false`; beri masa tenggang setelah relay dinyalakan; **perintah manual mengalahkan otomatis** (pola serupa Tsai et al. 2016).
**Celah desain:** setelah relay putus tidak ada arus, sehingga pemakaian ulang tidak terdeteksi; **penyalaan ulang hanya lewat tombol atau dashboard**.
**Risiko trip palsu:** ambang dan durasi harus berasal dari data Tahap Pantau. Ambang per profil perangkat (hasil pengenalan) lebih tepat daripada satu angka umum.
**Relevansi per perangkat:** hanya dua charger yang punya standby bermakna; kipas dan lampu praktis tidak. Daya standby charger mendekati batas resolusi PZEM (sepengetahuanku ±0,1 W, mulai ukur ±0,4 W; **verifikasi**), jadi **jangan mengklaim "<0,5 W"**.

### 7.3 Overcurrent
Trip **bertunda** (arus > `trip_a` selama `trip_ms`), latch, buzzer + LED merah + event `/alarm`; reset lewat tombol/dashboard. **Sekering 10 A tetap proteksi primer**; firmware proteksi sekunder.

### 7.4 Pengujian di Wokwi
Geser slider/potensiometer arus ke nilai sangat kecil, tunggu timer, relay harus putus (mode auto) atau hanya mencatat `would_cut` (mode pantau). Uji juga sesi (naik dari nol → mulai; nol lama → selesai) dan trip bertunda.

---

## 8. Tampilan Biaya: OLED dan Dashboard

### 8.1 OLED (128×64), **kondisi saat ini saja**
Isi (usulan tata letak):
1. Nama **perangkat terhubung** (dari `/device`; "Mengenali..." atau "-" bila belum/ tidak ada) + status WiFi/MQTT.
2. **Daya (W)** saat ini.
3. Tegangan dan arus.
4. **Rp sejak dicolok** (`session_rp`) dan kWh sesi.
5. Status: relay ON/OFF, mode (monitor/auto), hitung mundur standby, atau alarm.
Tarif di OLED berasal dari `/config` (NVS), jadi bila tarif diubah di dashboard, OLED ikut.

### 8.2 Dashboard (Node-RED)
- **Realtime:** gauge V dan I, chart daya, indikator relay, **perangkat terdeteksi**, Rp sesi, Rp hari ini.
- **Riwayat:** grafik biaya dan kWh per **hari, minggu, bulan, tahun** (query SQL). Data nyata hanya ±1 minggu, jadi **bulan/tahun berupa proyeksi** atau data simulasi **yang diberi label jelas**.
- **Biaya per perangkat** dan peringkat paling boros.
- **Kontrol:** tombol ON/OFF/RESET; input `tarif`, `mode`, `thr_w`, `dur_min`, `trip_a`, `trip_ms`.
- **Notifikasi:** panel alarm dan riwayat event (trip, cut-off, sesi).
- **Selama logging:** dropdown **"perangkat aktif"** sebagai label kebenaran (ground truth).
- Dipantau Pak Simon (akses read-only perlu dipastikan).

> Tafsiran: "hanya hari itu" berlaku untuk **OLED**; dashboard tetap punya empat skala waktu. Jika maksud Zidane berbeda, ubah bagian ini.

---

## 9. Kontrak MQTT

Broker pengembangan: `broker.hivemq.com:1883` (publik, **tanpa autentikasi**). Dasar topik: `hems/zidane-doni/plug01`. **Nama field lama tidak diubah** agar flow cocok.

| Topik | Arah | Isi | Status |
|---|---|---|---|
| `/telemetry` | ESP32 → broker | JSON: `voltage, current, power, energy_kwh, pf, freq, relay ("ON"/"OFF"), alarm, sensor_ok, cost_rp, uptime_s` tiap 5 s | v2 |
| `/status` | ESP32 → broker (retained) | teks `ON`/`OFF` | v2 |
| `/alarm` | ESP32 → broker | `{"type":"OVERCURRENT","current":..,"limit":..}` | v2 |
| `/cmd` | Dashboard → ESP32 | teks `ON`/`OFF`/`RESET` | v2 |
| `/telemetry` (tambahan) | ESP32 → broker | + `ts` (epoch NTP), `mode`, `state`, `session_kwh`, `session_rp` | v3 |
| `/config` | Dashboard → ESP32 (retained) | JSON parameter (Bagian 6.2) | v3 |
| `/event` | ESP32 → broker | `{"ts","type","detail"}`; type: `standby_pending`, `would_cut`, `cut`, `manual_on`, `overcurrent_trip`, `session_start`, `session_end` | v3 |
| `/device` | Server/Node-RED → ESP32 | `{"label":"charger_hp","conf":0.91,"ts":..}`; ESP32 menampilkan bila `conf` memadai dan pesan masih baru | v3 |
| `/lwt` | ESP32 → broker (retained) | `online`/`offline` (terpisah dari `/status`) | v3 |

⚠ **Keamanan:** pada broker publik, siapa pun yang tahu topik dapat mengirim `OFF/ON/RESET`. **Wajib** pindah ke broker berautentikasi (kampus) sebelum alat asli dihubungkan ke beban 220 V.

---

## 10. Database Supabase (T6)

Append-only, indeks `(device_id, ts)`. Selama logging, simpan **data mentah ±5 detik** (diperlukan untuk pengenalan perangkat); ringkasan hari/minggu/bulan/tahun lewat query atau view.

```sql
create table energy_log (
  id bigserial primary key,
  ts timestamptz not null,
  device_id text not null,
  v real, i real, p real, pf real, freq real,
  kwh real, relay boolean, state text,
  session_id bigint,
  label_true text,   -- dari dropdown saat logging
  label_pred text    -- hasil klasifikasi
);
create index on energy_log (device_id, ts desc);

create table sessions (
  id bigserial primary key,
  device_id text not null,
  start_ts timestamptz, end_ts timestamptz,
  kwh real, tarif real, cost_rp real,
  label_true text, label_pred text, conf real
);

create table events (
  id bigserial primary key,
  ts timestamptz not null,
  device_id text not null,
  type text not null, detail jsonb
);
```
Biaya ditampilkan memakai **tarif aktif** (`kWh × tarif`); tarif tiap sesi juga disimpan. Cek batas paket Supabase untuk volume data mentah.

---

## 11. Pengenalan Perangkat dengan LSTM (Pilar C)

### 11.1 Tujuan
Dari **pola daya setelah perangkat dicolok**, tentukan kelas: `charger_laptop`, `charger_hp`, `kipas`, `lampu`, dan `tidak_ada/standby`. Hasilnya menjadi: label otomatis di dashboard dan OLED, **biaya per perangkat**, dan (opsional) ambang standby per profil.

### 11.2 Data dan label
- **Label kebenaran:** dropdown "perangkat aktif" di dashboard; perangkat hanya diganti saat relay OFF. Node-RED menempelkan label ke baris data dan `sessions`.
- **Fitur masukan:** `P, I, V, PF` (dari PZEM) dan `Q` turunan (`S = V·I`, `Q ≈ √(S² − P²)`), plus perubahan daya. **Tidak ada harmonisa arus** (berbeda dari Lin et al. 2022 yang memakai sampling 2 kHz), sehingga kemampuan pembeda lebih terbatas.
- **Jendela:** beberapa menit pertama sesi pada resolusi ±5 s (ukuran jendela diputuskan dari data).

### 11.3 Model dan evaluasi
- **LSTM** sebagai pengklasifikasi urutan, dilatih di laptop/PC (Python), **bukan di ESP32**.
- **Pembanding jujur:** aturan ambang sederhana dan/atau Random Forest dengan fitur statistik (rata-rata, simpangan baku, tren, PF, Q). Bila LSTM tidak lebih baik, itu **temuan sah**.
- **Metrik:** akurasi, **macro-F1**, **confusion matrix**.
- **Pembagian data:** **per sesi/blok waktu**, **tanpa mengacak jendela** dari sesi yang sama ke train dan test (mencegah kebocoran). Data Tahap Auto Cut-Off yang berisi sesi aktif dapat dipakai sebagai uji tambahan bila kualitasnya baik.
- **Risiko tertukar:** charger HP mendekati penuh vs lampu 5 W (daya mirip); pembeda utama adalah **PF dan pola waktu**. **Jangan menjanjikan akurasi sebelum melihat data.** Kipas dengan beberapa kecepatan: satu kelas atau dipecah (belum diputuskan).

### 11.4 Penerapan (inferensi)
Skrip Python di laptop/server berlangganan MQTT, mengklasifikasi sesi berjalan, lalu mempublikasikan ke `/device`. ESP32 hanya menampilkan hasilnya. Bila jaringan putus, OLED menampilkan "-". Bila server kampus tidak dapat menjalankan Python, fallback: evaluasi offline + demo dari laptop.

### 11.5 Yang dikeluarkan
Peramalan daya (prediksi jam depan) **tidak dikerjakan** pada cakupan ini; dapat disebut sebagai pengembangan lanjut. Rujukan metodologi: Lin et al. (2022) untuk LSTM time-series dan identifikasi beban (random forest); catat bahwa konteksnya berbeda (NILM di level rumah, data 4 minggu).

---

## 12. Rencana Logging 1 Minggu dan Jadwal

### 12.1 Dua tahap
1. **Tahap Pantau:** `mode=monitor`, relay tidak memutus standby, semua data dan label direkam (dasar menentukan ambang dan melatih pengenalan perangkat).
2. **Tahap Auto Cut-Off:** ambang telah ditetapkan, `mode=auto`, kejadian pemutusan dicatat sebagai bukti.

### 12.2 Sketsa pembagian perangkat (draf, belum dikunci)

| Waktu | Isi |
|---|---|
| Weekday pagi (±06–08) dan malam (±18–23) | Ganti perangkat 1–2 kali dengan label dari dropdown |
| Weekday siang (di kampus) | Opsional: satu beban ringan tetap terpasang (charger tanpa HP sebagai sampel standby murni, atau lampu), hanya bila sisi AC sudah diperiksa orang yang paham |
| Weekend | Blok lebih panjang bergilir keempat perangkat, termasuk **charger HP dari ±20% sampai penuh** |

Prinsip: **pola yang berulang** (jam dan perangkat berulang beberapa kali) lebih berguna bagi model daripada satu blok panjang per perangkat; rincian bergantung pada seberapa sering Zidane di kos.

### 12.3 Jadwal

| Tanggal | Fokus |
|---|---|
| **28 Nov – 2 Des** | Dashboard Node-RED (laptop dulu); **PPT Rabu 2 Des** (kesimpulan jadi target, satu angka anggaran, roadmap, koreksi klaim Bagian 15); pesan komponen tegangan rendah; cek akses MQTT/Node-RED kampus |
| **5 – 8 Des** | Firmware v3 di Wokwi (sesi, standby, trip bertunda, config, `ts`); skema Supabase; uji ESP32 asli di breadboard (hanya sisi tegangan rendah) |
| **12 – 14 Des** | Uji PZEM dengan pendamping; bekukan skematik; pesan PCB; **mulai Tahap Pantau pada Rencana B** (12 Des = Sabtu) |
| **15 – 21 Des** | Logging berjalan; pipeline LSTM siap dengan data simulasi; rakit PCB |
| **22 – 28 Des** | Tahap Auto Cut-Off; kumpulkan kejadian pemutusan |
| **29 – 31 Des** | Latih dan evaluasi LSTM; laporan akhir |

Tahap Pantau harus berlangsung **≥ 7 hari (±12/14 → 21 Des, mencakup dua akhir pekan)** agar dataset cukup. Ambang bisa ditetapkan dari 2–3 hari pertama, tetapi mode pantau dipertahankan sampai 21 Des. **Opsi cadangan:** "mode bayangan" terus-menerus (hanya mencatat `would_cut`) dengan uji pemutusan nyata singkat. Pipeline LSTM disiapkan lebih dulu dengan data simulasi.

---

## 13. Basis Pengetahuan: Folder Drive "IoT Embedded"

**Isi:** *Progess Tubes* (slide Tubes PDF, 2 infografis, sketsa panel depan, layout PCB); *Approval Dospem* (Form Pengajuan Judul, draf awal); *Jurnal Reference* (5 jurnal).
**Slide Tubes:** arsitektur 4-layer; 4 fase standby (aktif → standby terdeteksi → verifikasi timer → auto cut-off) dengan ambang dan timer dari dashboard; konversi biaya lewat SQL; tabel time-series; BOM; kesimpulan.
**Layout PCB:** zona AC terpisah, fuse holder, MOV, HLK-PM01, PZEM, buzzer, tombol, LED; FR-4 dua sisi.

| Jurnal | Dipakai untuk |
|---|---|
| **Intelligent Standby Load Detection and Power Saving System Using IoT** (IJRASET, Apr 2026) | Pembanding terdekat (ESP32, ambang + penundaan waktu + relay). Kelemahannya: ACS712/ZMPT101B (ADC), bukan daya riil; penundaan memakai `delay`; tanpa database/pengenalan perangkat; hasil singkat. Pembeda kita: PZEM, FreeRTOS, config dinamis + NVS, Supabase, biaya per perangkat, LSTM. |
| **Lin et al., SHEMS Neurocomputing** (IEEE Access, 2022) | Metode LSTM vs MLP, windowing, walk-forward; identifikasi beban dengan random forest dari fitur listrik. |
| **Al-Hassan et al., Improved Smart Power Socket** (IEEE Access, 2018) | Validasi terhadap analyzer referensi (error < 6%); umpan balik informasi menurunkan konsumsi (±20%). Dasar memvalidasi PZEM dengan alat ukur pembanding. |
| **Tsai et al., RECoS** (IEEE Access, 2016) | Prioritas manual vs otomatis; data per periode; dispenser air hemat 36,7–43,4% (beban uji potensial). |
| **A Unified Metering System for Water and Energy Monitoring in Smart City** | Judul diketahui; **isinya belum dibaca mendalam**. |

---

## 14. Status Wokwi v2 dan Celah ke v3

Proyek "esp32-pzem-004t Copy": berkas sketch (bernama `wifi-scan.ino`), `diagram.json`, chip kustom `pzem-004t.chip.json/.c`, `libraries.txt`; ESP32 DevKit V1; pustaka PubSubClient, Adafruit SSD1306/GFX, PZEM004Tv30, Preferences. Saklar `USE_REAL_PZEM` (0 dummy potensiometer, 1 PZEM). Tarif terkode Rp 1.444,70/kWh; publikasi tiap 5 s dan saat ada perubahan alarm/relay. **Salin sketch dan `diagram.json` ke Drive.**

| # | Celah | Perbaikan v3 |
|---|---|---|
| 1 | Trip overcurrent instan | Trip bertunda |
| 2 | Tidak ada sesi, standby cut-off, config; NVS hanya kWh | Mesin status, `/config`, NVS |
| 3 | Tarif terkode tetap | Tarif dari `/config` |
| 4 | Tidak ada timestamp (hanya `uptime_s`) | NTP + `ts` |
| 5 | Tidak ada buffer offline | LittleFS |
| 6 | Broker publik tanpa autentikasi | Broker kampus berautentikasi |
| 7 | Relay OFF → arus 0 | Logika standby/sesi mengabaikan relay OFF |
| 8 | `sensor_ok=false` memakai nilai lama | Logika standby/trip tidak berjalan pada data basi |
| 9 | `energyKwh` diambil dari counter PZEM (nilai NVS tertimpa) | Integrasi daya di ESP32 untuk sesi; bandingkan dengan counter PZEM; cek apakah counter PZEM bertahan saat mati |

---

## 15. Isu Terbuka dan Klaim yang Harus Dikoreksi

| # | Isu | Tindakan |
|---|---|---|
| 1 | Slide: **"<0,5 W"** dan **">95% penghematan"** sebagai fakta. | Ubah jadi target atau ukur dengan alat pembanding. |
| 2 | Slide **"Kesimpulan"** menyatakan hasil belum teruji. | Ubah jadi target/indikator keberhasilan. |
| 3 | **Anggaran tidak konsisten** (Rp 200.000; Rp 250.000–390.000; v3 ±Rp 300.000). | Satu angka dari BOM yang benar-benar dibeli. |
| 4 | 87,6 kWh ≈ Rp 150 ribu menyiratkan tarif ±Rp 1.710/kWh; kode memakai Rp 1.444,70. | Cantumkan asumsi tarif; verifikasi. |
| 5 | v3: **overcurrent < 50 ms**. | Diganti trip bertunda (sudah). |
| 6 | Konsumsi internal 1,0–1,5 W (slide) vs ±1,2 W (v3), belum diukur. | Ukur dan laporkan. |
| 7 | Slide menaruh logika di Node-RED. | Samakan: Node-RED mengatur parameter, **ESP32 mengeksekusi**. |
| 8 | Dimensi casing v3 vs sketsa. | Verifikasi dari gambar. |
| 9 | **Server kampus:** MQTT dan Node-RED disediakan; alamat, akun, keterjangkauan dari WiFi kos, kemampuan menjalankan Python **belum dicek**. | Zidane cek di grup. |
| 10 | Pendamping uji 220 V belum ditentukan. | Tentukan orang dan jadwal. |
| 11 | Tenggat persis belum tercatat. | Zidane isi. |
| 12 | Spesifikasi empat perangkat belum lengkap (watt charger laptop/HP, kipas dan kecepatannya; lampu 5 W LED/pijar). | Zidane lengkapi. |
| 13 | Boleh/tidaknya beban ringan dibiarkan saat Zidane di kampus. | Putuskan setelah sisi AC aman. |
| 14 | Akses read-only untuk Pak Simon. | Pastikan lewat layanan kampus. |
| 15 | Tampilan bulan/tahun hanya proyeksi/simulasi. | Beri label jelas. |

---

## 16. Risiko

| Risiko | Mitigasi |
|---|---|
| Keselamatan mains pada Rencana B tanpa pengawasan | Aturan 5.4; pemeriksaan orang yang paham; sekering; kotak tertutup |
| Data terlalu sedikit/bolong | Mulai ≥ 12 Des; buffer offline; cadangan CSV; server kampus (bukan PC kos) |
| Pengenalan perangkat tidak akurat (charger HP penuh vs lampu 5 W) | Fitur PF/Q, evaluasi per sesi, baseline, laporkan apa adanya |
| Trip palsu standby | Ambang dari data; jendela semua-sampel; mode pantau dulu |
| Akses server kampus terlambat | Kembangkan di laptop dan HiveMQ lebih dulu |
| PCB terlambat | Rencana B tetap menjalankan logging |
| Daya kecil tidak terukur akurat | Validasi dengan alat pembanding; jangan klaim di bawah batas sensor |
| Waktu terbatas (TA prioritas) | Weekend untuk pekerjaan berat; 1 jam harian untuk tugas kecil |

---

## 17. Instruksi Operasional untuk Claude

1. **FreeRTOS & dual-core selalu:** tidak ada `delay()` blocking; `vTaskDelay()`, queue, mutex, `xTaskCreatePinnedToCore()`.
2. **Kode modular dan bersih:** nama jelas, ISR aman (`IRAM_ATTR`), proteksi memori dan stack.
3. **Kejujuran klaim:** tandai angka belum terukur sebagai target; jangan menyetujui klaim di atas kemampuan sensor; sebutkan jika LSTM tidak unggul; bedakan klasifikasi dan peramalan.
4. **Keselamatan dahulu:** ingatkan aturan mains setiap kali Rencana B, wiring, atau uji beban dibahas.
5. **Jaga nama field/topik MQTT lama** agar flow tetap cocok; tambahan hanya sesuai Bagian 9.
6. **Tarif adalah parameter**, jangan terkode tetap.
7. **Patuhi cakupan:** auto-eject dan peramalan daya hanya sebagai pengembangan lanjut.
8. **Jangan berasumsi lingkungan:** konfirmasi versi Node-RED/Mosquitto dan akses server kampus sebelum memandu langkah.
9. **Jangan membuat berkas tanpa diminta**; perencanaan lewat diskusi.
10. **Gunakan folder Drive sebagai sumber konteks** (Bagian 13) dan minta pembaruan bila isinya berubah.

---

## 18. Langkah Berikutnya (per 28 Nov 2026)

- [ ] Cek di grup: alamat MQTT dan Node-RED kampus, akun, keterjangkauan dari WiFi kos, kemampuan Python.
- [ ] Cek `node-red --version` dan paket `node-red-dashboard` di laptop.
- [ ] Lengkapi spesifikasi empat perangkat uji (watt, jenis lampu).
- [ ] Kunci kontrak data (topik, field, tarif) → bangun dashboard Node-RED (flow `.json`) dengan Rp sesi/hari/minggu/bulan/tahun.
- [ ] Rapikan PPT Rabu (Bagian 15), pesan komponen tegangan rendah.
- [ ] Firmware v3 di Wokwi (sesi, standby, trip bertunda, config, `ts`).
- [ ] Tentukan pendamping uji 220 V; isi tanggal tenggat.

*Master Plan V4.1 — acuan utama Claude untuk Zidane (dan Doni).*
