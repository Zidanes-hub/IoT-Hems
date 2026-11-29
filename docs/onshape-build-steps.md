# ONSHAPE BUILD STEPS — Casing HEMS (desain FIX)

> Akun: **Zidane Nugraha** · Subscription: **Student** (dokumen privat ✔)
> Target: 1 Part Studio, **2 part** (`BASE`, `LID`), dimensi persis seperti `docs/casing-dimensions.md`.
> Satuan: **milimeter (mm)**. Kerjakan berurutan; setiap blok bisa kuverifikasi lewat screenshot.

---

## 0. Persiapan (1 menit)

1. Di halaman **Owned by me** klik tombol biru **Create** → **Document**.
2. Nama dokumen: **`HEMS-Casing-RevA`** → **Create**.
3. Di dalam dokumen: **+** (kiri bawah tab) → **Part Studio** → nama **`Casing`**.
4. Kanan bawah: pastikan **Units = mm** (klik ikon roda gigi bila perlu).

---

## 1. Bodi luar (envelope)

| Langkah | Tool | Input persis |
|---|---|---|
| 1.1 | **Sketch** → pilih plane **Top** | — |
| 1.2 | **Rectangle** → *Center point rectangle* | klik origin, lalu ketik **width 233**, **height 108** |
| 1.3 | **Sketch fillet** (di toolbar sketch) | pilih 4 sudut → radius **10** |
| 1.4 | Klik ✓ (hijau) keluar sketch | — |
| 1.5 | **Extrude** (Add) | Sketch 1 → **Depth 49.6** → ✓ |

> Hasil: 1 solid 233 × 108 × 49.6, Z dari **0 → 49.6**. (Permukaan depan = Z 49.6.)

---

## 2. Pisahkan BASE dan LID

| Langkah | Tool | Input persis |
|---|---|---|
| 2.1 | **Split** | Entities: solid → **Tool: Plane** = **Top**, **offset 25.6 mm** |
| 2.2 | Klik ✓ | Muncul 2 part |
| 2.3 | Klik kanan part bawah → **Rename** | `BASE` |
| 2.4 | Klik kanan part atas → **Rename** | `LID` |

---

## 3. Kosongkan isi (Shell)

| Langkah | Tool | Input persis |
|---|---|---|
| 3.1 | **Shell** | pilih **BASE** → thickness **2.4** → *Faces to remove*: **permukaan pada Z = 25.6** (bidang potong) |
| 3.2 | **Shell** (fitur baru, bukan edit) | pilih **LID** → thickness **2.4** → *Faces to remove*: **permukaan pada Z = 25.6** |

> Hasil: BASE = baki dengan pelat belakang 2,4 mm; LID = tutup dengan panel depan 2,4 mm.

---

## 4. Bukaan di panel depan (semua di LID)

Sketch di **permukaan depan LID** (Z = 49.6), lalu **Extrude → Remove → Through all**.

| Fitur | Bentuk | Dimensi | Posisi |
|---|---|---|---|
| **Soket** | *Center rectangle* + fillet **R5** | **86.4 × 86.4** | X **+59.3**, Y **0** |
| **Jendela OLED** | *Center rectangle* | **30.4 × 15.3** | X **−84.7**, Y **+28.6** |
| **LED 1** | *Circle* | **Ø3.4** | X **−95.4**, Y **0** |
| **LED 2** | *Circle* | **Ø3.4** | X **−84.7**, Y **0** |
| **LED 3** | *Circle** | **Ø3.4** | X **−73.9**, Y **0** |

> Bisa digabung dalam **1 sketch** dengan 5 entitas, lalu 1× Extrude Remove Through all.

---

## 5. Sekat isolasi AC / LV

| Langkah | Tool | Input persis |
|---|---|---|
| 5.1 | **Sketch** di plane **Right** | — |
| 5.2 | **Line** / *Center rectangle* | panjang vertikal **103.2** (dari Y −51.6 ke +51.6), tinggi arah Z **49.6** |
| 5.3 | **Extrude** (Add, *New/Separate*) | thickness **2.4**, posisi X = **+12** (offset dari origin) |

> Kalau lebih mudah: buat **Plane** baru offset dari plane **Front/Back** sejauh **X = 12**, sketch di situ, extrude 2.4.

---

## 6. Dudukan PCB (4 boss)

Sketch di **lantai dalam BASE** (permukaan Z = 2.4):

| Boss | Posisi (X, Y) | Diameter luar | Tinggi |
|---|---|---|---|
| 1 | **−53 , −39** | Ø**5** | **6** |
| 2 | **+53 , −39** | Ø5 | 6 |
| 3 | **+53 , +39** | Ø5 | 6 |
| 4 | **−0.5 , +6** | Ø5 | 6 |

Lalu **Hole** Ø**3.2** di tengah tiap boss (depth 8) untuk sekrup M3.

---

## 7. Verifikasi (cek sebelum lanjut)

- [ ] Envelope **233 × 108 × 49.6**
- [ ] Ketebalan dinding **2.4** di semua sisi
- [ ] Split plane di **25.6** (bukan tengah)
- [ ] Soket **86.4 × 86.4 R5** di X **+59.3** (kanan)
- [ ] OLED **30.4 × 15.3** di X **−84.7**, Y **+28.6** (kiri atas)
- [ ] 3 lubang LED Ø3.4 di Y = 0
- [ ] Sekat 2.4 mm di X = **+12**
- [ ] 4 standoff Ø5 tinggi 6 + lubang Ø3.2

Klik **Measure** di toolbar untuk memastikan angka-angka itu benar.

---

## 8. Simpan & bagikan

1. Dokumen otomatis tersimpan (Onshape = cloud).
2. **Share**: kanan atas → **Share** → masukkan email Doni → *Can edit*.
3. Salin URL dokumen → catat di `docs/links.md`.
4. Render cepat: ikon **View cube** → **Perspective**; screenshot untuk lampiran laporan.

---

## 9. Kalau ingin memakai hasil ekspor STL sebagai referensi
1. Buka `http://127.0.0.1:8080/casing/index.html` → klik **⬇ STL (exact)**.
2. Di Onshape Part Studio: **Insert → Import** → pilih file STL → muncul sebagai **mesh part**.
3. Jadikan **referensi visual** (warna transparan), lalu model ulang secara parametrik mengikuti angka di atas.

## 11. JALUR CEPAT: FeatureScript (kode CAD, bukan gambar manual)

> Ini cara paling dekat dengan "Cline yang mendesain di Onshape": **aku menulis kodenya**, Onshape yang mengeksekusi.
> Berkas: `onshape/HEMS-Casing.fs`

### ⚠️ JANGAN pakai tombol "+ → Import"
`Import` mengunggah `.fs` sebagai **lampiran file** (muncul kartu "File size: 9 KB"), **bukan** editor kode.
Yang benar: **"+" → grup "New" → Feature Studio**.

### Langkah pakai (5 langkah, ±2 menit)
1. Buka dokumen **`HEMS-Casing-RevA`** (atau buat baru).
2. Klik **+** (kiri bawah) → **Feature Studio** → nama `HEMS_Casing`.
3. Di editor: **Ctrl+A** → **Delete** (hapus template default) → **Ctrl+V** paste isi `onshape/HEMS-Casing.fs`.
   *(Klik di panel kode dulu agar fokus sebelum Ctrl+V. Cline bisa mengisi clipboard-mu dengan kode ini.)*
4. Tunggu pemeriksaan otomatis. **Kalau ada garis merah**: kirim nomor baris + pesan errornya ke Cline.
   - Kalau error menyebut **versi FeatureScript** (mis. `2030` tidak dikenal), ganti baris pertama dengan versi yang ada di template default.
5. Kembali ke tab **Part Studio** → toolbar → **Add custom feature** → pilih **HEMS Casing** → **Run**.

### Yang dihasilkan otomatis
| Bagian | Isi |
|---|---|
| `BASE` | pelat belakang 2,4 mm + dinding keliling setinggi 25,6 mm |
| `LID` | dinding 21,6 mm + panel depan 2,4 mm |
| Bukaan | soket 86,4×86,4 @ (59,3 , 0) · OLED 30,4×15,3 @ (−84,7 , 28,6) · 3× Ø3,4 @ Y=0 |
| `SEKAT` | pelat 2,4 mm di X = +12 |

### Parameter (bisa diubah di dialog feature)
`w` 233 · `h` 108 · `d` 49.6 · `t` 2.4 · `zs` 25.6 → semua **Length**, jadi bisa langsung diganti ke hasil ukur M1–M7 nanti.

### Status kejujuran
- v1 **belum diuji run** (Cline tidak punya akses ke Onshape). Kemungkinan perlu **1–2 perbaikan** sintaks/API. Kalau gagal, kirim error-nya — perbaikan biasanya cepat.
- **Belum** termasuk: radius sudut R10 (sketch fillet), standoff PCB, gland, rib penguat, toleransi cetak.

---

## 12. Jalur instan (tanpa klik sketch): impor mesh

1. Buka `http://127.0.0.1:8080/casing/index.html` → **⬇ STL (exact)**.
2. Di Part Studio: **Insert → Import** → pilih file STL.
3. Muncul sebagai **mesh part** (bisa diputar, di-measure, dijadikan referensi).
4. Kekurangan: **mesh**, bukan solid parametrik — tidak bisa di-fillet/parameter-ubah.


---

## 10. Catatan jujur
- Rangkaian di atas mereproduksi **geometri panel** dari model asli. Detail yang **belum** ada di model asli dan perlu ditambahkan nanti: *snap fit*, rib penguat, draft angle, toleransi cetak (0,2–0,4 mm), dan dudukan sekrup tutup.
- Angka tetap harus dikonfirmasi ulang dengan hasil ukur **M1–M7** setelah stopkontak & PZEM datang.
