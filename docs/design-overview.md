# GAMBARAN BESAR DESAIN — Smart Plug HEMS

> **Status: konsep/fleksibel.** Dokumen ini sengaja dibuat **parametrik**: semua angka ditandai sebagai *asumsi* sampai diukur. Tujuannya memberi gambaran besar yang tidak perlu dibongkar saat casing/stopkontak berubah.
> Versi 1.0 · 29 Nov 2026 · Zidane & Doni (D3TK-48-GAB 01)

---

## 1. Prinsip desain (yang TIDAK berubah walau bentuk berubah)

| # | Prinsip | Konsekuensi desain |
|---|---|---|
| P1 | **Dua zona wajib terpisah**: 220 V (AC) dan 3,3/5 V (logika) | ada **sekat/barier** fisik; PCB diberi **slot isolasi**; jarak ≥ 5 mm |
| P2 | **Fuse adalah proteksi primer**, firmware sekunder | fuse holder tertutup di jalur fase **dan** netral |
| P3 | **PE (ground) tidak pernah diputus** | PE langsung dari steker ke soket + titik pembumian rangka |
| P4 | **Modul dalam soket, bukan disolder** | ESP32 & PZEM pakai header → mudah diganti saat uji |
| P5 | **Catu internal wajib** (bukan USB saat alat dipakai) | HLK-PM01/5M05 di zona AC, keluar 5 V ke zona logika |
| P6 | **Yang menyentuh 220 V harus bisa diinspeksi tanpa membongkar total** | penutup atas 4 sekrup, label IN/OUT |
| P7 | **Kalau ragu, pilih yang lebih longgar** | ruang ekstra 3–5 mm di setiap sisi PCB |

---

## 2. Blok sistem (fungsi, bukan bentuk)

```
                 ┌──────────── ZONA AC 220 V (berbahaya) ─────────────┐
STEKER IN ──PE───┤ PE ─────────────────────────────── PE ──────────────┼─► SOKET OUT
 (Schuko)  │     │                                                     │
           ├─L─►[F1 10A]─►[PZEM L]──┬─►[KONTAK RELAY 1]─►[TERM OUT L]───┤
           │                       │                                 │
           └─N─►[F2 10A]─►[PZEM N]─┘                                 │
                          [PZEM]─────────────────────►[TERM OUT N]─────┘
                             │
                    [MOV 14D471K] paralel
                             │
                   ┌─────────┴──────────── ZONA LOGIKA 5 V / 3,3 V ─────┐
                   │ [F3 1A] ─► [HLK-PM01 5V] ─► [ESP32 DevKit 30-pin]  │
                   │        UART2 16/17 (pembagi 10k/20k) ┘             │
                   │        I2C 21/22 ─► OLED 1,3"                      │
                   │        GPIO26 ─► driver ─► koil relay 5 V          │
                   │        GPIO25 ─► NPN ─► buzzer aktif               │
                   │        GPIO18/19 ─► LED WiFi / alarm               │
                   │        GPIO4 ─► tombol panel                       │
                   └────────────────────────────────────────────────────┘
```

---

## 3. Konsep mekanik (2 skenario, keduanya valid)

### 3.1 Skenario A — "kotak satu bodi" (model 3D yang sudah ada)
| Aspek | Nilai (asumsi) |
|---|---|
| Envelope | **233 × 108 × 49,6 mm** |
| PCB | 112 × 84 mm, 4 lubang M3 |
| Panel depan | jendela OLED 29,4 × 14,7 mm, 3 LED, soket Schneider di tengah |
| Sisi | gland kabel masuk, kisi buzzer, tombol |
| Kelebihan | ruang lega, mudah dirakit & diinspeksi, ada **sekat** AC/LV |

### 3.2 Skenario B — "ringkas / pass-through" (v4.1)
| Aspek | Nilai (asumsi) |
|---|---|
| Envelope | **±78 × 60 × 40 mm** |
| PCB | harus ≤ 70 × 52 mm → **didesain ulang**, kemungkinan 2 board (AC & logika) |
| Panel | soket Type F menempel depan, steker pendek di belakang |
| Kelebihan | ringkas, tampak seperti colokan jadi |
| Risiko | ruang isolasi sempit, sulit dirakit, sulit diinspeksi |

### 3.3 Yang menentukan pilihan
1. **Dimensi stopkontak** yang benar-benar dibeli (lebar × tinggi × kedalaman + jarak lubang baut).
2. **Cara memasang kabel**: gland + kabel (A) vs steker menempel (B).
3. Kemampuan cetak 3D / ketersediaan kotak ABS jadi.

> **Penting:** model 3D HTML sekarang adalah **visual**, bukan CAD parametrik. Untuk mengubah dimensi atau mencetak, model harus **digambar ulang di Onshape** (cloud, kolaboratif) memakai parameter hasil ukur.

---

## 4. Parameter yang HARUS diukur sebelum menggambar CAD/PCB

| # | Yang diukur | Alat | Dipakai untuk |
|---|---|---|---|
| **M1** | Stopkontak Schneider: panjang, lebar, tebal, kedalaman dari muka doos | jangka sorong | bukaan panel |
| **M2** | Jarak antar-lubang baut stopkontak | jangka sorong | posisi lubang di casing/PCB |
| **M3** | ESP32 DevKit: panjang, lebar, jarak baris header | jangka sorong | footprint PCB |
| **M4** | PZEM-004T: panjang, lebar, tinggi, posisi terminal | jangka sorong | footprint + clearance 220 V |
| **M5** | HLK-PM01 (34 × 20 × 15 mm — verifikasi) | jangka sorong | clearance jalur 220 V |
| **M6** | Diameter kabel input | jangka sorong | ukuran cable gland (PG11 ≈ 10–14 mm) |
| **M7** | Tebal dinding casing & tinggi sekat | penggaris | slot isolasi PCB |

Semua hasil → `docs/casing-measure.md` (tabel M1–M7 + foto sketsa tangan).

---

## 5. Susunan panel (fleksibel)

| Elemen panel | Prioritas | Boleh digeser? |
|---|---|---|
| Soket AC keluar | **wajib, tetap** | tidak (ditentukan stopkontak) |
| OLED 1,3" | tinggi | ya (kiri/tengah/atas) |
| Tombol | tinggi | ya |
| 3 LED | sedang | ya |
| Buzzer (kisi) | sedang | ya |
| Gland kabel | **wajib** | ya, tapi harus segaris dengan terminal |
| Label IN/OUT + peringatan 220 V | **wajib** | tidak (keselamatan) |

---

## 6. Urutan perakitan (Rencana B, tanpa PCB)

1. **Board logika** di perfboard: ESP32 (header), pembagi tegangan, NPN driver, LED, buzzer, tombol.
2. **Uji tanpa 220 V**: OLED menyala, tombol bekerja, relay klik, firmware v3 jalan.
3. **Board AC**: fuse holder, MOV, terminal, relay, jalur PE diteruskan.
4. **Uji kontinuitas** dengan multimeter sebelum diberi daya.
5. **Pasang di casing**, kabel lewat gland, semua sambungan pakai ferrule.
6. **Uji 220 V beban kecil** (lampu 5 W) dengan pendamping — sesuai `docs/checklist-safety-ac.md`.
7. **Ukur dengan watt meter** → bandingkan dengan PZEM (data validasi laporan).

---

## 7. Peta dampak perubahan (kenapa desain ini "tahan perubahan")

| Keputusan berubah | Yang digambar ulang | Yang TIDAK berubah |
|---|---|---|
| Stopkontak diganti tipe/ukuran | bukaan panel + posisi sekrup | rangkaian elektronik |
| Casing diperkecil (A → B) | PCB (ukuran & tata letak), jalur kabel | pinout, firmware, skematik logika |
| PZEM versi 100 A | footprint PZEM + ruang CT | pinout UART, firmware |
| Ganti OLED 0,96" | jendela panel + library firmware | skematik I2C |
| Tambah sensor (mis. DHT22) | panel + 1 pin | struktur firmware (tambah task) |

Intinya: **elektronik & firmware diisolasi dari bentuk mekanik**, sehingga perubahan casing tidak merusak pekerjaan lain.

---

## 8. Yang belum diputuskan (jangan digambar dulu)

| # | Terbuka | Penunggu |
|---|---|---|
| O1 | Skenario A (233 mm) vs B (78 mm) | hasil ukur **M1/M2** |
| O4 | Chip OLED: SH1106 vs SSD1306 | barang datang |
| O5 | Watt nyata 4 perangkat uji | pengukuran |
| O6 | Nama pendamping uji 220 V | konfirmasi dosen/teman |

---

## 9. Langkah setelah pengukuran

1. Isi `docs/casing-measure.md` (M1–M7).
2. Gambar casing di **Onshape** dengan parameter tersebut → dokumen publik (Free plan).
3. Baru setelah itu: footprint PCB di **EasyEDA** (bukan sebaliknya).
4. Simulasi AC paralel di **CircuitLab** (C1–C3) — tidak menunggu casing.

*Dokumen ini akan diperbarui setelah M1–M7 terisi.*

