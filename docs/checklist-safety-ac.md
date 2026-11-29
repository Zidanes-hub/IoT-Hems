# CHECKLIST KESELAMATAN SISI AC (220 V)

> **Gerbang wajib.** Tidak ada pengujian 220 V sebelum SEMUA kotak pada bagian A tercentang.
> Berlaku untuk Rencana A (PCB) maupun Rencana B (perfboard).

## A. Prasyarat sebelum colok ke listrik

- [ ] **Pendamping kompeten sudah ditentukan** (nama: ______________) dan sudah melihat wiring
- [ ] **Foto wiring** (tampak atas + samping) dikirim ke pendamping, disetujui
- [ ] **Fuse 10 A terpasang di fase DAN netral**, holder tertutup (bukan fuse terbuka)
- [ ] **MOV 14D471K** terpasang paralel setelah fuse
- [ ] Semua sambungan 220 V memakai **terminal block / Wago / solder rapi + heat shrink**
- [ ] **Tidak ada konduktor terbuka** yang bisa tersentuh; tidak ada jalur 220 V di breadboard
- [ ] **PE (hijau-kuning) lurus** ke terminasi PE, tidak melewati relay/fuse
- [ ] **Kotak tertutup** (casing terpasang) atau minimal kotak isolasi sementara yang tidak bisa dibuka tanpa alat
- [ ] **Strain relief / cable gland** pada kabel masuk-keluar
- [ ] Jarak konduktor 220 V ke jalur logika **≥ 5 mm** dan tidak menyilang di bawah komponen logika
- [ ] Label **IN / OUT** jelas dan tidak bisa tertukar

## B. Urutan pengujian (naik bertahap)

- [ ] **1. Tanpa beban, tanpa 220 V**: catu 5 V dari USB, cek OLED, LED, tombol, buzzer, klik relay (mendengar "klik")
- [ ] **2. PZEM dengan catu 5 V saja** (belum ada 220 V): cek komunikasi UART, nilai nol tapi tidak error
- [ ] **3. 220 V dengan beban kecil** (lampu 5 W) — **dipantau langsung, tidak ditinggal**
- [ ] **4. 220 V beban menengah** (charger HP) — pantau suhu relay & kabel setelah 10–15 menit
- [ ] **5. Uji trip**: arus melebihi `trip_a` → relay harus trip; fuse tetap utuh
- [ ] **6. Uji standby cut-off** hanya setelah ambang ditentukan dari data Tahap Pantau

## C. Larangan tegas

- ❌ Meninggalkan beban 220 V tanpa pengawasan sebelum kotak tertutup + fuse + persetujuan pendamping
- ❌ Menguji dengan tangan basah / alas kerja konduktif / tanpa sandal karet
- ❌ Memakai broker MQTT publik tanpa autentikasi saat 220 V tersambung
- ❌ Melepas relay atau MOV saat alat terhubung listrik
- ❌ Mengubah firmware yang mengatur relay sambil beban 220 V aktif

## D. Tindakan darurat

1. **Jangan menyentuh alat** — cabut steker dari dinding (bukan dari alat).
2. Bila ada asap/bau terbakar: cabut, biarkan dingin, jangan dibongkar sebelum dingin.
3. Bila tersengat: jauhkan korban dari sumber dengan benda isolator, hubungi bantuan medis.
4. Catat kejadian di `docs/incident-log.md` (tanggal, kondisi, tindakan).

## E. Perangkat uji yang dibiarkan saat di kampus

Hanya **satu beban berdaya rendah** (lampu 5 W atau charger tanpa HP sebagai sampel standby murni), **hanya jika** bagian A sudah lengkap dan pendamping menyetujui.
