# CATATAN PROTEUS

Acuan: `docs/claude-rule/04_PROTEUS_SKEMATIK_SIMULASI.md`

## Status

| Item | Isi |
|---|---|
| Versi Proteus | **8.17 SP5 Demonstration** (`C:\Program Files (x86)\Labcenter Electronics\Proteus 8 Demonstration`) |
| Cline bisa membuka Proteus? | **Tidak.** Yang disiapkan hanya `netlist.csv`, `rencana_uji.csv`, dan catatan ini |
| Penggambar skematik | Zidane (GUI) |
| Tanggal berkas dibuat | 30 Nov 2026 |

> **Penting:** dokumen 04 menyebut *Proteus Professional 8.17*, tetapi hasil pemeriksaan
> mesin menunjukkan yang terpasang adalah **Demonstration**. Konsekuensi:
> - library terbatas, dan **penyimpanan desain belum dipastikan**
> - **uji `File > Save As` wajib** sebelum menggambar (5 menit)
> - bila tidak bisa menyimpan, gambar skematik di **EasyEDA** lalu gunakan Proteus hanya untuk simulasi cepat
> → status: `[VERIFIKASI]` **terbuka**

## Hasil pemeriksaan library (30 Nov 2026)

| Komponen | Status di library lokal |
|---|---|
| `ALTERNATOR`, `POT-HG` | **ADA** (ACTIVE.LIB) |
| `FUSE` | **ADA** (DEVICE.LIB / ACTIVE.LIB) |
| `2N2222`, `BC547` | **ADA** (BIPOLAR.LIB / ZETEX.LIB) |
| `1N4007` | **ADA** (DIODE.LIB) |
| `VARISTOR` (MOV) | **ADA** (EPCOS.LIB / DEVICE.LIB) |
| `RELAY` | **ADA** (RELAYS.LIB) |
| `LAMP` | **ADA** (ACTIVE.LIB / DEVICE.LIB) |
| AC Voltmeter / Ammeter | **ADA** (SYSDVC.LIB) |
| `SSD1306` | **ADA** (DISPLAY.LIB) |
| `ESP32` (mode Arduino) | **TIDAK ADA** — hanya **ESP32-S3 via MicroPython** (`UPYTHON.LIB` → `UPESP32S3.MDF`) |
| `PZEM-004T` | **TIDAK ADA** |
| `HLK-PM01` | **TIDAK ADA** |
| `SH1106` | **TIDAK ADA** |
| `1N5819` / `14D471K` | **TIDAK ADA** (pakai ekuivalen) |

Karena itu:
- **ESP32** → ganti GPIO dengan **sumber pulsa digital** (cukup untuk uji driver relay, beban AC, fuse).
- **PZEM** → blok pengganti: sumber AC + Voltmeter + Ammeter (atau library PZEM komunitas bila nanti ada; catat sumbernya di sini).
- **HLK** → `DC SOURCE 5 V` berlabel **PS1 (HLK)**; isolasi **tidak** tersimulasi.

## Yang harus dicatat setelah menggambar

| Item | Isi |
|---|---|
| Versi library PZEM (bila dipakai) | `[ISI ZIDANE]` |
| Sumber library (URL/repo) | `[ISI ZIDANE]` |
| Apakah library membalas UART atau nilai tetap | `[ISI ZIDANE]` |
| Format firmware yang diminta Proteus | `[ISI ZIDANE]` |

## Batas simulasi (harus ditulis di laporan)

- WiFi & MQTT **tidak** tersimulasi → uji di Wokwi atau perangkat asli.
- Isolasi, jarak rambat, dan **akurasi PZEM tidak divalidasi** di sini.
- Library komunitas harus dibandingkan dengan hasil alat asli.

## Screenshot untuk laporan

- [ ] Skematik lengkap (satu halaman)
- [ ] S1 relay ON (nilai meter)
- [ ] S2 relay OFF (arus 0)
- [ ] S4 fuse putus
- [ ] S6 Virtual Terminal PZEM (bila tersedia)
- [ ] S8 MOV clamping

Simpan di `proteus/screenshots/` dengan nama `S1_*.png` dst.

## Catatan keamanan (dari dokumen 02)

Meski ini hanya simulasi, **jangan** memakai hasil simulasi sebagai bukti keselamatan alat nyata.
Fuse 10 A di **kedua kutub**, relay **dua kutub**, PE **lurus**, dan review foto wiring oleh
orang yang paham tetap wajib sebelum alat 220 V dinyalakan.
