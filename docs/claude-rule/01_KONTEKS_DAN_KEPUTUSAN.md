# 01 — KONTEKS DAN KEPUTUSAN (v4.2, 29 Nov 2026)

Menggantikan Master Plan v4.1 untuk hal-hal yang berubah. Bagian yang tidak disebut di sini tetap mengikuti v4.1.

## 1. Tujuan dan tiga pilar
Smart plug berbasis ESP32 untuk anak kos:
- **A. Sadar biaya:** PZEM → kWh → Rp per perangkat; OLED menampilkan daya, perangkat terhubung, dan **Rp sejak dicolok**; dashboard menampilkan hari/minggu/bulan/tahun.
- **B. Hemat otomatis:** standby cut-off (Tahap Pantau dulu, lalu Auto Cut-Off).
- **C. Mengenali perangkat:** LSTM **klasifikasi** (bukan peramalan) di laptop/server dari pola daya setelah dicolok.
- **Lapisan keselamatan:** fuse + trip overcurrent bertunda (lihat dokumen 02).

Empat perangkat uji: charger laptop, charger HP, kipas, lampu belajar 5 W. Kelas model: `charger_laptop`, `charger_hp`, `kipas`, `lampu`, `tidak_ada` (standby/kosong). Spesifikasi watt keempat perangkat **belum lengkap**; dilengkapi bertahap.

## 2. Cakupan
- **Masuk:** PZEM-004T v3 → ESP32 → MQTT → Node-RED → MySQL; relay (tombol + dashboard); kWh → Rp; sesi per perangkat; standby cut-off; trip overcurrent; notifikasi (buzzer, LED, panel alarm); logging ±1 minggu; LSTM pengenalan perangkat.
- **Keluar (pengembangan lanjut):** auto-eject steker, LSTM di ESP32, peramalan daya, multi-plug.

## 3. Keputusan terbaru
| # | Keputusan | Catatan |
|---|---|---|
| 1 | **Rencana 2** final: beli **stopkontak Schneider hitam** (Vivace E atau S-Classic) + kabel + steker Schuko; alat dirancang di sekitarnya | Rencana 1 (colok langsung ke dinding) dan pin steker yang bisa ditarik **dibatalkan** |
| 2 | Casing **satu bodi abu-abu gelap**, memanjang, sudut membulat (konsep ±233×108×52 mm). Kiri: OLED 1,3 inci + 3 LED (merah, biru, hijau). Kanan: stopkontak rata di panel depan. Kabel keluar sisi kanan. Tombol dan kisi buzzer di dinding atas | Ukuran final menunggu stopkontak asli dibeli dan diukur |
| 3 | **OLED 1,3 inci** (bukan 0,96) | Cek chip: SH1106 atau SSD1306 `[VERIFIKASI]` |
| 4 | **ESP32 DevKit 30-pin (WROOM-32)** dipakai; ESP32-S3 hanya cadangan | Konfirmasi tulisan modul bukan WROVER |
| 5 | **Wokwi hanya simulasi logika.** Skematik dan simulasi AC di **Proteus Professional 8.17** | Library ESP32 dan PZEM komunitas `[VERIFIKASI]` |
| 6 | Server **cloud (VPS)**, kandidat IDCloudHost (belum dibeli, patungan Zidane–Doni). Mosquitto **berautentikasi**, Node-RED, **MySQL utama**, Supabase cadangan | HiveMQ publik **dicoret** |
| 7 | Jaringan kampus memblokir akses dari luar → perangkat memakai **hotspot HP** | Buffer offline dan LWT jadi penting |
| 8 | Logging pertama memakai **perfboard + modul (Rencana B)**; PCB custom (Proteus Ares / EasyEDA / KiCad) paralel dan **tidak menahan** logging | |
| 9 | Uji 220 V dilakukan **Zidane sendirian**, tanpa pendamping | Aturan di dokumen 02 diperketat |
| 10 | PPT tidak prioritas; **laporan progres mingguan tiap Rabu** ke Pak Simon | Rabu terdekat: 2 Des 2026 |
| 11 | Mulai merakit sisi tegangan rendah **Senin 30 Nov 2026** | |
| 12 | Anggaran belum fiks; tenggat persis (akhir Desember) belum tercatat | |

## 4. Parameter yang tidak boleh terkode tetap
- **Tarif** default Rp 1.444,70/kWh (parameter `tarif` dari `/config`). Catatan: slide lama menulis ±Rp 150 ribu/tahun untuk 87,6 kWh, yang menyiratkan ±Rp 1.710/kWh; selalu cantumkan asumsi tarif.
- Ambang standby, durasi, batas arus: dari `/config` dan NVS, ditetapkan dari data Tahap Pantau.

## 5. Identitas MQTT
- Dasar topik: `hems/zidane-doni/plug01`.
- **Nama field dan topik lama tidak diubah** (kontrak di dokumen 05 dan 06).

## 6. Tim dan ritme kerja
- Fokus pada **Zidane**; Doni berposisi di lapangan dan sulit dihubungi.
- Akhir pekan penuh untuk pekerjaan berat; hari kerja ±1 jam.
- Dua perangkat kerja: PC kos (tidak menyala terus) dan laptop kelas (Node-RED sudah ada). Semua berkas disimpan di Drive.

## 7. Isu terbuka (jangan diputuskan sendiri; tandai)
1. Alamat/akun VPS dan broker; akses read-only Pak Simon.
2. Varian PZEM (10 A shunt vs 100 A CT) dan level logika UART `[VERIFIKASI]`.
3. Modul catu 5 V: HLK-PM01 mungkin kurang (lihat 03).
4. Spesifikasi empat perangkat uji; boleh/tidaknya beban ringan dibiarkan saat Zidane di kampus.
5. Ukuran stopkontak + doos asli, posisi knockout, cara mengunci pelat ke panel.
6. Casing: cetak 3D (bahan tahan api) atau kotak jadi.
7. Anggaran total dari BOM yang benar-benar dibeli.
8. Tampilan bulan/tahun hanya **proyeksi/simulasi** dan harus diberi label.

## 8. Klaim yang harus dikoreksi di materi lama
- "<0,5 W" dan ">95% penghematan" → target, bukan fakta.
- Slide "Kesimpulan" → indikator keberhasilan, bukan hasil.
- "Overcurrent <50 ms" → trip **bertunda** (PZEM tidak bisa dibaca lebih cepat dari ±250 ms).
- Logika standby berada di **ESP32**; Node-RED hanya mengatur parameter dan memvisualisasikan.
- Konsumsi internal 1,0–1,5 W belum diukur.
