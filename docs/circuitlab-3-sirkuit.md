# PAKET 3 SIRKUIT SIMULASI AC — CircuitLab

> **Tujuan:** membuktikan perilaku sisi 220 V **secara nyata** (bukan hanya digital), dengan bukti yang bisa dimasukkan ke laporan.
> **Alat:** [circuitlab.com](https://www.circuitlab.com) — browser, gratis, bisa dibagi lewat URL unik.
> **Aturan:** satu sirkuit = satu berkas = satu URL. Simpan semua URL di `docs/links.md`.
> Versi 1.0 · 29 Nov 2026

---

## 0. Persiapan (10 menit, sekali saja)

1. Daftar akun gratis di circuitlab.com (pakai email kampus).
2. Buat **3 circuit**, beri nama persis:
   - `HEMS-C1-driver-relay`
   - `HEMS-C2-fuse-mov`
   - `HEMS-C3-beban-ac`
3. Klik **Share** → salin URL → tempel ke `docs/links.md` (kolom: nama, URL, tanggal, status).
4. Kalau komponen tidak ada (mis. varistor), pakai komponen pengganti yang ditulis di tiap sirkuit.

> **Catatan jujur untuk laporan:** "Simulasi memakai model ideal/komunitas. Hasil simulasi tidak menggantikan pengukuran alat sebenarnya; ia dipakai untuk memverifikasi nilai komponen dan memahami perilaku transien."

---

## C1 — Driver Relay (paling cepat, kerjakan pertama)

**Yang dibuktikan:** transistor NPN bekerja sebagai saklar, arus koil cukup, dioda flyback menahan spike induktif.

### Komponen
| Ref | Komponen | Nilai | Catatan |
|---|---|---|---|
| V1 | Voltage source (pulsa) | `PULSE(0 3.3 1m 1u 1u 5m 10m)` | mensimulasikan GPIO26 |
| V2 | DC supply | **5 V** | catu koil relay |
| R1 | Resistor | **1 kΩ** | pembatas arus basis |
| Q1 | NPN 2N2222 | — | Vce(sat) ≈ 0,2–0,4 V |
| L1 | Induktor | **100 mH** | model induktansi koil relay |
| R2 | Resistor | **70 Ω** | tahanan koil 5 V/70 mA |
| D1 | Dioda 1N4007 | — | flyback: **katoda ke +5 V**, anoda ke kolektor |

### Skema
```
        +5V ──────┬──────────────┬─────────
                  │              │
                 [R2 70Ω]        │  (katoda D1 ke +5V)
                  │              │
                 [L1 100mH]      │
                  │              │
   GPIO ──[R1 1k]─┤ C            │
                  │  Q1 (NPN)    │
                 B│              │
                  ├──────────────┴──► D1 (anoda) ──► kolektor
                 E│
                 GND
```
*(Gambar di CircuitLab: V1 → R1 → basis Q1; kolektor → L1 → R2 → +5V; D1 paralel dengan L1+R2.)*

### Setting analisis
| Parameter | Nilai |
|---|---|
| Analisis | **Transient (Time Domain)** |
| Stop time | **20 ms** |
| Time step | 1 µs |
| Probe | `I(L1)` arus koil, `V(C)` tegangan kolektor (nama net disesuaikan) |

### Target hasil
| Besaran | Target | Kenapa penting |
|---|---|---|
| Arus basis `Ib` | ±2,6 mA | (3,3 − 0,7)/1 kΩ |
| Arus koil `Ic` | **±65–70 mA** | harus ≥ arus pick-up relay |
| `Vce` saat ON | **< 0,4 V** | transistor jenuh, tidak panas |
| Forced beta `Ic/Ib` | ±25–27 | aman (< 10 = terlalu dipaksa) |
| Spike tanpa D1 | bisa **−20 s/d −200 V** | alasan dioda flyback wajib |
| Spike dengan D1 | **≈ −5,7 V** | terbukti terklip |

### Eksperimen pembanding (untuk laporan)
1. Jalankan **dengan** D1 → catat spike.
2. Hapus D1 → jalankan ulang → catat spike.
3. Tulis: *"tanpa dioda flyback, tegangan kolektor mencapai ±X V; dengan 1N4007 turun menjadi ±5,7 V."*

---

## C2 — Proteksi: Fuse + MOV pada 220 V

**Yang dibuktikan:** arus normal tiap beban, fuse tidak putus pada beban sah, fuse putus pada arus lebih, MOV membatasi tegangan lebih.

### Komponen
| Ref | Komponen | Nilai | Catatan |
|---|---|---|---|
| V1 | AC source | `SIN(0 311 50)` | 311 V puncak = **220 Vrms**, 50 Hz |
| F1 | Fuse | **10 A** | jika tidak ada elemen fuse → pakai R 10 mΩ sebagai shunt ukur arus, keputusan putus dihitung manual |
| RV1 | MOV 14D471K | — | jika tidak ada → **pengganti**: 2 zener back-to-back 300 V (sebutkan sebagai penyederhanaan) |
| RL | Resistor beban | **9,68 kΩ** (5 W) lalu **32,3 Ω** (1500 W) | R = V²/P |
| Rg | Resistor (uji overcurrent) | **20 Ω** | ±2.420 W → 11 A |

### Setting analisis
| Parameter | Nilai |
|---|---|
| Analisis | **Transient** |
| Stop time | 200 ms |
| Time step | 10 µs |
| Probe | `I(F1)`, `V(RL)`, `V(RV1)` |

### Target hasil
| Kasus | Arus RMS harapan | Fuse 10 A |
|---|---|---|
| Lampu 5 W (9,68 kΩ) | **±22,7 mA** | aman (jauh di bawah) |
| Beban 1500 W (32,3 Ω) | **±6,8 A** | aman (68% rating) |
| Beban 20 Ω (uji lebih) | **±11 A** | **harus putus** |

Interpretasi yang ditulis di laporan:
> "Beban sah maksimum 10 A (±2.200 W) sudah mendekati rating fuse, karena itu PZEM versi 10 A menjadi pembatas alami perangkat ini."

### Catatan MOV
MOV 14D471K memiliki tegangan varistor ±470 V. Uji: naikkan amplitudo sumber ke 400 V puncak → amati arus MOV naik tajam (clamping). Tulis hasilnya sebagai bukti kualitatif, bukan kuantitatif.

---

## C3 — Beban AC + Kontak Relay (arus nyata & inrush)

**Yang dibuktikan:** arus nyata tiap perangkat uji + **arus lonjakan (inrush)** saat kontak menutup. Ini dasar kenapa trip harus **bertunda**.

### Komponen
| Ref | Komponen | Nilai | Catatan |
|---|---|---|---|
| V1 | AC source | `SIN(0 311 50)` | 220 Vrms |
| SW1 | Voltage-controlled switch | dikendalikan `PULSE(0 1 20m 1u 1u 100m 200m)` | mensimulasikan kontak relay menutup di t=20 ms |
| Rs | Resistor shunt | **0,1 Ω** | untuk mengukur arus |
| RL1 | Lampu 5 W | **9,68 kΩ** | beban 1 |
| RL2 | Charger HP model sederhana | bridge + C 47 µF + R 1,4 kΩ | beban 2 (SMPS, ada inrush) |
| RL3 | Kipas ±15 W | **3,2 kΩ** | beban 3 |

### Setting analisis
| Parameter | Nilai |
|---|---|
| Analisis | **Transient** |
| Stop time | 100 ms |
| Time step | 1 µs (perlu halus untuk melihat inrush) |
| Probe | `I(Rs)` |

### Target hasil
| Beban | Arus tunak (harapan) | Inrush (harapan) |
|---|---|---|
| Lampu 5 W | ±23 mA | ±0,1–0,2 A (filamen dingin) |
| Charger HP ±10 W (SMPS) | ±45 mA | **±1–5 A selama < 10 ms** |
| Kipas 15 W | ±68 mA | ±0,3–0,5 A |

### Kesimpulan yang harus ditulis
> "Beban SMPS menarik arus lonjakan beberapa ampere selama beberapa milidetik. Karena itu logika overcurrent **tidak boleh** trip instan — dipakai `trip_a` 10 A dengan penundaan `trip_ms` (200–500 ms). Fuse 10 A tetap proteksi primer untuk gangguan nyata."

---

## Checklist penyelesaian

- [ ] C1 dibuat → hasil spike dengan/tanpa D1 dicatat
- [ ] C2 dibuat → 3 kasus beban dijalankan
- [ ] C3 dibuat → inrush 3 beban dicatat
- [ ] URL ketiga sirkuit disimpan di `docs/links.md`
- [ ] Screenshot plot disimpan di `hardware/circuitlab/`
- [ ] Angka hasil dimasukkan ke tabel "Target vs Hasil" di laporan
- [ ] Kalimat disclaimer simulasi ditulis di laporan (jangan mengklaim akurasi PZEM dari simulasi)

## Kalau komponen tidak tersedia di CircuitLab
| Butuh | Pengganti | Catatan yang ditulis di laporan |
|---|---|---|
| Fuse | resistor 10 mΩ + hitung I | "fuse dimodelkan sebagai shunt, waktu putus dihitung dari I²t datasheet" |
| MOV / varistor | 2 zener back-to-back | "penyederhanaan; perilaku clamping bersifat kualitatif" |
| Relay coil | R + L seri | "model koil 70 Ω + 100 mH" |
| SMPS charger | bridge + C + R | "model sederhana, bukan model adaptor sebenarnya" |

