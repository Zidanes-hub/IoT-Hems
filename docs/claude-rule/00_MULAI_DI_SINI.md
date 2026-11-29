# 00 — MULAI DI SINI (khusus Cline)

**Pemilik:** Zidane Surya Nugraha (NIM 607022400036) · **Rekan:** Doni Rizky Alberto Purba (NIM 607022400081) · Kelas D3TK-48-GAB 01
**Proyek:** Smart Plug IoT HEMS Anak Kos — sadar biaya (kWh → Rp), standby cut-off, pengenalan perangkat dengan LSTM.
**Mata kuliah:** IoT & Sistem Tertanam (Embedded). **Folder kerja:** `d:\IoT Embedded` (Windows, Antigravity IDE berbasis VS Code).
**Versi paket:** 29 Nov 2026. Akses Cline berlaku sampai besok, jadi kerjakan menurut prioritas di bawah.

## 1. Cara membaca (urut)
1. `01_KONTEKS_DAN_KEPUTUSAN.md` — apa yang sudah diputuskan.
2. `02_KESELAMATAN_AC.md` — **wajib**; batas yang tidak boleh dilanggar.
3. `03_HARDWARE_PINOUT_BOM.md` — pinout, komponen, anggaran daya.
4. Dokumen tugas sesuai prompt yang dipakai (04–08).

## 2. Aturan kerja Cline
- Bahasa: komentar kode dan dokumen **Bahasa Indonesia**, nama identifier bahasa Inggris (snake_case untuk field MQTT/SQL).
- **Jangan mengarang** spesifikasi komponen, angka pengukuran, atau hasil uji. Tandai yang belum pasti dengan `[VERIFIKASI]` dan nilai sementara dengan `[SEMENTARA]`.
- Bila spesifikasi ambigu: pilih default yang **paling aman**, tulis `// ASSUMPTION:` di kode atau `> Asumsi:` di dokumen, lalu lanjut. Jangan berhenti hanya untuk hal kecil.
- Dilarang: perintah destruktif (`rm -rf`, format, drop database di luar skrip dev), instal paket global tanpa bertanya, commit rahasia (password, token, `.env`).
- Semua rahasia lewat `.env` (sediakan `.env.example`) dan masukkan ke `.gitignore`.
- Akhir setiap tugas: perbarui `PROGRESS.md` (selesai, asumsi, TODO, cara menjalankan).
- Jangan membuat fitur yang melemahkan proteksi di `02_KESELAMATAN_AC.md`.
- Jangan membuat berkas di luar struktur di bawah tanpa alasan.
- Klaim ilmiah jujur: angka belum terukur = target, bukan fakta. Jangan menulis "<0,5 W" atau ">95% penghematan" sebagai hasil.

## 3. Struktur folder target
```
d:\IoT Embedded\
├─ docs\            <- paket .md ini
├─ firmware\        <- PlatformIO (ESP32 DevKit 30-pin)
├─ infra\           <- docker-compose, mosquitto, mysql
├─ nodered\         <- flows.json, dashboard
├─ ml\              <- pipeline LSTM
├─ proteus\         <- netlist, rencana uji, hasil
├─ report\          <- laporan mingguan
└─ PROGRESS.md
```

## 4. Prioritas malam ini
| Urut | Tugas | Wajib? |
|---|---|---|
| P0 | Siapkan repo dan struktur | Ya |
| P1 | Firmware v3 + tes logika di PC | Ya |
| P2 | Infrastruktur (Mosquitto, MySQL, Node-RED) | Ya |
| P3 | Flow Node-RED dan dashboard | Ya |
| P4 | Pipeline LSTM dengan data sintetis | Bila waktu cukup |
| P5 | Dokumen Proteus (netlist, rencana uji) | Ya |
| P6 | Draf laporan mingguan Rabu 2 Des | Ya |

## 5. Prompt siap tempel

**P0**
```
Baca docs/00 sampai docs/03. Buat struktur folder sesuai docs/00 bagian 3, .gitignore (termasuk .env, .pio, __pycache__, node_modules), PROGRESS.md kosong berstruktur, dan README.md singkat. Jangan menulis kode aplikasi dulu.
```

**P1**
```
Baca docs/00 sampai docs/03 dan docs/05_FIRMWARE_V3.md. Buat proyek PlatformIO di firmware/ untuk ESP32 DevKit 30-pin (board esp32doit-devkit-v1) persis sesuai spesifikasi. Pisahkan logika murni (state machine standby, deteksi sesi, integrasi energi, trip bertunda, parsing konfigurasi) ke firmware/lib/logic/ tanpa ketergantungan Arduino supaya bisa dites di env native. Tulis tes Unity untuk semua skenario di bagian 8 dokumen 05. Jalankan tes native; perbaiki sampai lulus. Lalu implementasikan task FreeRTOS. Jangan menjalankan upload ke perangkat.
```

**P2**
```
Baca docs/00 sampai docs/03 dan docs/06_MQTT_NODERED_DATABASE.md. Buat infra/: docker-compose.yml (mosquitto, node-red, mysql), konfigurasi Mosquitto (auth + ACL), skema MySQL (schema.sql, views.sql), .env.example, dan README cara menjalankan. MySQL tidak boleh dibuka ke publik. Sertakan skrip uji publish/subscribe (mosquitto_pub/sub atau Python paho).
```

**P3**
```
Baca docs/06_MQTT_NODERED_DATABASE.md bagian Node-RED. Buat nodered/flows.json (tab: ingest, sesi_dan_event, dashboard, kontrol, label_kebenaran, cadangan_supabase) dan nodered/README.md daftar palet yang harus dipasang. Gunakan nama field dan topik persis dari dokumen. Sediakan data uji (nodered/test_payloads/*.json) untuk menyuntikkan telemetri tanpa perangkat.
```

**P4**
```
Baca docs/07_LSTM_PENGENALAN_PERANGKAT.md. Buat ml/: generator data SINTETIS (diberi label jelas "sintetis"), loader MySQL/CSV, windowing, split per sesi, baseline (aturan ambang dan Random Forest), LSTM kecil (PyTorch atau TensorFlow, pilih yang ringan), evaluasi (akurasi, macro-F1, confusion matrix), dan skrip inferensi MQTT yang menerbitkan ke /device. Semua hasil dari data sintetis harus diberi catatan bukan hasil nyata.
```

**P5**
```
Baca docs/04_PROTEUS_SKEMATIK_SIMULASI.md. Buat proteus/netlist.csv, proteus/rencana_uji.csv (kolom: id, skenario, langkah, hasil_diharapkan, toleransi, hasil_aktual, lulus), dan proteus/CATATAN.md. Kamu tidak bisa membuka Proteus; tugasmu hanya menyiapkan berkas pendukung.
```

**P6**
```
Baca docs/08_LAPORAN_JADWAL_CHECKLIST.md. Buat report/laporan_2026-12-02.md dari templat, isi hanya dengan fakta yang ada di docs/01 dan PROGRESS.md. Beri tanda [ISI ZIDANE] untuk hal yang belum diketahui.
```

## 6. Definisi selesai (per tugas)
- Tes (jika ada) lulus; perintah menjalankan tercatat di PROGRESS.md.
- Tidak ada rahasia di repo.
- Semua `[VERIFIKASI]` dan `[SEMENTARA]` terdaftar di PROGRESS.md.
