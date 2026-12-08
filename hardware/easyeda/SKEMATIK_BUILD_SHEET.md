# SKEMATIK BUILD SHEET — EasyEDA Std (langkah + tabel sambungan)

> **Cara pakai:** buka `easyeda.com/editor` → ikuti urutan di bawah dari atas ke bawah.
> Tabel sambungan di §3 bisa ditiru langsung: **1 baris = 1 kabel**.
> Acuan: `docs/claude-rule/03_HARDWARE_PINOUT_BOM.md`, `02_KESELAMATAN_AC.md`, `proteus/netlist.csv`.
> Versi 1.0 · 30 Nov 2026

---

## 0. Persiapan (2 menit)

| Langkah | Isi |
|---|---|
| 1 | `File → New → Project` → nama **`HEMS-SmartPlug`** |
| 2 | `File → New → Schematic` → nama sheet **`01_LOGIC_LV`** |
| 3 | `File → New → Schematic` lagi → nama sheet **`02_POWER_AC`** |
| 4 | Pastikan satuan **mm**; grid **1 mm** (tekan `G` untuk ganti grid) |
| 5 | `Share` → undang akun Doni → salin URL ke `docs/links.md` |

> **Aturan emas:** sheet `02_POWER_AC` **tidak boleh** berisi jalur logika, dan sebaliknya.

---

## 1. Daftar komponen + kata kunci pencarian

Cari lewat panel **Place → Find** (EasyEDA Std memakai library LCSC).

| Ref | Komponen | Kata kunci pencarian | Footprint | Qty |
|---|---|---|---|---|
| U1 | ESP32 DevKit 30-pin | `HDR-F-2.54_1x15` (2 buah) atau cari `ESP32 DevKit` | 2× header 1×15 | 1 set |
| DS1 | OLED 1,3" I2C | `OLED` / `SSD1306` / `HDR-F-2.54_1x4` | header 1×4 | 1 |
| U2 | PZEM-004T v3 | tidak ada → `HDR-F-2.54_1x4` (TTL) + `Terminal Block 5.08 2P` (AC) | 2 blok | 1 set |
| PS1 | HLK-PM01 5 V | `HLK-PM01` (bila ada) → jika tidak: `Terminal Block 5.08 2P` ×2 | 2 blok | 1 |
| K1 | Relay modul 1 kanal | `Relay 5V` / `SRD-05VDC-SL-C` | header 1×5 / terminal 3P | 1 |
| Q1, Q2 | NPN 2N2222 / BC547 | `2N2222` / `BC547` | TO-92 | 2 |
| D1, D2 | Dioda 1N4007 | `1N4007` | DO-41 / M7 | 2 |
| D3 | Schottky 1N5819 | `1N5819` | DO-41 | 1 |
| F1, F2, F3 | Fuse holder 5×20 | `Fuse Holder 5x20` | THT | 3 |
| RV1 | MOV 14D471K | `Varistor` / `MOV` | THT 14 mm | 1 |
| R1–R3 | Resistor 330 Ω | `RES 330R` | 0603 / THT | 3 |
| R4, R5 | Resistor 1 kΩ | `RES 1K` | 0603 | 2 |
| R6 | Resistor 10 kΩ | `RES 10K` | 0603 | 1 |
| R7 | Resistor 20 kΩ | `RES 20K` | 0603 | 1 |
| LED1–3 | LED 5 mm (merah/biru/hijau) | `LED` (pilih warna) | THT 5 mm | 3 |
| SW1 | Tombol tekan | `SW-PUSH` / `Tactile` | THT | 1 |
| BZ1 | Buzzer aktif 5 V | `Buzzer` | THT | 1 |
| J1 | Terminal IN 3 kutub | `Terminal Block 5.08 3P` | THT | 1 |
| J2 | Terminal OUT 3 kutub | `Terminal Block 5.08 3P` | THT | 1 |
| J3 | Header PZEM TTL 1×4 | `HDR-F-2.54_1x4` | THT | 1 |

> Angka **LCSC C-code** sengaja tidak kutaruh (belum kuverifikasi harga/stok).
> Saat memilih part, lihat kolom **LCSC** di EasyEDA lalu catat C-code-nya ke BOM.

---

## 2. Urutan menggambar (LOGIC_LV dulu, AC terakhir)

| # | Sheet | Yang dikerjakan | Cek cepat |
|---|---|---|---|
| 1 | 01_LOGIC_LV | Letakkan **U1 ESP32** (2 header), beri label pin GPIO | pin 1 ditandai |
| 2 | 01_LOGIC_LV | **DS1 OLED**: `VCC GND SCL SDA` | 4 pin |
| 3 | 01_LOGIC_LV | **SW1** tombol: sisi 1 ke `BTN`, sisi 2 ke `GND` | — |
| 4 | 01_LOGIC_LV | **LED1-3** + R1-R3 (330 Ω) | R ke anode, katode ke GND |
| 5 | 01_LOGIC_LV | **Driver relay**: `RELAY_IN` → R4(1k) → Q1.B; Q1.E→GND; Q1.C→`K1_CTRL`; D2 paralel koil | arah dioda benar |
| 6 | 01_LOGIC_LV | **Driver buzzer**: `BUZZ` → R5(1k) → Q2.B; Q2.E→GND; Q2.C→BZ1(−); BZ1(+)→`+5V` | — |
| 7 | 01_LOGIC_LV | **Pembagi PZEM**: `PZEM_TX` → R6(10k) → node `PZEM_RX_33` → R7(20k) → GND | 5 V → 3,3 V |
| 8 | 01_LOGIC_LV | **J3 header PZEM**: `+5V GND TX RX` | cocokkan silkscreen modul |
| 9 | 01_LOGIC_LV | **D3 (1N5819)**: `PS1.+5V` → D3.A; D3.K → rel `+5V` | OR-ing USB |
| 10 | 02_POWER_AC | **PS1 HLK**: `AC_L_F`/`AC_N_F` masuk; `+5V`/`GND` keluar | — |
| 11 | 02_POWER_AC | **F1, F2, RV1, PZEM AC, K1 kontak, J1/J2, PE** (lihat §3.2) | PE lurus |
| 12 | Keduanya | `Design → Annotate` → **Check DRC** | 0 error |

---

## 3. Tabel sambungan (1 baris = 1 kabel)

### 3.1 Sheet `01_LOGIC_LV`

| Net | Dari (ref.pin) | Ke (ref.pin) | Catatan |
|---|---|---|---|
| `PS_5V` | PS1.+Vo | D3.A | keluaran HLK |
| `+5V` | D3.K | U1.5V, K1.VCC, J3.5V, BZ1.+ | rel 5 V sesudah Schottky |
| `+3V3` | U1.3V3 | DS1.VCC | OLED |
| `GND` | PS1.-Vo | U1.GND, DS1.GND, K1.GND, J3.GND, Q1.E, Q2.E, R7.2, SW1.2, LED1.K, LED2.K, LED3.K | ground bersama |
| `I2C_SDA` | U1.GPIO21 | DS1.SDA | — |
| `I2C_SCL` | U1.GPIO22 | DS1.SCL | — |
| `RELAY_IN` | U1.GPIO26 | R4.1 | — |
| `RELAY_DRV` | R4.2 | Q1.B | — |
| `K1_CTRL` | Q1.C | K1.IN | koil/optocoupler modul |
| `FLYBACK_A` | D2.A | Q1.C | anoda ke kolektor |
| `FLYBACK_K` | D2.K | `+5V` | katoda ke +5 V |
| `BUZZ` | U1.GPIO25 | R5.1 | — |
| `BUZZ_DRV` | R5.2 | Q2.B | — |
| `BUZ_NEG` | Q2.C | BZ1.− | — |
| `LED_WIFI` | U1.GPIO18 | R1.1 | biru |
| `LED_ALARM` | U1.GPIO19 | R2.1 | merah |
| `LED_PWR` | `+3V3` | R3.1 | hijau, selalu nyala |
| `LED1_A` | R1.2 | LED1.A | — |
| `LED2_A` | R2.2 | LED2.A | — |
| `LED3_A` | R3.2 | LED3.A | — |
| `BTN` | U1.GPIO4 | SW1.1 | pull-up internal |
| `PZEM_TX` | J3.TX | R6.1 | keluaran 5 V dari modul |
| `PZEM_RX_33` | R6.2 | U1.GPIO16, R7.1 | node pembagi |
| `PZEM_RX_33` | R7.2 | `GND` | — |
| `PZEM_RX` | U1.GPIO17 | J3.RX | 3,3 V → 5 V |

### 3.2 Sheet `02_POWER_AC` — **hanya setelah §3.1 selesai**

| Net | Dari | Ke | Catatan |
|---|---|---|---|
| `AC_L_IN` | J1.L | F1.1 | fase masuk |
| `AC_L_F` | F1.2 | PZEM.L_IN, RV1.1, PS1.AC_L | sesudah fuse fase |
| `AC_N_IN` | J1.N | F2.1 | netral masuk |
| `AC_N_F` | F2.2 | PZEM.N_IN, RV1.2, PS1.AC_N | **fuse di netral wajib** |
| `AC_L_LOAD` | PZEM.L_OUT \* | K1.COM | \* lihat catatan |
| `K1_OUT_L` | K1.NO | J2.L | keluaran fase |
| `AC_N_LOAD` | PZEM.N_OUT \* | J2.N | keluaran netral |
| `PE` | J1.PE | J2.PE | **lurus, tanpa komponen** |

> **\* PENTING — PZEM-004T v3:** modul ini umumnya hanya punya terminal **L dan N** (bukan L_IN/L_OUT terpisah).
> Sambungan benar: **mains L → terminal L modul → beban L** (modul seri di jalur L), dan **N langsung** ke beban.
> **Ikuti silkscreen modul saat barang datang** → status `[VERIFIKASI]`.
> Bila modul hanya 2 terminal: hapus simbol `L_OUT`/`N_OUT`, sambungkan beban ke terminal yang sama.

### 3.3 Jangan digambar di PCB
- **Wago / sambungan kabel**, **PE ke rangka**, dan **steker** → dirakit di kabel, bukan di PCB.
- MOV & fuse **boleh di PCB**, tetapi wajib di zona AC, jarak ≥ 5 mm dari jalur logika.

---

## 4. Definisi "skematik selesai" (sebelum lanjut PCB)

- [ ] Dua sheet ada, isi sesuai §2 langkah 1–12
- [ ] Tidak ada net menggantung; semua memakai **netlabel** sesuai §3
- [ ] `PE` terpisah dari `GND` dan **tidak** melewati relay/fuse
- [ ] Fuse ada di **fase dan netral**
- [ ] DRC **0 error**
- [ ] Footprint modul memakai hasil ukur (M3/M4/M5), bukan default library
- [ ] `Design → Annotate` sudah dijalankan (R1..Rn, C1..Cn rapi)
- [ ] Export `schematic.pdf` + `bom.csv` → simpan di `hardware/easyeda/`
- [ ] URL proyek dicatat di `docs/links.md`

---

## 5. Lanjut ke PCB

Setelah §4 selesai: `Design → Convert to PCB` (atau `Convert Project to PCB`).
Panduan tata letak, zona, lebar jalur, dan DRC ada di **`PCB_FLOORPLAN.md`**.

