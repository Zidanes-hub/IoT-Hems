# 04 — PROTEUS SKEMATIK DAN SIMULASI (Proteus Professional 8.17)

> Cline **tidak bisa** membuka Proteus. Dokumen ini dipakai Zidane untuk menggambar, dan Cline hanya menyiapkan berkas pendukung (`proteus/netlist.csv`, `proteus/rencana_uji.csv`, `proteus/CATATAN.md`).
> Nama komponen Proteus di bawah adalah **kata kunci pencarian** di Pick Devices dan `[VERIFIKASI]`.

## 1. Pemeriksaan awal (5 menit)
1. Cari `ESP32` di Pick Devices. Bila **ada**: cek format firmware yang diminta (.elf/.hex/.bin dari PlatformIO/Arduino). Bila **tidak ada**: ganti GPIO dengan sumber pulsa digital; itu cukup untuk uji driver relay, beban AC, dan fuse.
2. Baca README library PZEM dari GitHub: pin, properti, apakah membalas UART atau hanya nilai tetap.
3. Catat versi library dan sumbernya di `proteus/CATATAN.md`.

## 2. Susunan skematik (satu halaman dulu; pecah nanti)
**Lembar nanti (bila dipecah):** (1) AC dan daya, (2) pengukuran PZEM, (3) ESP32, (4) driver relay, (5) antarmuka (OLED, LED, tombol, buzzer).

### Sisi AC
`ALTERNATOR` 220 V RMS 50 Hz (L, N) → **F1** (FUSE 10 A, fase) dan **F2** (FUSE 10 A, netral) → **RV1** (varistor L–N, bila ada) → **PZEM** seri di jalur fase sebelum relay → **K1A** (kontak fase) dan **K1B** (kontak netral) → `LAMP` 230 V sebagai beban. Tambahkan `AC VOLTMETER` dan `AC AMMETER`. **PE lurus** dari masukan ke keluaran tanpa melewati relay.

### Catu 5 V
HLK tidak ada di Proteus. Pakai sumber DC 5 V berlabel **PS1 (HLK)** dan catat bahwa isolasi tidak disimulasikan. Tambahkan dioda Schottky (D1) sebelum rel +5 V.

### Driver relay
GPIO26 → 1 kΩ → basis NPN (2N2222) → koil relay (K1A dan K1B dipicu bersamaan) ; dioda flyback (1N4007) paralel koil.

### Periferal
Lihat pinout di `03_HARDWARE_PINOUT_BOM.md`. Gunakan resistor pembagi 10k/20k pada TX PZEM → GPIO16.

## 3. Netlist ringkas (untuk `proteus/netlist.csv`)
| Net | Sambungan |
|---|---|
| `L_IN` | ALTERNATOR.L → F1.1 |
| `L_F` | F1.2 → RV1.1 → PZEM.L_IN → F3.1 (catu) |
| `N_IN` | ALTERNATOR.N → F2.1 |
| `N_F` | F2.2 → RV1.2 → PZEM.N → K1B.COM → F3 balik (catu) |
| `L_M` | PZEM.L_OUT → K1A.COM |
| `L_OUT` | K1A.NO → LAMP.1 |
| `N_OUT` | K1B.NO → LAMP.2 |
| `PE` | masukan → keluaran, tanpa komponen |
| `+5V` | PS1 → D1 → rel 5 V → ESP32.VIN, koil relay, PZEM 5V, buzzer |
| `RELAY_DRV` | GPIO26 → R(1k) → Q1.B ; Q1.C → koil ; D(flyback) |
| `UART_PZEM_TX` | PZEM.TX → pembagi → GPIO16 |
| `UART_PZEM_RX` | GPIO17 → PZEM.RX |
| `I2C` | GPIO21=SDA, GPIO22=SCL → OLED |
| `LED_WIFI` | GPIO18 → R → LED biru → GND |
| `LED_ALARM` | GPIO19 → R → LED merah → GND |
| `BTN` | GPIO4 → tombol → GND |
| `BUZ` | GPIO25 → 1k → NPN → buzzer |

## 4. Skenario uji
| ID | Skenario | Hasil diharapkan | Toleransi |
|---|---|---|---|
| S1 | Relay ON, lampu terpasang | Tegangan ±220 V; arus ≈ P/V | ±5% |
| S2 | Relay OFF | Arus 0; lampu mati; kontak L dan N sama-sama terbuka | tepat |
| S3 | Beban diperkecil bertahap | Ambang standby terdeteksi pada nilai yang dikonfigurasi | ±0,1 W bila model mendukung |
| S4 | Beban hubung singkat/arus besar | Fuse putus; rangkaian terputus | kualitatif |
| S5 | Trip bertunda (bila ESP32 dimuat) | Relay OFF setelah `trip_ms`, latch, LED alarm menyala | ±1 siklus pembacaan |
| S6 | UART PZEM lewat Virtual Terminal | Data terbaca sesuai format library | sesuai README |
| S7 | Tombol | Falling edge → toggle relay (monitor) atau reset alarm | kualitatif |

## 5. Yang harus di-screenshot untuk laporan
Skematik lengkap, tiap skenario S1–S7 (nilai meter), grafik osiloskop bila ada.

## 6. Batas Proteus (jujur di laporan)
- **WiFi dan MQTT tidak tersimulasi** → uji di Wokwi atau perangkat asli.
- Isolasi, jarak rambat, dan akurasi PZEM **tidak** divalidasi.
- Library ESP32 dan PZEM buatan komunitas: bandingkan hasil dengan alat asli.

## 7. Lanjut ke PCB
Skematik Proteus dapat dilanjutkan ke **Ares** (modul PCB Proteus) atau diekspor netlist untuk EasyEDA/KiCad. Sebelum memilih, cek dukungan **slot isolasi** dan **aturan jarak** (`[VERIFIKASI]`). PCB tidak boleh menahan logging.
