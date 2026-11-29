# BRIEF — Menggambar Skematik di Proteus (malam ini)

> Target: **satu halaman skematik** untuk smart plug HEMS, bisa disimulasikan sebagian.
> Lingkungan: **Proteus 8.17 SP5 Demonstration** (`C:\Program Files (x86)\Labcenter Electronics\Proteus 8 Demonstration`).
> Pembagian peran: **aku tidak bisa membuka GUI Proteus** — aku menyiapkan tabel & urutan, kamu yang menggambar.

---

## 0. Tiga cek wajib sebelum mulai (3–5 menit)

| # | Cek | Cara | Kalau GAGAL |
|---|---|---|---|
| 1 | **Bisa menyimpan desain?** | `New Project` → gambar 1 resistor → `File > Save As` | Versi Demo membatasi penyimpanan → pindahkan penggambaran ke **EasyEDA/KiCad**, Proteus hanya untuk simulasi cepat |
| 2 | **Ada ESP32 di Pick Devices?** | Ketik `ESP32` | Hasil verifikasi: **hanya ESP32-S3 (MicroPython)**. Untuk ESP32 DevKit 30-pin: **tidak ada** → pakai sumber pulsa digital / generator sebagai pengganti GPIO |
| 3 | **Library PZEM dari GitHub** | Buka repo-nya, baca README: pin apa, apakah mengirim balasan UART atau nilai tetap | Kalau tidak ada/berbayar: pakai blok pengganti (AC source + Voltmeter + Ammeter) |

> Catatan hasil pencarian: GitHub API `pzem+proteus` = **0 repo**. Library Arduino PZEM (mis. `mandulaj/PZEM-004T-v30`) **bukan** model Proteus. Minta link persisnya kalau memang ada.

**Komponen yang sudah dipastikan ADA di library lokal** (nama library asli):

| Kebutuhan | Part | Library |
|---|---|---|
| Sumber AC 220 V | `ALTERNATOR` | ACTIVE.LIB |
| Sekering | `FUSE` | DEVICE.LIB / ACTIVE.LIB |
| Transistor driver | `2N2222`, `BC547` | BIPOLAR.LIB / ZETEX.LIB |
| Dioda flyback / 1N5819 | `1N4007`, `1N5819` | DIODE.LIB |
| MOV | `VARISTOR` | EPCOS.LIB / DEVICE.LIB |
| Relay | `RELAY` (SPDT/DPDT) | RELAYS.LIB |
| Beban uji | `LAMP` | ACTIVE.LIB / DEVICE.LIB |
| Meter AC | `AC VOLTMETER`, `AC AMMETER` | SYSDVC.LIB |
| Trim/potensio simulasi | `POT-HG` | ACTIVE.LIB |
| Catu 5 V | `DC SOURCE` berlabel **PS1** | (pengganti HLK-PM01) |

---

## 1. Blok A — Sisi AC 220 V (gambar paling akhir, setelah blok B & C)

Urutan seri:

```
ALTERNATOR 220V 50Hz
   ├─ FASE  → F1 (FUSE 10A) → PZEM (blok pengganti) → kontak relay (kutub 1) → LAMP
   └─ NETRAL→ F2 (FUSE 10A) → PZEM (blok pengganti) → kontak relay (kutub 2) → LAMP
PE (hijau-kuning) ──────────────────────────────────── langsung ke terminasi PE, TIDAK lewat relay/fuse
```

- Fuse di **fase dan netral** (F1 & F2) sesuai rencana Claude.
- Relay memutus **dua kutub**.
- Tambahkan `AC VOLTMETER` paralel di beban dan `AC AMMETER` seri di fase.
- MOV opsional: pasang paralel setelah fuse (fase↔netral). Kalau `VARISTOR` tidak muncul, lewati.
- Kabel PE **wajib lurus**, jangan diputus.

## 2. Blok B — Catu 5 V

- `DC SOURCE 5V` berlabel **PS1** (pengganti HLK-PM01), + kapasitor 100 µF dan 100 nF di dekat ESP32, + dioda 1N5819 bila sumber ganda.

## 3. Blok C — Driver relay & indikator

```
GPIO26 ── R 1kΩ ── basis NPN (2N2222)
emitor NPN → GND
kolektor NPN → koil relay (–) ; koil relay (+) → +5V
dioda 1N4007 paralel dengan koil (katoda ke +5V)  ← flyback
```

- Buzzer: `GPIO25 → R 1kΩ → basis NPN` (sama polanya), buzzer antara +5V dan kolektor.
- LED WIFI (GPIO18) & LED ALARM (GPIO19): resistor 330 Ω ke GND.
- Tombol: GPIO4 → GND (pakai `INPUT_PULLUP` di firmware; di Proteus pakai switch ke GND).
- OLED: SDA=21, SCL=22 (bila model OLED tidak ada, biarkan sebagai header/label saja).
- PZEM TX → pembagi **10 kΩ / 20 kΩ** → GPIO16; PZEM RX → GPIO17.

## 4. Tabel pin (untuk label net di skematik)

| Net | GPIO | Net | GPIO |
|---|---|---|---|
| `PZEM_RX` | 16 | `LED_WIFI` | 18 |
| `PZEM_TX` | 17 | `LED_ALARM` | 19 |
| `I2C_SDA` | 21 | `BTN` | 4 |
| `I2C_SCL` | 22 | `POT_DUMMY` | 34 |
| `RELAY_IN` | 26 | `PWR_3V3` | 3V3 |
| `BUZZER` | 25 | `GND` | GND |

## 5. Skenario simulasi (setelah skematik selesai)

| # | Skenario | Cara | Hasil yang diharapkan |
|---|---|---|---|
| S1 | Relay ON/OFF | Ubah `RELAY_IN` 0↔1 | Lampu nyala/mati, ammeter bergerak |
| S2 | Ambang standby | Turunkan beban bertahap (ganti LAMP / ubah resistansi) | Ammeter mengecil; menjadi dasar `thr_w` |
| S3 | Overcurrent | Beban resistor sangat kecil | Fuse putus / relay trip (di firmware: trip bertunda, bukan instan) |
| S4 | UART PZEM | Virtual Terminal pada TX/RX | Hanya bila model PZEM benar-benar mengirim balasan UART |

## 6. Batas Proteus (jangan berharap lebih)

1. **WiFi & MQTT tidak tersimulasi** → tetap diuji di Wokwi / perangkat asli.
2. **Akurasi & isolasi PZEM tidak bisa divalidasi** di sini → perlu alat pembanding (watt meter plug-in).
3. **ESP32 mode Arduino tidak ada** (hanya ESP32-S3 MicroPython) → rangkaian GPIO diganti sumber pulsa.
4. Library komunitas (ESP32/PZEM) harus dibandingkan dengan hasil alat asli.
5. Aturan jarak/isolasi **tidak** tervalidasi di skematik — baru di PCB (ARES/EasyEDA/KiCad).

## 7. Ke PCB

- Di Proteus: lanjut ke **ARES** (tanpa pindah alat) — cek dulu fitur *board edge/slot isolasi* dan aturan jarak.
- Rencana utama Claude: **EasyEDA** (online, dari HP, langsung JLCPCB). **KiCad** bila akurasi isolasi lebih penting.
- Aturan minimum zona AC (usulan, verifikasi dengan standar yang dipakai dosen): jarak konduktor 220 V ke jalur logika **≥ 5 mm**, slot isolasi di bawah relay/optocoupler, lebar jalur fase/netral **≥ 2 mm** untuk 10 A, dan **fuse+mount terpisah** dari jalur logika.
