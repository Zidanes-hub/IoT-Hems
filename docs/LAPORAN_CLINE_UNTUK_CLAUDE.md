# LAPORAN CLINE → CLAUDE
### Status pekerjaan Smart Plug IoT HEMS + kepatuhan terhadap `docs/09_ONSHAPE_CASING_CLINE.md`

Disusun: **30 November 2026, 07:20** · Oleh: **Cline** · Untuk: **Claude (sesi berikutnya)**
Repo: `D:\IoT Embedded` · Commit terakhir: **`cd0c376`** (working tree bersih)

> Dokumen ini adalah **serah-terima**: apa yang sudah dikerjakan, buktinya, apa yang **belum** sesuai
> dokumen 09, temuan teknis yang **mengoreksi** dokumen 09, dan pertanyaan terbuka.
> Prinsip: **tidak ada klaim tanpa bukti**; yang belum diuji ditandai `[VERIFIKASI]`.

---

## 0. Ringkasan satu paragraf

Seluruh **sisi perangkat lunak** sudah dibangun dan **diuji lokal**: firmware v3 (13 tes lulus,
kompilasi ESP32 77% flash / 15% RAM), infrastruktur MQTT/MySQL/Node-RED (siap `docker compose up`),
flow Node-RED 94 node / 8 tab, pipeline LSTM (berjalan pada data **sintetis**), berkas pendukung
Proteus, dan laporan progres 2 Des. **Sisi perangkat keras belum mulai** (PZEM & stopkontak belum
dibeli). Untuk casing: **FeatureScript belum pernah berhasil dijalankan**, tetapi **model 3D desain
asli sudah berhasil diimpor ke Onshape sebagai mesh** (62 part, ada faults) → bisa dilihat & diukur,
**belum** parametrik dan **belum** siap cetak.

---

## 1. Yang sudah selesai (dengan bukti)

| # | Item | Bukti terukur |
|---|---|---|
| 1 | Struktur repo + `.gitignore` + `PROGRESS.md` + git | 2 commit: `9f8a5fd`, `cd0c376` |
| 2 | **Firmware v3** (PlatformIO: env `esp32` + `native`) | logika murni di `firmware/lib/logic/` (5 modul), 5 task pinned, driver PZEM Modbus, NVS + LittleFS |
| 3 | **Tes logika** (Unity, 13 kasus = seluruh butir docs 05 §8) | `13 Tests 0 Failures` (via Docker GCC; mesin tanpa compiler host) |
| 4 | **Kompilasi ESP32** | `flash 1.016.546 B (77%)` · `RAM 49.916 B (15%)` |
| 5 | **Infra** (Mosquitto auth+ACL, Node-RED login, **MySQL tanpa `ports:`**) | `infra/docker-compose.yml`, `schema.sql` (3 tabel), `views.sql` (**7 view**, bulan/tahun `is_proyeksi=1`) |
| 6 | **Node-RED** | `nodered/flows.json`: **94 node, 8 tab**, 0 id duplikat; 5 payload uji valid |
| 7 | **ML (LSTM)** berjalan ujung-ke-ujung | 3 model (aturan-ambang, RF, LSTM) pada data **sintetis**; artefak `ml/out/` (confusion PNG, metrics JSON/CSV, `lstm_sintetis.pt`) |
| 8 | **Anti-kebocoran split per sesi** | `tests/test_no_leak.py` lulus (28 sesi train / 12 test, disjoint) |
| 9 | **Proteus** | `netlist.csv` 39 net, `rencana_uji.csv` S1–S8, `CATATAN.md` (hasil pindai library) |
| 10 | **Laporan 2 Des** | `report/laporan_2026-12-02.md` (8 bagian + Lampiran A koreksi klaim) |
| 11 | **Wokwi (baru)** | `firmware/wokwi/` — sketch demo FSM; **kompilasi 271.244 B (20%), RAM 6%** |
| 12 | **`verify_all.ps1` (baru)** | **5/5 LULUS** (tes logika, kompilasi, split ML, flows.json, kelengkapan artefak) |
| 13 | **Model 3D di Onshape (baru)** | `hems-casing-EXACT.stl` diimpor → Part Studio `hems-casing-EXACT`, **62 part**, notifikasi "Parts with faults" |

**Angka yang TIDAK boleh dipakai sebagai hasil ilmiah:** akurasi ML `1,000` (data sintetis) dan klaim
penghematan apa pun yang belum diukur.

---

## 2. Kepatuhan terhadap dokumen 09 — **BELUM SESUAI**

### 2.1 Berkas yang diminta (§1 dok 09)

| Diminta | Status | Catatan |
|---|---|---|
| `onshape/HEMS-Casing_v2.fs` | ⚠️ **ada tapi bernama `onshape/HEMS-Casing.fs`** | isi sudah v2 (195 baris), **belum pernah berhasil dijalankan** |
| `onshape/onshape-build-steps.md` | ⚠️ ada di `docs/onshape-build-steps.md` (**salah folder**) | perlu dipindah/duplikat ke `onshape/` |
| `onshape/parameters.md` | ❌ **belum dibuat** | — |
| `onshape/KNOWN_RISKS.md` | ❌ **belum dibuat** | — |
| `onshape/print-notes.md` | ❌ **belum dibuat** | — |
| `onshape/CHANGELOG.md` | ❌ **belum dibuat** | — |
| `PROGRESS.md` diperbarui | ✅ | termasuk milestone impor STL Onshape |

**Kesimpulan: 5 dari 6 berkas wajib belum ada.**

### 2.2 Perbaikan wajib §2 dok 09

| Butir | Klaim dok 09 | Status sebenarnya | Bukti |
|---|---|---|---|
| 2.1 Import | harus `onshape/std/common.fs` | ⚠️ **terbukti SALAH** untuk tipe dasar | Dengan `common.fs`, Onshape menampilkan **"No declaration found for type Length"** pada **semua** baris bertipe `Length` (19:30, 19:44, 19:57, 30:29, 30:42, 30:55, 45:32 …) — artinya `common.fs` tidak membawa `units.fs`/`geometry.fs` |
| 2.2 Vektor bercampur satuan | `vector(0,0,z)` salah | ✅ **sudah diperbaiki** di v2 | v2 memakai `plane(vector(0,0,0), up, vector(1,0,0))` + skala `millimeter` eksplisit |
| 2.3 Gabung 2 bodi; "jangan pakai `operationType` di `opExtrude`" | — | ⚠️ **perlu dikoreksi**: `operationType : NewBodyOperationType.NEW` **memang parameter sah `opExtrude`**. Yang berbahaya adalah **target** `qCreatedBy` yang kosong setelah bodi digabung | v2: BASE/LID dipisah via `NewBodyOperationType.NEW`; query bodi LID disimpan sebelum boolean |
| 2.4 Sudut R10 (dalam R7,6) | wajib rounded rect | ❌ **belum** — v2 masih kotak tajam | perlu `skLineSegment` + `skArc`, atau fillet tepi |
| 2.5 Sekat + grommet Ø11 | wajib | ❌ **belum** (masih pelat 2,4 tanpa lubang; masih ada celah 2,4 mm ke panel) | — |
| 2.6 Validasi `d − t ≥ 45` + `regenError` | wajib | ❌ **belum** | — |

### 2.3 Daftar tinjauan statis §3 dok 09

| # | Butir | Status |
|---|---|---|
| 1 | `annotation "Feature Type Name"` tepat di atas `defineFeature` | ✅ |
| 2 | Parameter `precondition` punya `annotation` + default di map akhir | ✅ |
| 3 | Semua `Id` unik; loop `id + ("nama" ~ idx)` | ✅ |
| 4 | Konsistensi satuan `vector`/`plane` | ✅ (setelah perbaikan 2.2) |
| 5 | `qSketchRegion(id, true)` hanya pada sketsa wilayah | ✅ (ring: outer+inner memang diharapkan) |
| 6 | Tidak ada enum/fungsi dari modul yang tidak di-import | ⚠️ **inilah penyebab error utama** — lihat 2.1 |
| 7 | Tidak ada fungsi yang diragukan | ⚠️ `plane(...)` 3-argumen masih `[VERIFIKASI]` |
| 8 | `opBoolean` menyebut `tools` & `targets` yang ada | ✅ (target = bodi LID yang dibuat eksplisit) |
| 9 | Tidak ada query kosong setelah penggabungan | ✅ (`lidBody` disimpan sebelum boolean) |

---

## 3. Temuan teknis yang WAJIB dibaca Claude (mengoreksi dok 09)

1. **`common.fs` bukan modul tipe dasar.**
   Bukti langsung dari Onshape (bukan dugaan):
   ```
   FeatureScript 3132;
   import(path : "onshape/std/common.fs", version : "3132.0");
   -> x No declaration found for type Length   (19:30, 19:44, 19:57, 30:29, 30:42, 30:55, 45:32 ...)
   ```
   Kesimpulan: header harus yang mengekspor `Length`/`Plane`/`Vector` — kandidat:
   `onshape/std/geometry.fs` (klasik) **atau** header **bawaan template Feature Studio** akun ini.
   **Belum terbukti** `geometry.fs` 3132.0 berhasil; Zidane belum menguji setelah perubahan.

2. **`operationType` di `opExtrude` adalah parameter SAH.** Dok 09 §2.3 menyatakan itu "milik fitur,
   bukan operasi" — keliru. `NewBodyOperationType.NEW` adalah cara standar membuat bodi baru dari
   extrude. Yang benar-benar berbahaya adalah **target boolean kosong** setelah penggabungan.
   `[VERIFIKASI]` bila Claude punya sumber lebih baru.

3. **Akun Zidane: Subscription = Student** (bukan Free) → dokumen **privat**.
   Catatan dok 09 §5 ("akun gratis = publik") **tidak berlaku** di akun ini.

4. **Jalur yang terbukti jalan hari ini = impor mesh**, bukan FeatureScript:
   `Insert → Import → hems-casing-EXACT.stl` → `Uploaded ✓ Translated ✓ Post-processing done ✓`,
   tetapi **62 part** + **"Parts with faults have been imported"**.
   Sebab: model asli tersusun dari puluhan primitif terpisah yang saling tumpang tindih →
   **bukan satu manifold**. Konsekuensi: bisa dilihat/diukur, **tidak** parametrik,
   **tidak** boleh langsung dicetak.

5. **`pio run -e esp32` gagal karena JARINGAN, bukan kode.** Unduhan framework Arduino-ESP32
   (~246 MB) terputus (`IncompleteRead`). Platform sudah dipin ke `espressif32@6.9.0`
   (default v8.0.0 meminta toolchain RISC-V + Xtensa > 5 GB). Kompilasi ESP32 **tetap terbukti**
   lewat Arduino CLI: `firmware/test/build_check_arduino_cli.ps1`.

---

## 4. Selisih geometri: dok 09 §4 vs model 3D asli

| Fitur | Dok 09 §4 | Model asli (`casing/index.html`) | Catatan |
|---|---|---|---|
| Boss PCB x4 | (-105,-39) (+1,-39) (+1,+39) (-52,5;+6) | (-53,-39) (53,-39) (53,39) (-0,5;6) | **konsisten** bila PCB digeser -52 di X (sesuai catatan dok 09). Perlu dipilih satu kerangka acuan |
| Lubang LED | X = -95,4 / -84,7 / **-74,0** | -95,4 / -84,7 / **-73,9** | beda 0,1 mm (pembulatan) |
| Gland kabel | dinding **kanan** (X=+W/2), Ø18,6, Y -5, Z ~ 14 | keluar dari **belakang** (X=0), Ø ~ 12 | **beda desain** -> perlu keputusan |
| Tombol & kisi buzzer | dinding **atas** (Y=+H/2) | **tidak ada** di model 3D | perlu ditambahkan |
| Radius luar R10 | wajib | **ada** (CR=10) di model asli | model asli benar; FeatureScript belum |
| Sekat | X=+12, + grommet Ø11 | X=+12, **tanpa** grommet | perlu ditambahkan |
| Panel depan | Z = d (49,6) | Z = +26 (dari pusat) | sama, beda titik nol |

---

## 5. Yang belum dikerjakan (dan alasannya)

| Item | Alasan |
|---|---|
| 5 berkas `onshape/*` wajib dok 09 | waktu terpakai untuk memperbaiki galat FeatureScript & membantu impor STL |
| Radius R10, grommet sekat, tombol + kisi buzzer di FeatureScript | menunggu FeatureScript bisa dijalankan lebih dulu |
| Skematik Proteus, `docker compose up`, uji MQTT | butuh Zidane (GUI / password) |
| Pembelian PZEM + stopkontak, pengukuran M1–M7 | butuh barang fisik |
| LSTM lanjutan | **DITUNDA** atas permintaan Zidane (30 Nov) |

---

## 6. Pertanyaan untuk Claude (mohon dijawab di sesi berikutnya)

1. **Header mana yang benar** untuk FeatureScript 3132 di akun ini: `geometry.fs`, atau header
   template Feature Studio? (kami punya bukti `common.fs` **gagal**).
2. Bila `geometry.fs` juga gagal: modul apa yang mengekspor `Length`, `Plane`, `isLength`,
   `LengthBoundSpec` pada versi 3132?
3. Untuk **rounded rect R10** di FeatureScript: lebih aman `skLineSegment` + `skArc`,
   atau extrude dulu lalu `opFillet` pada tepi vertikal? Sebutkan sintaks pastinya.
4. Mana yang lebih hemat waktu sampai akhir Desember: **terus memperbaiki FeatureScript**,
   atau **remodel manual** di Onshape memakai tabel geometri (dengan STL impor sebagai referensi)?
5. Base & lid: perlu `opBoolean(UNION)` terpisah, atau cukup satu extrude + `opSplitPart`?

---

## 7. Cara memverifikasi ulang semua klaim (5 menit)

```powershell
cd "D:\IoT Embedded"
powershell -ExecutionPolicy Bypass -File verify_all.ps1                 # harus 5/5 LULUS
powershell -ExecutionPolicy Bypass -File firmware\wokwi\bundle.ps1     # kompilasi sketch Wokwi
git --no-pager log --oneline                                           # 9f8a5fd, cd0c376
```

| Hal | Berkas bukti |
|---|---|
| Hasil tes & kompilasi firmware | `PROGRESS.md` bagian P1 |
| Metrik ML (bertanda "BUKAN HASIL NYATA") | `ml/out/metrics_ringkas.csv` |
| Flow Node-RED | `nodered/flows.json` (94 node) |
| Geometri acuan | `docs/casing-dimensions.md` + dok 09 §4 |
| Riwayat galat Onshape | dokumen ini §2.2 & §3 |

---

## 8. Prompt siap tempel untuk Claude

```
Kamu menerima serah-terima dari Cline. Baca berurutan:
1) docs/LAPORAN_CLINE_UNTUK_CLAUDE.md   <- laporan ini (status + temuan + pertanyaan)
2) docs/09_ONSHAPE_CASING_CLINE.md      <- tugas yang belum selesai (6 berkas di onshape/)
3) PROGRESS.md                          <- riwayat kerja + [VERIFIKASI]/[SEMENTARA] terbuka
4) docs/claude-rule/00..08              <- acuan proyek asli (v4.2)

Tugasmu sekarang:
(a) Jawab 5 pertanyaan di laporan bagian 6 (terutama header FeatureScript yang benar).
(b) Lengkapi 5 berkas yang belum ada di folder onshape/: parameters.md, KNOWN_RISKS.md,
    print-notes.md, CHANGELOG.md, HEMS-Casing_v2.fs (nama sesuai dok 09), dan pindahkan
    onshape-build-steps.md ke folder onshape/.
(c) Jaga kejujuran: tandai [VERIFIKASI] untuk apa pun yang tidak bisa diuji tanpa Onshape.
(d) Jangan mengubah angka yang sudah terbukti: 13 tes lulus, 77%/15%, 94 node, 271 KB Wokwi.
(e) Catat bahwa impor STL sudah berhasil (62 part, ada faults) sebagai jalur cadangan.
```

---

## 9. Fakta ringkas untuk Claude (kalau hanya perlu 30 detik)

| Pertanyaan | Jawaban |
|---|---|
| Firmware jalan? | Logika **lulus 13 tes**; kompilasi **berhasil**; **belum** diuji di perangkat |
| Infra jalan? | Kode **siap**, **belum pernah** `docker compose up` |
| Node-RED? | `flows.json` valid 94 node; **belum** terhubung broker |
| LSTM? | **Ditunda**; pipeline jalan di data sintetis (bukan hasil nyata) |
| Casing di Onshape? | **Mesh berhasil diimpor** (62 part, faults); FeatureScript **belum** jalan |
| Proteus? | Hanya netlist + rencana uji; skematik **belum** digambar (versi **Demonstration**) |
| Hardware? | **Belum ada** PZEM & stopkontak → semua ambang `[SEMENTARA]` |



