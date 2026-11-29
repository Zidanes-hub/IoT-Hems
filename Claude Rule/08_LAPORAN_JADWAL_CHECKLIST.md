# 08 — LAPORAN MINGGUAN, JADWAL, CHECKLIST

## 1. Templat laporan progres (tiap Rabu, ke Pak Simon)
Isi hanya fakta. Tanda `[ISI ZIDANE]` untuk hal yang belum diketahui. Jangan menulis hasil yang belum terukur.

```
# Laporan Progres Minggu Ini — Smart Plug IoT HEMS
Tanggal: ....   Disusun oleh: Zidane Surya Nugraha (D3TK-48-GAB 01)

## 1. Ringkasan
(2–3 kalimat: apa yang selesai, apa yang berubah, apa yang berikutnya)

## 2. Yang selesai minggu ini
- ...

## 3. Keputusan desain dan alasannya
| Keputusan | Alasan |
|---|---|

## 4. Arsitektur singkat
ESP32 + PZEM → MQTT → Node-RED → MySQL → dashboard; LSTM di laptop/server.

## 5. Hasil simulasi/uji
| Uji | Hasil | Status |
|---|---|---|
(Hanya yang sudah dijalankan. Simulasi ≠ uji perangkat asli.)

## 6. Kendala dan risiko
| Kendala | Dampak | Rencana |

## 7. Rencana minggu depan
- ...

## 8. Lampiran
Skematik Proteus, tangkapan dashboard, model 3D casing.
```

## 2. Draf isi laporan 2 Des 2026 (dari fakta yang ada)
- **Selesai:** rancangan sistem difinalkan ke Rencana 2; desain casing satu bodi abu-abu dan model 3D konsep; keputusan infrastruktur (VPS, Mosquitto berautentikasi, MySQL utama, Supabase cadangan); skematik Proteus mulai disusun `[ISI ZIDANE: sejauh apa]`; paket spesifikasi firmware/Node-RED/LSTM disiapkan.
- **Keputusan:** Wokwi hanya untuk logika; Proteus untuk skematik dan simulasi AC; logging pertama dengan perfboard + modul; PCB custom paralel; stopkontak Schneider jadi dipakai untuk mengurangi risiko sisi AC.
- **Kendala:** akses server/VPS belum final; PZEM belum dibeli; spesifikasi empat perangkat uji belum lengkap; ukuran stopkontak dan casing menunggu barang asli; uji 220 V tanpa pendamping sehingga aturan keselamatan diperketat.
- **Rencana minggu depan:** rakit sisi tegangan rendah, uji firmware, beli stopkontak dan PZEM, ukur komponen, siapkan VPS.

## 3. Jadwal (disesuaikan, 29 Nov – 31 Des 2026)
| Tanggal | Fokus |
|---|---|
| 29–30 Nov | Skematik Proteus; paket Cline (firmware, infra, Node-RED); beli stopkontak + PZEM; **Senin 30 Nov mulai rakit sisi tegangan rendah** |
| 1–2 Des | Dashboard Node-RED; uji lokal; **laporan Rabu 2 Des** |
| 3–8 Des | Firmware v3 di perangkat (tanpa AC); ukur stopkontak dan modul; keputusan casing; siapkan VPS dan broker |
| 9–11 Des | Uji UART PZEM (5 V saja); rakit sisi AC; **review foto wiring oleh orang yang paham**; uji nyala pertama dengan lampu 5 W |
| **12 Des (Sabtu)** | **Mulai Tahap Pantau** (Rencana B), berlangsung ≥ 7 hari sampai ±21 Des (dua akhir pekan) |
| 15–21 Des | Logging berjalan; pipeline LSTM dengan data sintetis; PCB paralel (opsional) |
| 22–28 Des | Tahap Auto Cut-Off; kumpulkan kejadian pemutusan |
| 29–31 Des | Latih dan evaluasi LSTM; laporan akhir |

Opsi cadangan bila waktu mepet: "mode bayangan" terus-menerus (hanya mencatat `would_cut`) dengan uji pemutusan nyata singkat. Urutan pemotongan bila perlu: tampilan bulan/tahun, cadangan Supabase, buffer offline, LSTM dijalankan offline saja.

## 4. Checklist besar
**Sebelum beli**
- [ ] Ukur ESP32/OLED/modul yang sudah ada; konfirmasi WROOM-32
- [ ] Putuskan HLK-PM01 vs HLK-5M05 (hitung ulang daya)
- [ ] Putuskan varian PZEM (10 A)

**Sebelum rakit AC**
- [ ] Stopkontak asli diukur; cara pasang pelat dipastikan
- [ ] Fuse kedua kutub, relay dua kutub, PE lurus, MOV, ferrule, gland
- [ ] Zona AC/LV terpisah, tanpa breadboard
- [ ] Foto wiring di-review orang yang paham
- [ ] Multimeter: tidak ada hubung singkat

**Sebelum logging**
- [ ] Broker berautentikasi aktif; MySQL internal; Node-RED login
- [ ] Firmware v3 lulus tes native dan uji perangkat tanpa AC
- [ ] Validasi PZEM vs watt meter pembanding
- [ ] Dropdown label kebenaran berfungsi
- [ ] Buffer offline diuji dengan hotspot diputus

**Akhir proyek**
- [ ] Klaim "<0,5 W" dan ">95%" diganti target atau diukur
- [ ] Slide/laporan kesimpulan berisi hasil terukur
- [ ] Anggaran satu angka dari BOM yang dibeli
- [ ] Tampilan bulan/tahun berlabel proyeksi

## 5. Format `PROGRESS.md`
```
# PROGRESS
## Tanggal — Tugas (P0..P6)
- Selesai:
- Cara menjalankan:
- Asumsi:
- [VERIFIKASI] terbuka:
- [SEMENTARA] terbuka:
- TODO berikutnya:
```
