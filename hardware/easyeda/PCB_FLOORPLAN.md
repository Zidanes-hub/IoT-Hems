# PCB FLOORPLAN — EasyEDA Std (angka diambil dari model casing, bukan karangan)

> Semua koordinat di bawah berasal dari `docs/casing-dimensions.md` §4–§5 (model three.js milik Zidane, desain FIX).
> Origin PCB = **titik tengah PCB**. Sumbu X kanan, Y atas. Satuan **mm**.
> Versi 1.0 · 30 Nov 2026

---

## 0. Angka wajib (jangan diubah)

| Parameter | Nilai |
|---|---|
| Ukuran PCB | **112 × 84**, radius sudut **R2,5** |
| Tebal | 1,6 mm, 2 layer |
| Notch | **51 × 2,5** di **(0 , 0,75)** → area `rect(-51, 0.75, 0.5, 3.25)` (x −51…0,5 ; y 0,75…3,25) |
| Lubang pemasangan (4) | Ø**3,2** di **(−53,−39)** **(53,−39)** **(53,39)** **(−0,5,6)** |
| Sekat casing | **X = +12** (tebal 2,4) → **batas AC/LV** |

Hati-hati: lubang ke-4 ada di **(−0,5 , +6)** — dekat tengah, bukan di sudut. Jangan "dirapikan".

---

## 1. Peta zona

```
   +X (sisi soket)                        −X (sisi OLED)
   ┌───────────────────────┬──────────────────────────┐
   │   ZONA AC (220 V)     │   ZONA LV (5 V/3,3 V)     │
   │   X = +12 … +56       │   X = −56 … +12           │
   │   HLK, fuse, MOV,     │   ESP32, PZEM (TTL),      │
   │   relay kontak, J1/J2 │   OLED, LED, tombol,      │
   │   PZEM terminal AC    │   buzzer, R/Q/D           │
   └───────────────────────┴──────────────────────────┘
```

| Aturan | Nilai |
|---|---|
| Jarak tembaga AC ↔ tembaga LV | **≥ 6 mm** (creepage/pollution degree 2; 6 mm = margin aman, bukan minimum teori) |
| Slot/ruang kosong di X = +12 | **≥ 3 mm** tanpa tembaga kedua sisi (bila perlu: `Board Outline` dibuat sebagai slot 2,4 mm) |
| Jalur AC (L, N, PE) | **≥ 3 mm** lebar |
| Jalur +5 V | **1 mm** |
| Jalur +3V3 | **0,6 mm** |
| Jalur sinyal (I2C, UART, LED, BTN) | **0,3 mm** |
| Via | 0,6 / 0,3 mm (pad/drill) |
| Clearance DRC minimum | **0,3 mm** (LV) — EasyEDA default |

---

## 2. Penempatan modul (ikut model casing §5)

Klik komponen → panel kanan **Position** → ketik X/Y persis:

| Modul | Posisi (X , Y) | Rotasi | Zona | Catatan orientasi |
|---|---|---|---|---|
| **U1 ESP32 DevKit** | (−26 , +25) | 0° | LV | header USB menghadap **−Y** (ke arah gland) agar bisa diprogram |
| **U2 PZEM-004T** | (−10 , −24,5) | 0° | LV (badan) | **terminal AC menghadap +X** (ke zona AC) — 74 mm lebar, melewati X=+12 |
| **K1 relay** | (+19,5 , −24,5) | 0° | AC | kontak (COM/NO) di sisi **+X**, koil di sisi −X |
| **PS1 HLK-PM01** | (+36 , +2) | 0° | AC | terminal AC di sisi **+X**, +5V/GND di sisi −X |
| **DS1 OLED** | (−56 … −30 , +33) | 0° | LV | sejajar jendela OLED casing (−84,7 ; +28,6) |
| **SW1 tombol** | (−46 , −33) | 0° | LV | mudah dijangkau |
| **LED1-3** | (−58/−52/−46 , −38) | 0° | LV | menghadap lubang Ø3,4 casing |
| **BZ1 buzzer** | (−34 , −34) | 0° | LV | — |
| **R/Q/D (SMD)** | area (−5…+10 , −34…−16) | — | LV | dekat driver relay & PZEM |
| **F1 fuse fase** | (+14 , +40) | 0° | AC | **pertama** setelah J1.L |
| **F2 fuse netral** | (+14 , +30) | 0° | AC | setelah J1.N |
| **F3 fuse 5 V** | (+28 , +16) | 0° | AC | keluaran HLK |
| **RV1 MOV** | (+18 , +20) | 0° | AC | serapat mungkin dengan J1 (jalur sependek mungkin) |
| **J1 terminal IN (L,N,PE)** | (+40 , +40) | 0° | AC | dekat **gland belakang** (casing: X=0, Y≈−5 → `[VERIFIKASI]` setelah ukur) |
| **J2 terminal OUT** | (+50 , +2) | 0° | AC | dekat **bukaan soket** (casing X=+59,3) |
| **J3 header PZEM 1×4** | (+8 , −30) | 0° | LV | 4 kabel ke terminal TTL PZEM |

> **`[VERIFIKASI]`** posisi J1/J2 harus dicek dengan barang asli (M1–M7 di `docs/casing-measure.md`).
> Model casing berasal dari visual, jadi gland/soket bisa bergeser beberapa mm.

---

## 3. Urutan kerja di EasyEDA PCB

| # | Aksi | Detail |
|---|---|---|
| 1 | `Design → Convert to PCB` dari skematik | semua net otomatis terbawa (ratline) |
| 2 | **Board Outline** | kotak 112×84 di (0,0) + `R2,5` fillet (tool *Board Outline → Rounded Rect*) |
| 3 | Notch | `Solid Region` **bukan** outline; outline dipotong: garis `(−51,0,75) → (0,75) → (0,3,25) → (−51,3,25)` |
| 4 | 4 lubang Ø3,2 | `Pad → Non-plated hole`, koordinat §0 |
| 5 | Tempatkan modul | ketik X/Y dari §2 |
| 6 | **Routing AC dulu** | F1/F2 → MOV → HLK → PZEM → K1.COM/NO → J2. Lebar 3 mm, sudut 45° |
| 7 | Routing LV | 5 V 1 mm → driver relay/buzzer → I2C → UART → LED |
| 8 | **Copper pour** | Layer *Bottom*: GND pour **hanya di X < +9** (tidak menyeberang ke zona AC). Layer *Top*: tidak perlu pour |
| 9 | Teardrop | `Tools → Teardrop` untuk semua pad jalur AC |
| 10 | Silkscreen | label **`J1 220V IN`**, **`J2 LOAD OUT`**, **`F1 10A`**, **`F2 10A`**, simbol ⚠ + tulisan **"220 V — JANGAN SENTUH"** di zona AC |
| 11 | DRC | `Design → Design Rule` (set §1) → `Check DRC` → **0 error** |
| 12 | 3D preview | `3D` → cek tinggi vs casing (Z: PCB −18,6…−17,0 → HLK 15 mm & ESP32 8,5 mm harus masuk) |

---

## 4. Jebakan yang harus dihindari

1. **Jangan** taruh jalur LV di bawah HLK/MOV — percikan lebih mudah menembus dielektrik tipis.
2. **Jangan** membuat copper pour menyambung kedua zona (jalur creepage jadi 0 mm).
3. **Jangan** menaruh relay tepat di bawah ESP32 (EMI koil mengganggu WiFi).
4. **Jangan** memutar orientasi PZEM: terminal AC-nya harus menghadap zona AC.
5. **Jangan** menyatukan `PE` dengan `GND` — dua net berbeda, harus terpisah total.
6. **Jangan** memesan PCB sebelum §5 selesai.

---

## 5. Checklist sebelum pesan PCB

**Kelistrikan & keselamatan**
- [ ] Fuse di **fase (F1)** dan **netral (F2)** — keduanya ada
- [ ] MOV (RV1) sedekat mungkin ke J1
- [ ] `PE` lurus J1→J2, **tanpa** fuse/relay, dan **tidak** tersambung ke `GND`
- [ ] Tidak ada tembaga AC < 6 mm dari tembaga LV
- [ ] Tidak ada copper pour yang menyatukan zona

**Mekanik**
- [ ] Outline 112×84 R2,5 + notch 51×2,5 + 4 lubang Ø3,2 di koordinat §0
- [ ] Posisi J1/J2 sudah **dicek dengan casing asli** (bukan hanya model)
- [ ] Tinggi total komponen ≤ 23 mm (rongga casing base = 23,1 mm)
- [ ] OLED sejajar jendela; LED sejajar 3 lubang Ø3,4

**Dokumen**
- [ ] DRC 0 error + 0 warning kritis
- [ ] Silkscreen peringatan 220 V ada di zona AC
- [ ] Export: **Gerber** (RS-274X) + **Excellon drill** + `bom.csv` + `schematic.pdf`
- [ ] Simpan ke `hardware/easyeda/export/` dan commit
- [ ] URL proyek → `docs/links.md`

---

## 6. Pesan PCB (opsional, biaya perkiraan)

| Item | Nilai |
|---|---|
| Layanan | JLCPCB (partner EasyEDA — tombol **Order** langsung dari editor) |
| Spesifikasi | 2 layer, 1,6 mm, FR-4, HASL, hijau, 112×84 mm |
| Perkiraan | **±US$2–4 untuk 5 pcs** + ongkir (angka indikatif, cek saat order) |
| Syarat | Gerber dari EasyEDA **sudah sesuai** format JLCPCB (tanpa konversi) |
| Waktu | produksi 1–3 hari + kirim 1–3 minggu |

> ⚠️ PCB buatan mesin **tidak** menggantikan uji keselamatan. Sebelum dicolok ke 220 V:
> jalankan `docs/checklist-safety-ac.md` (uji isolasi, uji fuse, uji tanpa beban dulu).

---

## 7. Hubungan dengan dokumen lain

| Dokumen | Isi |
|---|---|
| `SKEMATIK_BUILD_SHEET.md` | daftar komponen + tabel sambungan net-by-net (dibuat **sebelum** PCB) |
| `docs/easyeda-schematic-guide.md` | panduan lama (13 langkah umum) |
| `docs/circuitlab-3-sirkuit.md` | 3 sirkuit uji cepat di CircuitLab (bisa untuk validasi pembagi & driver) |
| `docs/checklist-safety-ac.md` | 15 pemeriksaan sebelum colok 220 V |
| `docs/casing-dimensions.md` | sumber semua angka mekanik di dokumen ini |

