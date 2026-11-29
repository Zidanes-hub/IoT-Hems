# BOM — Smart Plug IoT HEMS (Rencana B, tanpa PCB custom)

> Disusun 29 Nov 2026 dari daftar diskusi + verifikasi laptop.
> Legenda: ✅ sudah ada · 🛒 beli · ⚠️ perlu dicek spesifikasinya
> **Prioritas pesan hari ini: PZEM-004T v3.0 (waktu tunggu paling lama) + stopkontak (untuk diukur).**

## 1. Kontrol & tampilan

| Komponen | Spesifikasi | Status |
|---|---|---|
| ESP32 DevKit | 30-pin, modul **WROOM-32** (bukan WROVER) | ✅ |
| OLED 1,3" I2C 128×64 | cek chip **SH1106** vs SSD1306 | 🛒 |
| LED 5 mm merah / biru / hijau | + resistor 330 Ω ×3 | 🛒 |
| Tombol tekan panel | 1× (ke GND, pull-up internal) | 🛒 |
| Buzzer aktif 5 V | + transistor NPN 2N2222/BC547 + R 1 kΩ | 🛒 |
| Relay 1 channel 5 V | 10 A 250 VAC; **opsi aktif-low** perlu dicek | 🛒 |
| Level shifter 3,3↔5 V | atau pembagi 10 kΩ + 20 kΩ untuk jalur PZEM TX → GPIO16 | 🛒 |
| Dioda 1N5819 | 1× | 🛒 |
| Kapasitor 100 µF + 100 nF | decoupling | 🛒 |
| Perfboard + header female | untuk ESP32 & PZEM | 🛒 |
| Kabel jumper, kabel silikon 22 AWG, heat shrink | | 🛒 |

## 2. Pengukuran & daya

| Komponen | Spesifikasi | Status |
|---|---|---|
| **PZEM-004T v3.0** | **varian 10 A** (batas total ±2.200 W) — **cek varian** | 🛒 **prioritas** |
| HLK-PM01 | 220 VAC → 5 V 3 W (alternatif HLK-5M05) | 🛒 |
| Fuse holder tertutup 5×20 mm | 3× | 🛒 |
| Fuse 10 A | 2× + 1 cadangan | 🛒 |
| Fuse 1 A | 1× | 🛒 |
| MOV 14D471K | 1× | 🛒 |
| Wago 221 / terminal block 5,08 mm 3 kutub | 2–3× | 🛒 |
| Ferrule 1,0 & 1,5 mm² + crimper | | 🛒 |

## 3. Kabel & konektor AC

| Komponen | Spesifikasi | Status |
|---|---|---|
| Steker Schuko siku + kabel 3 inti 1,0–1,5 mm² (±1 m) | | 🛒 |
| Kabel serabut cokelat / biru / hijau-kuning (±2 m) | | 🛒 |
| Cable gland PG11, grommet karet, spiral wrap, cable tie + mount | sesuaikan diameter kabel | 🛒 |

## 4. Stopkontak & casing

| Komponen | Spesifikasi | Status |
|---|---|---|
| **Stopkontak Schneider hitam + doos** | **ukur manual setelah beli** (menentukan dimensi casing — keputusan O1) | 🛒 **prioritas** |
| Casing ABS tahan api / cetak 3D | belum diputuskan (model 3D 233×108×49,6 mm vs v4.1 78×60×40 mm) | ⚠️ |
| Standoff M3 + baut | | 🛒 |

> Sedang dibuka: pencarian "stop kontak outbow Schneider spesifikasi" — catat **arus (10–16 A)**, **tipe (Type F/Schuko vs Type C)**, dan **dimensi + jarak lubang baut** ke `docs/casing-measure.md` nanti.

## 5. Alat & keselamatan

| Komponen | Spesifikasi | Status |
|---|---|---|
| Multimeter | untuk validasi PZEM | ⚠️ cek |
| Jangka sorong | ukur header ESP32, stopkontak | ⚠️ cek |
| Wire stripper, tang potong, solder + timah, obeng kecil | | ⚠️ cek |
| **Watt meter plug-in murah** | pembanding akurasi PZEM (**wajib** untuk klaim ilmiah) | 🛒 |
| Lampu 5 W + kabel USB-C | beban uji | 🛒 |
| Power strip bersekring / MCB-RCD + tespen | keselamatan saat uji | 🛒 |

## 6. Estimasi & konsistensi anggaran

v4.1 §15 mencatat anggaran tidak konsisten (Rp 200.000 / Rp 250.000–390.000 / ±Rp 300.000).
**Aturan baru:** satu angka final = jumlah harga barang yang **benar-benar dibeli** (simpan struk di folder Drive "IoT Embedded"). Jangan pakai estimasi di slide tanpa label "estimasi".

---

## 7. Yang TIDAK perlu dibeli sekarang

- PCB custom (menunggu skematik beku 12–14 Des)
- Komponen cadangan ESP32-S3 (sudah ada, disimpan sebagai cadangan)
- Modul RFID/BLE/display TFT (di luar cakupan)
