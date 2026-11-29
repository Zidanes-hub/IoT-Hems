# KEPUTUSAN ALAT (TOOLS DECISION) — v1.0 · 29 Nov 2026

> **Kebutuhan yang mengikat (dari Zidane):**
> 1. Simulasi AC harus *nyata* (bukan hanya digital) — Wokwi tidak bisa mensimulasikan arus 220 V.
> 2. **Semua alat harus bisa disimpan online & diakses lintas perangkat** (laptop kelas + PC kos + anggota tim).
> 3. Mudah dilanjutkan orang lain (Doni/tim), tidak bergantung pada 1 PC.
> 4. Sudah punya & login: **EasyEDA**. Sudah ada: Arduino IDE 2.3.11 + core ESP32 3.3.12 + `arduino-cli`.

---

## 1. Fakta hasil riset (terverifikasi)

| Alat | Terverifikasi | Kesimpulan |
|---|---|---|
| **Wokwi** | Mensimulasikan firmware ESP32 **instruksi-per-instruksi**, tapi **bukan** rangkaian tegangan tinggi; multi-MCU tidak didukung; ada mode offline via ekstensi VS Code | Bagus untuk **logika firmware**, bukan AC |
| **EasyEDA** | Cloud (AWS), **team collaboration & project management**, schematic + PCB + 3D; Std edition: batas 300 device / 1000 pad, **"supports simple circuit simulation"** | **Pilihan utama skematik + PCB** |
| **CircuitLab** | Browser, mesin SPICE-like (analog+digital), **transient + analisis frekuensi (AC)**, URL unik untuk berbagi, ekspor PDF/SVG; "core functionality" gratis | **Pilihan utama simulasi AC analog** |
| **Onshape** | **Cloud-native CAD + PDM**, kolaborasi **real-time bersamaan** (seperti Google Docs), auto-save & riwayat, PC/Mac/Linux/Chrome/iPad/Android. **Education: gratis untuk siswa** (via form). Free plan: dokumen **publik** | **Pilihan utama casing 3D** |
| **Proteus 8.17 Demo** (terinstall) | Satu-satunya yang punya model **FUSE, VARISTOR, RELAYS, ALTERNATOR, AC meter** + bisa digerakkan MCU. Tapi **desktop, lokal, lisensi, versi Demo**; ESP32 hanya S3-MicroPython | **Opsional**: cek silang lokal, bukan tulang punggung |
| **Multisim Live** | Data limit free tier tidak bisa diverifikasi (halaman NI selalu dialihkan ke produk desktop) | Cadangan; jangan dijadikan rencana utama |
| **KiCad** | SPICE nyata (ngspice) + aturan isolasi ketat, tapi **offline** | Cadangan bila butuh aturan jarak PCB ketat |

---

## 2. Kebenaran teknis yang harus dipahami (biar tidak salah harap)

**Tidak ada** simulator (gratis maupun berbayar) yang bisa membuktikan:
- akurasi pengukuran PZEM-004T,
- keamanan isolasi 220 V,
- kWh/Rp yang benar.

Yang **bisa** dibuktikan simulator:

| Yang disimulasikan | Alat | Nilai bagi laporan |
|---|---|---|
| Driver relay (NPN + flyback) & arus koil | CircuitLab | membuktikan transistor sebagai saklar, tidak panas |
| Fuse putus pada arus lebih (I²t) | CircuitLab (model perilaku) / Proteus (model FUSE) | dasar memilih 10 A & `trip_ms` |
| MOV mengklip spike | CircuitLab / Proteus (VARISTOR) | alasan memakai 14D471K |
| Inrush beban (lampu, charger) | CircuitLab transient | alasan trip **bertunda**, bukan instan |
| Logika firmware (FSM, sesi, MQTT) | **Wokwi** | bukti perilaku tanpa hardware |
| Akurasi & energi | **ALAT FISIK** (watt meter pembanding) | satu-satunya bukti sah |

---

## 3. Keputusan alat final (D10)

| Tahap | Alat | Alasan | Cloud/Tim |
|---|---|---|---|
| **Firmware** | Arduino IDE + `arduino-cli` **+ repo GitHub** | sudah terpasang, bisa compile dari terminal | kode di GitHub → tim bisa lanjut |
| **Simulasi logika** | **Wokwi** (project yang sudah ada) | sudah punya; ESP32 nyata | akun Wokwi tersimpan online |
| **Simulasi AC analog** | **CircuitLab** (utama) + Proteus Demo (cek silang, opsional) | browser, SPICE, AC/transient, bisa dibagi lewat URL | URL unik → bisa dikirim ke tim/dosen |
| **Skematik** | **EasyEDA Std** | sudah login, cloud, bisa dibagi ke tim | ✅ |
| **PCB** | **EasyEDA → JLCPCB** | satu alur, tanpa ekspor-impor | ✅ |
| **Casing 3D** | **Onshape (Education)** | CAD parametrik nyata, kolaborasi real-time, PDM | ✅ |
| **Dashboard & DB** | Node-RED + MySQL kampus | disediakan kampus | ✅ |
| **LSTM** | **Google Colab** | GPU gratis, notebook bisa dibagi, tanpa install TF | ✅ |
| **Dokumen** | repo ini + Drive "IoT Embedded" | sudah dipakai | ✅ |

**Tidak dipakai sebagai tulang punggung:** Proteus Professional (mahal, desktop-only), Multisim Live (limit tak jelas), FreeCAD (offline saja).

---

## 4. Tiga sirkuit CircuitLab yang harus dibuat (inti "simulasi AC nyata")

Buat **3 sirkuit kecil**, bukan satu raksasa:

| # | Sirkuit | Komponen | Yang dibuktikan | Target hasil |
|---|---|---|---|---|
| **C1** | Driver relay | sumber pulsa 3,3 V (GPIO26) → R 1 kΩ → 2N2222 → koil relay 5 V/±70 mA + dioda 1N4007 → catu 5 V | transistor sebagai saklar, arus koil cukup, dioda menahan spike | Ic ±70 mA, Vce(sat) < 0,4 V, spike terklip |
| **C2** | Proteksi | AC 220 V 50 Hz → fuse 10 A (model perilaku) → MOV 14D471K paralel → beban R (5 W & 1500 W) | fuse putus saat arus lebih; MOV membatasi tegangan | waktu putus vs I²t; V clamp ±600 V |
| **C3** | Beban AC + kontak relay | AC 220 V → kontak relay → beban (lampu 5 W / charger) + Voltmeter & Ammeter AC | arus nyata tiap beban; inrush saat kontak menutup | I(rms) tiap beban, inrush maksimum |

Hasil C1–C3 masuk laporan sebagai **lampiran simulasi**, dengan kalimat jujur: *"simulasi memakai model ideal/komunitas, bukan pengganti pengukuran."*

---

## 5. Konsekuensi ke struktur kerja (agar tim bisa lanjut)

```
IoT Embedded/            (repo lokal → dorong ke GitHub)
├─ docs/                 keputusan, brief, BOM, checklist (markdown = bisa di-diff)
├─ firmware/             (akan dibuat) main.cpp + build script
├─ hardware/
│   ├─ easyeda/          tautan proyek + ekspor BOM/Gerber
│   ├─ circuitlab/       tautan 3 sirkuit (URL) + screenshot plot
│   └─ onshape/          tautan dokumen + parameter ukur
├─ data/                 (akan dibuat) skema MySQL, contoh CSV
├─ ml/                   (akan dibuat) notebook Colab
└─ review/ render/       audit + visual
```

Aturan tim: **simpan tautan, bukan file biner**. Setiap alat cloud → catat **URL + tanggal** di `docs/links.md`.

---

## 6. Yang perlu dikonfirmasi Zidane sebelum lanjut

| # | Perlu konfirmasi | Kenapa penting |
|---|---|---|
| **K1** | Buat **akun Onshape Education** (gratis, untuk siswa) atau pakai **Free plan (dokumen publik)**? | Menentukan apakah desain casing boleh publik |
| **K2** | Setuju **CircuitLab** sebagai alat simulasi AC utama? (perlu daftar akun gratis) | Ini pengganti peran simulasi Proteus |
| **K3** | Proteus Demo dipakai sebagai **cek silang** atau dibuang sama sekali? | Menghemat waktu belajarnya |
| **K4** | Casing: lanjut dengan **model 233 × 108 × 49,6 mm** yang sudah ada, atau desain ulang lebih ringkas (78×60×40)? | Menentukan pekerjaan CAD |
| **K5** | Urutan kerja setelah ini: **skematik EasyEDA / 3 sirkuit CircuitLab / casing Onshape / firmware v3** | Menentukan langkah pertama |

---

## 7. Sumber
- Wokwi Docs — FAQ (simulasi instruksi-per-instruksi, mode offline, multi-MCU tidak didukung)
- EasyEDA — halaman produk (cloud AWS, team collaboration, batas Std 300 device/1000 pad, "simple circuit simulation")
- CircuitLab — halaman produk (browser SPICE, transient + frequency-domain, URL unik, ekspor PDF/SVG)
- Onshape — Education (gratis untuk edukasi, kolaborasi real-time, PDM, multi-device) & Free plan (dokumen publik)
- Pemeriksaan lokal: Proteus 8.17 SP5 Demonstration; library `FUSE`/`VARISTOR`/`RELAYS`/`ALTERNATOR`/`SYSDVC` ada

