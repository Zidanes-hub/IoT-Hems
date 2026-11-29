# LEMBAR DIMENSI EXACT — Casing Smart Plug HEMS (desain FIX)

> **Sumber**: `smart_plug_hems_casing_satu_bodi_abu_abu_3d.html` (kode three.js milik Zidane).
> Semua angka diambil **langsung dari baris kode**, bukan perkiraan. **Jangan diubah** — ini desain yang sudah fix.
> Satuan: **milimeter (mm)**. Acuan koordinat: X = lebar (kiri→kanan), Y = tinggi (bawah→atas), Z = kedalaman (belakang→depan).
> Versi 1.0 · 29 Nov 2026

---

## 1. Envelope casing

| Parameter | Nilai | Asal kode |
|---|---|---|
| Lebar (X) | **233** | `CW=233` |
| Tinggi (Y) | **108** | `CH=108` |
| Kedalaman (Z) | **49,6** | `-26,0 … +23,6` (rangkaian extrude) |
| Radius sudut | **R10** | `CR=10` |
| Tebal dinding | **2,4** | `WT=2.4` |

### Pembagian kedalaman (Z) — penting untuk split base/lid
| Bagian | Rentang Z | Tebal |
|---|---|---|
| Pelat belakang (base) | **−26,0 → −23,6** | 2,4 |
| Dinding ring base | **−23,6 → −0,5** | 23,1 |
| Dinding ring lid | **−0,35 → +23,6** | 23,95 |
| Panel depan (lid) | **+23,6 → +26,0** | 2,4 |

> **Bidang split base/lid ≈ Z = −0,4 mm.** Di Fusion/SolidWorks: buat satu bodi 233×108×49,6 → `Shell` 2,4 mm → `Split` pada Z = −0,4.

---

## 2. Panel depan (muka, Z = +26)

| Fitur | Nilai | Posisi (X, Y) | Asal kode |
|---|---|---|---|
| **Bukaan soket** | **86,4 × 86,4**, radius **R5** | pusat **(+59,3 , 0)** | `rr(86.4,86.4,5,59.3,0)` |
| **Jendela OLED** | **30,4 × 15,3** | pusat **(−84,7 , +28,6)** | `rect(-99.9,20.95,-69.5,36.25)` → 30,4 × 15,3 |
| **Lubang LED 1** | **Ø3,4** | (−95,4 , 0) | `circ(-95.4,0,1.7)` |
| **Lubang LED 2** | **Ø3,4** | (−84,7 , 0) | `circ(-84.7,0,1.7)` |
| **Lubang LED 3** | **Ø3,4** | (−73,9 , 0) | `circ(-73.9,0,1.7)` |
| Kaca OLED (referensi) | 29,4 × 14,7 | (−84,7 , +28,6 , +23,65) | `scr` PlaneGeometry 29,4×14,7 |

**Catatan:** soket berada di **kanan**, OLED + LED di **kiri**. Ini tata letak yang sudah fix.

---

## 3. Sekat isolasi AC / LV

| Parameter | Nilai | Asal kode |
|---|---|---|
| Posisi sekat (X) | **+12** | `pa.position.set(12,0,-12.05)` |
| Tebal | **2,4** | `BoxGeometry(2.4, 103.2, 23.1)` |
| Panjang (Y) | **103,2** | idem |
| Tinggi (Z) di base | 23,1 (pusat Z −12,05) | idem |
| Tinggi (Z) di lid | 23,95 (pusat Z +11,6) | `pb` |

**Artinya:** zona AC = X dari **+12 → +116,5** (sisi soket); zona logika = X dari **−116,5 → +12** (sisi OLED).

---

## 4. PCB (di dalam, sumbu Z)

| Parameter | Nilai | Asal kode |
|---|---|---|
| Ukuran PCB | **112 × 84**, radius sudut **R2,5** | `rr(112,84,2.5)` |
| Tebal PCB | **1,6** | `ExtrudeGeometry depth 1.6` |
| Posisi Z PCB | **−18,6 → −17,0** | `pcb.position.z = zT − 1.6`, `zT = −17` |
| Notch PCB | 51,0 × 2,5 di (0,75) | `rect(-51,0.75,0.5,3.25)` |
| **Lubang pemasangan (4)** | Ø3,2 (standoff Ø2,5; sekrup Ø2,8) | `HOL = [-53,-39] [53,-39] [53,39] [-0.5,6]` |

---

## 5. Modul di atas PCB (referensi tata letak)

| Modul | Ukuran (X×Y×Z) | Posisi (X,Y,Z) | Asal kode |
|---|---|---|---|
| ESP32 DevKit (PCB modul) | 51,5 × 28,3 × 1,6 | (−26 , 25 , −7,7) | `box(51.5,28.3,1.6,…,zT+9.3)` |
| Header ESP32 (2 baris) | 47,5 × 2,54 × 8,5 | Y = 37,88 dan 12,12 | `box(47.5,2.54,8.5,…)` |
| Shield ESP-WROOM-32E | 18 × 25,5 × 3,1 | (−14,25 , 25 , −5,35) | `box(18,25.5,3.1,…)` |
| **PZEM-004T** | 74 × 31 × 1,6 | (−10 , −24,5 , −10,2) | `box(74,31,1.6,…,zT+6.8)` |
| Terminal PZEM | 40 × 2,54 × 6 | (−10 , −12 , −14) | `box(40,2.54,6,…,zT+3)` |
| **HLK-PM01** | 34 × 20 × 15 | (36 , 2 , −9,5) | `box(34,20,15,0x15233f,36,2,zT+7.5)` |
| Relay K1 | 14 × 20 × 10 | (19,5 , −24,5 , −4,4) | `box(14,20,10,0x2d8a47,…)` |

---

## 6. Detail lain

| Fitur | Nilai | Asal kode |
|---|---|---|
| Gland kabel (belakang) | Ø≈11–12, di X=0, Y≈−5 | `CylinderGeometry(3.8,6,14)` + `SphereGeometry(4.2)` |
| Torus penguat (belakang) | R5,5 / r1,2, di (12 , −38 , −13) | `TorusGeometry(5.5,1.2,12,24)` |
| Kabel + steker | digambar terpisah di X ≈ +131 → +214 | `boot` & `cap` |

---

## 7. Cara memindahkan ke Fusion 360 / SolidWorks (jujur & praktis)

**Yang TIDAK mungkin:** aku tidak bisa menghasilkan `.f3d` (Fusion) atau `.SLDPRT` (SolidWorks) — keduanya format biner proprietary, dan aku tidak bisa mengoperasikan GUI aplikasi desktop itu.

**Yang bisa (dan sudah disiapkan):**
1. Buka `http://127.0.0.1:8080/casing/index.html` → klik **⬇ STL (exact)** atau **⬇ OBJ (exact)**.
2. Di Fusion: `Insert → Insert Mesh` (STL) → **jangan langsung dicetak** (mesh hasil ekspor belum manifold, karena casing dibangun dari panel-panel terpisah).
3. Remodel parametrik pakai angka di §1–§6 (ini yang paling akurat, ±30 menit):
   - Sketch 233 × 108, fillet R10 → Extrude 49,6
   - **Shell** 2,4 mm
   - **Split** di Z = −0,4 (jadi bodi base + lid)
   - Potong bukaan soket 86,4×86,4 R5 di (59,3 , 0)
   - Potong jendela OLED 30,4×15,3 di (−84,7 , +28,6)
   - 3× lubang Ø3,4 di (−95,4 / −84,7 / −73,9 , 0)
   - Pelat sekat 2,4 × 103,2 di X = +12
   - 4 standoff Ø5 dengan lubang Ø3,2 di koordinat §4
4. Simpan sebagai **`HEMS-Casing-RevA`** di cloud (Fusion: `Save`; Onshape: dokumen otomatis).

**Alternatif yang lebih cocok dengan kebutuhan "online + tim":** Onshape (browser, kolaborasi real-time). Langkahnya sama, hanya tool-nya berbeda (`Extrude → Shell → Split → Cut`).

---

## 8. Peringatan
- Angka di atas berasal dari model **visual** three.js. Beberapa radius (mis. sudut PCB R2,5, sudut sock R5) adalah nilai yang dipakai untuk tampilan, **bukan hasil pengukuran fisik**.
- **Tetap wajib** mengukur barang asli (M1–M7 di `docs/casing-measure.md`) sebelum pesan cetak 3D / PCB.
