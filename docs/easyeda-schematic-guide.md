# PAKET SKEMATIK EasyEDA — Panduan Menggambar

> **Alat:** EasyEDA Std Edition (sudah login) → https://easyeda.com/editor
> **Kenapa EasyEDA:** cloud, otomatis tersimpan, bisa dibagikan ke tim, langsung ke JLCPCB, ada 3D preview.
> **Target:** 1 proyek = 2 sheet (`POWER-AC` + `LOGIC-LV`), siap dilanjut ke PCB setelah ukur M1–M7.
> Versi 1.0 · 29 Nov 2026
>
> 📌 **Mulai dari sini:** `hardware/easyeda/SKEMATIK_BUILD_SHEET.md` — daftar komponen + **tabel sambungan net-by-net (1 baris = 1 kabel)**.
> Panduan ini tetap berguna untuk penjelasan *kenapa*; build sheet untuk *apa yang diklik*.
> Lanjutan PCB: `hardware/easyeda/PCB_FLOORPLAN.md` (112×84, zona AC/LV, koordinat modul).

---

## 0. Setup & kolaborasi (10 menit, sekali)

1. Buka **Online Editor (Std Edition)**.
2. `File > New > Project` → nama: **`HEMS-SmartPlug`**.
3. Struktur di dalam proyek:
   - Sheet 1: **`POWER-AC`** (jalur 220 V)
   - Sheet 2: **`LOGIC-LV`** (ESP32 & periferal)
4. **Bagikan ke tim:** klik `Share` / `Team` pada proyek → undang akun Doni (bisa view/ edit). Catat URL di `docs/links.md`.
5. **Aturan emas:** semua sambungan antar-sheet lewat **netport/netlabel**, jangan lewat garis yang melintas.

> Std Edition cukup untuk desain ini (batas 300 device / 1000 pad; kita hanya ±60 komponen).

---

## 1. Pembagian sheet (penting untuk keselamatan)

| Sheet | Isi | Aturan |
|---|---|---|
| **POWER-AC** | steker IN, F1, F2, MOV, PZEM, kontak relay, terminal OUT, HLK-PM01 input | **tidak boleh** ada jalur logika; clearance 220 V berlaku |
| **LOGIC-LV** | ESP32, OLED, tombol, LED, buzzer, driver relay, pembagi tegangan, output HLK 5 V | **tidak boleh** ada 220 V |

Konvensi penamaan net penghubung:

| Net | Dari | Ke |
|---|---|---|
| `AC_L_IN` / `AC_N_IN` / `PE` | steker | F1/F2/PE bus |
| `AC_L_F` / `AC_N_F` | setelah fuse | PZEM input |
| `AC_L_LOAD` / `AC_N_LOAD` | kontak relay | terminal OUT |
| `+5V` / `+3V3` / `GND` | HLK-PM01 | logika |
| `PZEM_RX` / `PZEM_TX` | pembagi | ESP32 GPIO16/17 |
| `I2C_SDA` / `I2C_SCL` | OLED | GPIO21/22 |
| `RELAY_IN` / `BUZZ_IN` | ESP32 | driver |
| `LED_WIFI` / `LED_ALARM` / `BTN` | ESP32 | indikator & tombol |

⚠️ **Jangan** memberi nama `GND` pada PE. Gunakan `PE` (earth) terpisah — kalau tidak, PCB akan menyatukan keduanya dan berbahaya.

---

## 2. Daftar part + kata kunci pencarian di EasyEDA

| # | Komponen | Cari di library | Kalau tidak ada |
|---|---|---|---|
| 1 | ESP32 DevKit 30-pin | `ESP32 DevKit` / `ESP32-WROOM-32` | pakai **2× header 1×15 (2.54)** sebagai simbol + footprint manual |
| 2 | PZEM-004T | `PZEM` | pakai **terminal block 4-pin** (AC) + **4-pin header** (UART/5V), simbol kotak |
| 3 | HLK-PM01 | `HLK-PM01` | pakai 2 terminal AC + 2 terminal DC (footprint manual 34×20) |
| 4 | Relay modul 1ch | `Relay 5V` / `SRD-05VDC` | pakai relay bare `SRD-05VDC-SL-C` + terminal 3-pin |
| 5 | OLED 1.3 I2C | `OLED I2C` / `SSD1306` | header **4-pin 2.54** |
| 6 | Fuse + holder | `Fuse 5x20` + `FuseHolder` | terminal 2-pin + fuse simbol |
| 7 | MOV 14D471K | `Varistor` / `MOV` | simbol varistor generik |
| 8 | NPN 2N2222 | `2N2222` | `BC547` |
| 9 | Dioda 1N4007 / 1N5819 | `1N4007` / `1N5819` | `1N4148` (hanya untuk simulasi) |
| 10 | Resistor | `R` (0603/through-hole) | — |
| 11 | Kapasitor | `C` elektrolit + `C` keramik | — |
| 12 | LED | `LED` (pilih warna) | — |
| 13 | Buzzer | `Buzzer` | — |
| 14 | Tombol | `SW-SMD` / `Tactile` | — |
| 15 | Terminal block | `Terminal Block 5.08` 2/3-pin | — |
| 16 | Header female | `HDR-F-2.54` 1×15 | — |

**Aturan footprint:** untuk modul (ESP32, PZEM, HLK, relay, OLED) **jangan** percaya footprint library — buat manual dari hasil ukur **M3/M4/M5**. Beri nama `MOD_ESP32_MEASURED` dst.

---

## 3. Urutan menggambar (ikuti persis, jangan dibalik)

| Langkah | Sheet | Yang dikerjakan | Cek |
|---|---|---|---|
| 1 | LOGIC-LV | Tempatkan **ESP32** (header) di tengah-kanan | pin 1 ditandai |
| 2 | LOGIC-LV | OLED (4 pin), tombol, 2 LED + R 330 Ω | net label sesuai tabel §1 |
| 3 | LOGIC-LV | Driver relay: R 1 kΩ → 2N2222 → dioda 1N4007 | arah dioda benar |
| 4 | LOGIC-LV | Buzzer: R 1 kΩ → NPN → buzzer | — |
| 5 | LOGIC-LV | Pembagi 10 kΩ/20 kΩ di jalur `PZEM_TX` → GPIO16 | rasio 5 V → 3,3 V |
| 6 | LOGIC-LV | `+5V`, `+3V3`, `GND` dari HLK (netport) | belum disambung fisik |
| 7 | POWER-AC | HLK-PM01: input AC → output +5V/GND | — |
| 8 | POWER-AC | `AC_L_IN` → F1 → PZEM L; `AC_N_IN` → F2 → PZEM N | fuse di **kedua** jalur |
| 9 | POWER-AC | MOV paralel setelah fuse (fase ↔ netral) | — |
| 10 | POWER-AC | PZEM → kontak relay (2 kutub) → `AC_L_LOAD`/`AC_N_LOAD` | — |
| 11 | POWER-AC | Terminal OUT 3-pin (L/N/PE); **PE lurus** dari steker | PE tidak lewat relay |
| 12 | Keduanya | Annotate (`Design > Annotate`) → nomor komponen rapi | — |
| 13 | Keduanya | Cek DRC aturan jarak (lihat §4) | 0 error |

---

## 4. Aturan jarak & isolasi (WAJIB, ini yang dinilai keselamatannya)

| Aturan | Nilai | Catatan |
|---|---|---|
| Jarak konduktor **220 V ↔ logika** | **≥ 5 mm** | lebih baik 6–8 mm |
| Jarak konduktor **fase ↔ netral** (sebelum relay) | ≥ 3 mm | 220 V, lingkungan kering |
| Lebar jalur fase/netral | **≥ 2 mm** (10 A) | 1 oz copper |
| Lebar jalur 5 V ke relay | ≥ 0,8 mm | arus koil 70 mA |
| Lebar jalur sinyal | ≥ 0,3 mm | — |
| **Slot isolasi (routed slot)** | di bawah relay/optocoupler & antara zona | fitur "board cutout/slot" |
| Keep-out di bawah modul AC | 220 V tidak boleh menyilang di bawah ESP32 | — |
| Lubang sekrup | 4× M3, pakai ring isolasi bila dekat AC | — |

> Angka ini **usulan engineering**, bukan kutipan standar. Sebelum PCB dipesan, minta dosen/pendamping memverifikasi (dan tulis aturan yang dipakai di laporan).

---

## 5. Setting DRC di EasyEDA
1. `Design > Design Rule` → buat profil **`HEMS-AC`**.
2. Isi minimal: Clearance default **0,3 mm**; **Neck→AC zone: 5 mm** (buat "Net Class" / region khusus bila tersedia); Via 0,6/0,3; Trace min 0,3.
3. Jalankan `Design > Check DRC` setiap selesai blok.
4. Simpan screenshot DRC bersih → `hardware/easyeda/drc-clean.png`.

---

## 6. Yang TIDAK boleh dilakukan (checklist merah)

- ❌ Menaruh jalur 220 V melewati area logika atau di bawah ESP32.
- ❌ Menyatukan `PE` dengan `GND`.
- ❌ Memberi fuse hanya di fase (harus fase **dan** netral).
- ❌ Menggambar footprint modul dari ingatan (wajib dari M3/M4/M5).
- ❌ Memesan PCB sebelum skematik dibekukan (12–14 Des) & diverifikasi pendamping.
- ❌ Memakai library "generic ESP32" yang pin-nya tidak cocok dengan 30-pin.

---

## 7. Alur kerja tim (2 device + Doni)

| Langkah | Siapa | Alat | Hasil |
|---|---|---|---|
| Ukur M1–M7 | Zidane | jangka sorong | `docs/casing-measure.md` terisi |
| Gambar skematik | Zidane | EasyEDA | `HEMS-SmartPlug` (2 sheet) |
| Review skematik | Doni / pendamping | EasyEDA share link | komentar di proyek |
| Setelah skematik OK | Zidane | EasyEDA | `Convert to PCB` |
| PCB layout | Zidane | EasyEDA | board 2-layer |
| Order | Zidane | JLCPCB (dari EasyEDA) | Gerber otomatis |

**Karena memakai cloud:** Doni tidak perlu install apa pun — cukup login EasyEDA. Ini alasan utama EasyEDA dipilih (bukan Proteus).

---

## 8. Output yang harus disimpan ke repo

| Berkas | Cara ambil | Tujuan |
|---|---|---|
| `schematic-preview.png` | `File > Export > PNG` per sheet | lampiran laporan |
| `schematic.pdf` | `Export > PDF` | lampiran + review dosen |
| `bom.csv` | `Export > BOM` | pembelian |
| `netlist.txt` | `Export > Netlist` | arsip |
| `gerber.zip` | `Fabrication > Generate` (nanti) | order PCB |
| `links.md` | manual | URL proyek + tanggal |

Simpan di: `hardware/easyeda/`.

---

## 9. Definisi "skematik selesai" (Definition of Done)

- [ ] 2 sheet ada dan lengkap sesuai §3 langkah 1–13
- [ ] Semua net memakai label sesuai §1 (tidak ada net kosong/`$1N`)
- [ ] Semua komponen terjumlah sesuai BOM (48 item → yang dipakai di board ±30 item)
- [ ] DRC bersih (0 error)
- [ ] Pinout ESP32 cocok dengan `plan.md §5.1`
- [ ] `PE` terpisah dari `GND`, dan PE tidak melewati relay/fuse
- [ ] Fuse ada di **fase dan netral**
- [ ] Footprint modul berasal dari hasil ukur (bukan library default)
- [ ] Export PNG/PDF/BOM sudah di `hardware/easyeda/`
- [ ] Di-review minimal 1 orang lain (Doni/pendamping)
- [ ] URL proyek dicatat di `docs/links.md`

---

## 10. Setelah skematik beku (12–14 Des)

1. `Convert to PCB` → atur ukuran board sesuai casing (hasil M1–M7).
2. Tempatkan **zona AC di satu sisi**, logika di sisi lain, dengan **slot isolasi** di antaranya.
3. Lebar jalur fase/netral ≥ 2 mm; tambahkan **via stitching** dekat jalur 220 V bila perlu.
4. DRC → cek visual 3D (`3D Preview`) → bandingkan dengan casing.
5. Baru pesan ke JLCPCB (pastikan spesifikasi: FR-4 1,6 mm, 1 oz, HASL).

---

## 11. Kalau EasyEDA Std terasa terbatas
| Masalah | Solusi |
|---|---|
| Library modul tidak lengkap | buat **symbol + footprint manual** (sudah diwajibkan untuk modul) |
| Aturan jarak tidak bisa per-region | buat **keep-out polygon** manual di area AC |
| Ingin simulasi lebih serius | pakai **CircuitLab** (`docs/circuitlab-3-sirkuit.md`) |

Semua isi EasyEDA hanya untuk **skematik & PCB**. Simulasi AC tetap di CircuitLab, simulasi firmware tetap di Wokwi.

