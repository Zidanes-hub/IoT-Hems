# FORMULIR PENGUKURAN CASING (M1–M7)

> **Cara pakai:** cetak/ buka di HP, isi angka dengan **jangka sorong** (bukan penggaris) untuk M1–M6.
> Semua nilai dalam **mm**. Setelah terisi → foto formulir + sketsa → simpan di `docs/photos/`.
> Dokumen ini yang menjadi **dasar menggambar casing di Onshape** dan **footprint PCB di EasyEDA**.
> Versi 1.0 · 29 Nov 2026

---

## 0. Alat yang disiapkan
- [ ] Jangka sorong (digital lebih baik)
- [ ] Stopkontak Schneider + doos (sudah dibeli?)
- [ ] ESP32 DevKit 30-pin
- [ ] PZEM-004T (setelah datang)
- [ ] HLK-PM01 (setelah datang)
- [ ] Kabel input (yang akan dipakai)
- [ ] Kertas + pensil untuk sketsa, HP untuk foto

---

## 1. Tabel pengukuran

### M1 — Stopkontak Schneider (paling penting)
| Kode | Yang diukur | Nilai (mm) | Catatan |
|---|---|---|---|
| **M1a** | Panjang luar muka stopkontak | _______ | sisi terpanjang |
| **M1b** | Lebar luar muka stopkontak | _______ | sisi pendek |
| **M1c** | Tebal total (muka → ujung belakang) | _______ | termasuk terminal |
| **M1d** | Kedalaman bodi di dalam doos | _______ | dari bibir doos ke belakang |
| **M1e** | Diameter lubang sekrup muka | _______ | biasanya ±4 mm |
| **M1f** | Tipe soket | ☐ Type F (Schuko) ☐ Type C | lihat lubang ground |
| **M1g** | Rating tertulis | _______ A / _______ V | di bodi/belakang |

### M2 — Posisi lubang baut stopkontak
| Kode | Yang diukur | Nilai (mm) | Catatan |
|---|---|---|---|
| **M2a** | Jarak horizontal antar-lubang sekrup | _______ | center-to-center |
| **M2b** | Jarak vertikal antar-lubang sekrup | _______ | center-to-center |
| **M2c** | Jarak diagonal (cek kesejajaran) | _______ | harus konsisten dengan M2a/M2b |

### M3 — ESP32 DevKit 30-pin
| Kode | Yang diukur | Nilai (mm) | Catatan |
|---|---|---|---|
| **M3a** | Panjang board | _______ | biasanya ±51,5 |
| **M3b** | Lebar board | _______ | biasanya ±28,3 |
| **M3c** | Jarak baris header (kiri ↔ kanan) | _______ | biasanya 22,86 (0,9") |
| **M3d** | Jarak ujung pin 1 ke pin terakhir (per baris) | _______ | biasanya 35,56 (14×2,54) |
| **M3e** | Pitch pin (verifikasi) | _______ | harus 2,54 |
| **M3f** | Tebal PCB modul | _______ | ±1,6 |
| **M3g** | Posisi USB | ☐ ujung ☐ samping | menentukan arah bukaan |
| **M3h** | Tulisan modul | WROOM-32 / WROVER / lainnya: _______ | **wajib WROOM-32** |

### M4 — PZEM-004T (setelah barang datang)
| Kode | Yang diukur | Nilai (mm) | Catatan |
|---|---|---|---|
| **M4a** | Panjang board | _______ | ±85 (10 A) |
| **M4b** | Lebar board | _______ | ±37 |
| **M4c** | Tinggi total (dengan terminal) | _______ | menentukan tinggi casing |
| **M4d** | Jarak lubang sekrup ke tepi | _______ | 4 lubang |
| **M4e** | Jarak antar-lubang sekrup | _______ | horizontal & vertikal |
| **M4f** | Posisi terminal AC (dari tepi kiri) | _______ | untuk clearance 220 V |

### M5 — HLK-PM01
| Kode | Yang diukur | Nilai (mm) | Catatan |
|---|---|---|---|
| **M5a** | Panjang | _______ | spesifikasi 34 |
| **M5b** | Lebar | _______ | spesifikasi 20 |
| **M5c** | Tinggi | _______ | spesifikasi 15 |
| **M5d** | Posisi pin AC (L/N) | _______ | jarak antar pin |
| **M5e** | Posisi pin DC (+/–) | _______ | jarak antar pin |

### M6 — Kabel & gland
| Kode | Yang diukur | Nilai (mm) | Catatan |
|---|---|---|---|
| **M6a** | Diameter luar kabel input | _______ | 3 inti 1,0–1,5 mm² |
| **M6b** | Diameter lubang gland terpasang | _______ | PG11 ≈ 10–14 |

### M7 — Casing rencana
| Kode | Yang diukur / ditetapkan | Nilai (mm) | Catatan |
|---|---|---|---|
| **M7a** | Tebal dinding rencana | _______ | usul 2,4 |
| **M7b** | Tinggi sekat AC/LV rencana | _______ | usul ≥ 20 |
| **M7c** | Jarak PCB ke dinding | _______ | usul ≥ 3 |

---

## 2. Sketsa (foto hasil gambar tangan ke `docs/photos/`)

### 2.1 Muka stopkontak (tampak depan)
```
        M1a  (panjang luar)
   ┌───────────────────────────┐
   │  ○                     ○  │   ○ = lubang sekrup (M1e, M2a, M2b)
   │        ┌───────────┐      │
   │        │  SOKET    │      │   M1b (lebar luar)
   │        └───────────┘      │
   │  ○                     ○  │
   └───────────────────────────┘
                 M2a
```

### 2.2 ESP32 DevKit (tampak atas)
```
   ┌──────────────────────────────┐  M3b (lebar)
   │ o o o o o o o o o o o o o o o │
   │                              │  M3c (jarak baris header)
   │         [modul WROOM]        │
   │                              │
   │ o o o o o o o o o o o o o o o │
   └──────────────────────────────┘
              M3a (panjang)
   |←── M3d (pin1 → pin15) ──→|
```

### 2.3 Susunan di dalam casing (tampak atas, isi setelah ukur)
```
   ┌──────────────────────────────────────────────┐
   │  [F1] [F2]        ZONA AC 220 V              │
   │  ┌────────┐   ┌──────────┐   ┌───────────┐   │
   │  │ HLK    │   │  PZEM    │   │  RELAY    │   │
   │  └────────┘   └──────────┘   └───────────┘   │
   │ ───────────── SEKAT (M7b) ────────────────── │
   │  ┌────────────────┐   [MOV]                  │
   │  │   ESP32        │        ZONA LOGIKA       │
   │  └────────────────┘                          │
   │  [OLED][tombol][LED][buzzer]                 │
   └──────────────────────────────────────────────┘
        ↑ gland kabel (M6)            ↓ ke soket (M1)
```

---

## 3. Aturan keputusan O1 (setelah M1–M5 terisi)

Hitung kebutuhan ruang minimum:

```
Lebar casing minimum  = M4a (PZEM panjang) + margin 10 mm
                        (PZEM paling panjang di zona AC)
Tinggi casing minimum = M1d (kedalaman stopkontak) + M4c (tinggi PZEM) + 6 mm
Panjang casing minimum = M3a (ESP32) + M1a (stopkontak) + 20 mm
```

| Jika hasil | Keputusan |
|---|---|
| Semua muat di **78 × 60 × 40 mm** | **Skenario B** (ringkas) memungkinkan → PCB 2 board |
| Ada satu dimensi **> batas** | **Skenario A** (kotak satu bodi 233 × 108 × 49,6 mm) |

**Perkiraan awal (sebelum ukur):** PZEM ±85 mm saja sudah > 78 mm → **Skenario B hampir pasti tidak mungkin** dengan PZEM versi board panjang. Jadi default = **Skenario A**, kecuali PZEM yang dibeli versi ringkas.

---

## 4. Setelah formulir terisi

1. [ ] Foto formulir + sketsa → `docs/photos/`
2. [ ] Update tabel di atas dengan angka asli
3. [ ] Tetapkan O1 (A atau B) di `plan.md §2.1`
4. [ ] Gambar casing di **Onshape** memakai M1–M7
5. [ ] Baru footprint PCB di **EasyEDA** (M3 & M4 jadi acuan)
6. [ ] Catat di `docs/links.md` URL dokumen Onshape

> **Jangan** menggambar casing/PCB sebelum M1–M4 terisi. Semua pekerjaan sesudahnya bergantung pada 4 angka itu.

