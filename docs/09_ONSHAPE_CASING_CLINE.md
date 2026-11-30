# 09 — ONSHAPE: PERBAIKI DAN LENGKAPI CASING (FeatureScript) — tugas untuk Cline

Baca dulu `00`, `01`, `02`, `03`. Berkas yang sudah ada: `HEMS-Casing.fs` (v1, buatanmu). Zidane belum berhasil mencobanya di Onshape.
**Kamu tidak bisa menjalankan Onshape.** Karena itu kamu wajib melakukan **tinjauan statis yang ketat** (bagian 3) dan menandai semua yang tidak bisa diverifikasi dengan `[VERIFIKASI]`. Jangan mengarang fungsi FeatureScript yang tidak yakin ada.

## 1. Keluaran yang diminta (semua di folder `onshape/`)
| Berkas | Isi |
|---|---|
| `HEMS-Casing_v2.fs` | FeatureScript yang sudah diperbaiki dan dilengkapi |
| `onshape-build-steps.md` | Langkah rinci untuk Zidane mencoba di Onshape (Feature Studio → Part Studio) |
| `parameters.md` | Tabel semua parameter, default, satuan, asal angka, dan status `[VERIFIKASI]` |
| `KNOWN_RISKS.md` | Yang tidak bisa kamu verifikasi dan tebakan penyebab error |
| `print-notes.md` | Catatan ekspor STL dan cetak (orientasi, toleransi, bahan) |
| `CHANGELOG.md` | Perbedaan v1 → v2 dan alasannya |
Perbarui `PROGRESS.md` di akhir.

## 2. Perbaikan wajib pada v1 (dugaan penyebab error)
1. **Import salah.** v1 mengimpor `onshape/std/geometry.fs`, padahal fitur kustom butuh `onshape/std/common.fs` (tempat `defineFeature`, `isLength`, `newSketchOnPlane`, dan lainnya). Zidane akan memakai **header bawaan Feature Studio**, jadi taruh kode **tanpa** dua baris header dan beri catatan di komentar paling atas cara menyalinnya. Sediakan juga versi header contoh dalam komentar.
2. **Vektor bercampur satuan.** `vector(0, 0, z)` dan `vector(12 * millimeter, 0, 0)` mencampur angka tanpa satuan dengan panjang. Ubah semuanya menjadi vektor berpanjang konsisten (`0 * millimeter`) atau gunakan vektor tanpa satuan hanya untuk **arah/normal**.
3. **Banyak bagian terpisah.** Gabungkan dengan `opBoolean` (`UNION`) menjadi **dua bodi**: `BASE` (pelat belakang + dinding + sekat + boss) dan `LID` (dinding lid + panel depan + boss). Jangan memakai kunci `operationType` di dalam `opExtrude` (itu milik fitur, bukan operasi); ganti dengan `opBoolean`.
4. **Sudut belum membulat.** Radius luar R10 (dinding dalam R7,6). Bangun profil dengan helper `roundedRect(...)` memakai `skLineSegment` dan `skArc` (atau fillet pada tepi vertikal bila kamu yakin sintaksnya). Jelaskan pilihanmu di `KNOWN_RISKS.md`.
5. **Sekat.** Pastikan sekat menyambung ke panel depan sesuai desain (bukan celah 2,4 mm) dan beri lubang grommet.
6. **Kedalaman.** Default `d = 49.6 mm` (v1). Jadikan parameter; tambahkan pemeriksaan bahwa `d − t ≥ 45` agar muat doos 43 mm + papan (beri pesan galat yang jelas lewat `throw regenError(...)`).

## 3. Daftar tinjauan statis (centang satu per satu sebelum menyerahkan)
- [ ] Baris `annotation { "Feature Type Name" : ... }` tepat di atas `export const ... = defineFeature(...)`.
- [ ] Setiap parameter di `precondition` punya `annotation { "Name" : ... }` dan nilai bawaan di map akhir `defineFeature`.
- [ ] Semua `Id` unik (`id + "nama"`); loop memakai `id + ("nama" ~ idx)`.
- [ ] Setiap `vector(...)`/`plane(...)` konsisten satuan (semua panjang, atau semua angka).
- [ ] `qSketchRegion(id + "sk", true)` hanya dipakai pada sketsa tempat wilayah dalam-luar diharapkan; bila ragu, komentari alasannya.
- [ ] Tidak ada enum atau fungsi yang diimpor dari modul yang tidak di-`import`.
- [ ] Tidak ada fungsi yang kamu ragukan keberadaannya; bila ragu → tulis `// [VERIFIKASI]` dan sediakan alternatif.
- [ ] Setiap `opBoolean` menyebut `tools` dan `targets` yang benar-benar ada saat itu (urutan pembuatan sudah dicek).
- [ ] Tidak ada operasi yang mengosongkan query (mis. `qCreatedBy` setelah bodi digabung); bila perlu simpan query ke variabel sebelum penggabungan.

## 4. Geometri (acuan: model 3D Rev C3; koordinat sumbu: X kanan, Y atas, Z maju; **Z = 0 di muka luar pelat belakang**, panel depan di `Z = d`)
Semua posisi dalam mm. Tandai `[VERIFIKASI]` pada angka yang bergantung pada barang asli.

| Fitur | Posisi (X, Y) | Ukuran | Catatan |
|---|---|---|---|
| Badan luar | (0, 0) | W 233 × H 108 × D 49,6; tebal t 2,4; radius luar 10 | split lid/base di `zs = 25,6` dari belakang |
| Bukaan soket | (+59,3 ; 0) | 86,4 × 86,4, sudut R5 | menembus panel depan; ukuran asli `[VERIFIKASI]` |
| Jendela OLED | (−84,7 ; +28,6) | 30,4 × 15,3 | area tampil OLED 1,3" `[VERIFIKASI]` |
| Lubang LED ×3 | (−95,4 ; 0), (−84,7 ; 0), (−74,0 ; 0) | Ø3,4 | merah, biru, hijau (kiri → kanan) |
| Sekat | X = +12 (tebal 2,4) | tinggi penuh dalam | + lubang grommet Ø11 di (Y −38, Z ≈ 13) |
| Gland kabel masuk | dinding **kanan** (X = +W/2), Y −5, Z ≈ 14 dari belakang | Ø18,6 (PG11) | `[VERIFIKASI]` cocokkan diameter kabel |
| Tombol | dinding **atas** (Y = +H/2), X −22, Z ≈ 10,75 | Ø9,4 | aktuator plastik |
| Kisi buzzer | dinding **atas**, pusat X −6, Z ≈ 12 | 6 × 6 lubang Ø1,6, jarak 3 | |
| Boss PCB ×4 | (−105, −39), (+1, −39), (+1, +39), (−52,5 ; +6) | boss Ø6 × tinggi 5, lubang Ø2,5 | M3 `[VERIFIKASI]`; PCB bergeser −52 di X |
| Boss pengunci lid ×4 | sudut dalam | lubang M3 | opsional; jadikan parameter |

Tambahan opsional (beri saklar parameter): lidah/alur sambungan lid setinggi 1,2 mm; kaki karet (cekungan Ø10 × 1 mm).

## 5. Isi `onshape-build-steps.md`
1. Buat Document → tab **+** → **Feature studio**.
2. Pertahankan dua baris header bawaan; tempel kode dari baris pertama setelah header dalam `HEMS-Casing_v2.fs`.
3. Bila ada galat merah: salin teks galat ke `onshape/ERRORS.md` dan minta Cline memperbaiki (bagian 6).
4. Part Studio → ikon fitur "HEMS Casing" di ujung kanan toolbar (muat ulang bila belum muncul).
5. Atur parameter → ✓ → periksa dua bodi `BASE` dan `LID`.
6. Ekspor STL (klik kanan bodi → Export) dan lihat `print-notes.md`.
Sertakan juga cara menyimpan dokumen sebagai privat/publik (akun gratis = publik) dan cara memakai **Variable studio** bila Zidane ingin mengubah ukuran setelah mengukur stopkontak asli.

## 6. Protokol perbaikan berulang
Zidane menempel galat Onshape ke `onshape/ERRORS.md` (teks persis + nomor baris). Kamu:
1. Baca galat, cari penyebab paling mungkin, perbaiki **hanya yang berkaitan**, jangan menulis ulang semuanya.
2. Naikkan versi (`HEMS-Casing_v3.fs`, dst.) dan catat di `CHANGELOG.md`.
3. Jika galat tidak jelas, minta potongan layar atau baris di sekitarnya; jangan menebak berulang kali.

## 7. Catatan cetak (`print-notes.md`)
- Cetak `BASE` dan `LID` terpisah, permukaan datar menghadap meja; toleransi celah 0,2–0,3 mm `[VERIFIKASI dengan cetak uji]`.
- Cetak uji kecil (hanya bukaan soket dan OLED) **sebelum** cetak penuh untuk memeriksa ukuran sebenarnya.
- **Bahan:** PETG atau ABS lebih tahan panas dibanding PLA, tetapi bukan berarti tahan api bersertifikat. Untuk sisi AC, jangan mengandalkan casing cetak sebagai pelindung api; ikuti `02_KESELAMATAN_AC.md` (kotak tahan api atau bahan V0 bila memungkinkan).

## 8. Penerimaan
1. Lulus seluruh daftar bagian 3, dan hasilnya tertulis di `KNOWN_RISKS.md`.
2. Posisi bukaan di `parameters.md` sama dengan tabel bagian 4.
3. `onshape-build-steps.md` bisa diikuti Zidane tanpa membuka dokumen lain.
4. Semua `[VERIFIKASI]` terdaftar di `PROGRESS.md`.
