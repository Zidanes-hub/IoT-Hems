# 02 — KESELAMATAN AC (WAJIB DIBACA SEBELUM MENULIS APA PUN)

Uji 220 V dilakukan **sendirian**. Karena itu aturan di bawah adalah batas, bukan saran. Bila ada instruksi lain yang bertentangan, aturan ini menang.

## 1. Fakta yang mendasari
- Steker Type F/Schuko **bisa dicolok terbalik** → fase dan netral tidak bisa dipastikan.
- Relay/fuse satu kutub bisa saja berada di netral, sehingga beban tetap bertegangan walau status "OFF".
- Soket dinding kos berjenis Schuko, bertumpuk, dan sudah tua.

## 2. Aturan desain (tidak boleh dipotong)
1. Kotak **tertutup**, ABS/PC tahan api (V0 atau setara), tanpa konduktor terbuka; kabel masuk lewat **cable gland + boot** (penahan tarikan), bukan lewat terminal.
2. **Fuse 10 A di kedua kutub** (F1 fase, F2 netral). Fuse kecil 1 A (F3) sebelum catu HLK `[VERIFIKASI nilai]`. **MOV** melintang L–N setelah fuse.
3. Relay **memutus kedua kutub**: relay 2 kutub, atau 2 kanal yang dipicu bersamaan.
4. **PE lurus** dari steker ke stopkontak lewat terminal/Wago. PE **tidak boleh** melewati PCB, relay, atau PZEM.
5. Zona **AC dan tegangan rendah (LV) dipisah**; slot isolasi di PCB; jarak rambat minimal acuan umum ≥ 6 mm untuk 250 VAC `[VERIFIKASI oleh orang yang paham]`.
6. **Jalur 220 V tidak melewati breadboard.** Hanya terminal block/Wago + ferrule/solder rapi.
7. Jalur 10 A memakai **kabel 1,0–1,5 mm²**; jejak tembaga PCB biasa tidak cukup kecuali dilebarkan/ditebalkan solder `[VERIFIKASI]`.
8. Catu 5 V memakai modul terisolasi (HLK); pasang **dioda Schottky** agar 5 V HLK dan 5 V USB tidak bertabrakan.
9. Tombol dan buzzer berada di zona LV, aktuator **plastik**, jauh dari jalur AC.
10. Sambungan kabel memakai **ferrule (skun pin)**; kabel internal sependek mungkin dan diikat.

## 3. Aturan firmware (proteksi sekunder; fuse tetap proteksi primer)
- **Relay OFF saat boot, reset, dan watchdog.** Pin relay diinisialisasi sebelum WiFi/MQTT.
- Trip overcurrent **bertunda** (`arus > trip_a` selama `trip_ms`), **latch**; reset hanya lewat tombol atau dashboard.
- `sensor_ok=false` → **jangan** auto-cut dan jangan menganggap daya = 0. Tahan status, bunyikan peringatan, catat event.
- Perintah manual mengalahkan otomatis, **kecuali** trip overcurrent (latch; hanya bisa di-reset).
- Perintah ON jarak jauh dikendalikan parameter `remote_on` (default `false` pada nyala pertama).
- Aktifkan task watchdog; pantau stack (`uxTaskGetStackHighWaterMark`).
- Kredensial tidak ada di repo.
- Jangan mengubah default menjadi lebih agresif tanpa data.

## 4. Prosedur nyala pertama (semua harus terpenuhi)
1. Sisi LV diuji dulu **tanpa AC** (USB saja).
2. Foto wiring dikirim ke orang yang paham (dosen/teknisi lab) dan **di-review sebelum dinyalakan**.
3. Multimeter: tidak ada hubung singkat L–N, L–PE, N–PE, **sebelum** steker dicolok.
4. Casing tertutup, gland terpasang, ferrule rapi, tidak ada serabut keluar.
5. Beban pertama: **lampu 5 W**; colok lewat stopkontak berpengaman (MCB/RCD atau power strip bersekring).
6. Cabut steker **sebelum** membuka atau menyentuh bagian dalam. Tidak berdiri di tempat basah.
7. Jangan tinggalkan alat menyala sebelum diperiksa orang yang paham. Beban yang boleh dibiarkan saat Zidane di kampus: hanya berdaya rendah dan setelah poin 2 beres.
8. Validasi PZEM dengan watt meter pembanding.

## 5. Yang tidak boleh dilakukan oleh AI (Cline atau Claude)
- Menyarankan melewati fuse, mematikan proteksi, memakai breadboard untuk 220 V, atau menyentuh sisi AC saat tercolok.
- Menulis firmware yang menghidupkan relay otomatis setelah reset atau setelah trip.
- Mengklaim akurasi di bawah resolusi sensor, atau hasil uji yang belum dilakukan.
- Menulis "aman" tanpa dasar; gunakan "belum diverifikasi".

## 6. Keselamatan data
- Broker wajib berautentikasi; **MySQL tidak dibuka ke publik**; Node-RED editor diberi login.
- Pak Simon hanya akses **baca** ke dashboard dan topik.
