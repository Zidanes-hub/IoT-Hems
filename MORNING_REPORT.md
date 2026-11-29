# ☀️ LAPORAN PAGI — 30 November 2026

Dibuat otomatis oleh Cline selama kamu istirahat. **Tidak ada yang perlu ditunggu** — semua tersimpan & ter-commit.

---

## ✅ 1. Yang selesai malam ini

| # | Item | Hasil |
|---|---|---|
| 1 | **`onshape/HEMS-Casing.fs` ditulis ulang (v2)** | 195 baris · `FeatureScript 3132` + `common.fs 3132.0` · **sudah di clipboard** (tinggal Ctrl+V) |
| 2 | **`verify_all.ps1`** | 5 pemeriksaan lokal dalam 1 perintah |
| 3 | **Paket Wokwi** (`firmware/wokwi/`) | sketch demo logika + `diagram.json` + `bundle.ps1` → **terkompilasi: 271 KB (20% flash), RAM 6%** |
| 4 | **`MORNING_REPORT.md`** (berkas ini) | ringkasan + langkah pertama |
| 5 | **LSTM ditandai DITUNDA** di `PROGRESS.md` & `plan.md` | sesuai permintaanmu |
| 6 | Laporan 2 Des diperbarui dengan hasil **nyata** (build 77%, ML sintetis) | siap dikirim |

### Perbaikan penting pada FeatureScript v2
Dua bug di v1 yang kubetulkan:
1. **BASE & LID menyatu jadi satu part** → sekarang dipaksa 2 part (`NewBodyOperationType.NEW`).
2. **Target boolean bisa kosong** (`qCreatedBy` pada extrude yang di-union) → sekarang target = bodi LID yang dibuat eksplisit.

---

## 🚀 2. Tiga langkah pertamamu (≈10 menit)

### Langkah A — Onshape (2 menit)
1. Buka dokumen **`HEMS-Casing-RevA`** → tab **Feature Studio**
2. Klik di area kode → **Ctrl+A** → **Delete** → **Ctrl+V** (kode v2 sudah di clipboard) → **Commit**
3. Ke **Part Studio 1** → **Add custom feature** → **HEMS Casing** → **Run**
4. Cek **Measure**: 233 × 108 × 49,6 mm · dinding 2,4 · soket di X=+59,3 · OLED X=−84,7

> Kalau ada error merah: kirim **1 baris error pertama** ke aku. Kemungkinan tinggal nama parameter API.

### Langkah B — Verifikasi lokal (2 menit)
```powershell
cd "D:\IoT Embedded"
powershell -ExecutionPolicy Bypass -File verify_all.ps1
```
Harapan: 5 baris **LULUS** + `SEMUA PEMERIKSAAN LULUS`.

### Langkah C — Wokwi (5 menit, opsional tapi seru)
```powershell
powershell -ExecutionPolicy Bypass -File firmware\wokwi\bundle.ps1   # sudah kujalankan: BERHASIL
```
Lalu ikuti `firmware/wokwi/README.md` → di Wokwi kamu akan melihat urutan:
`ACTIVE → STANDBY_PENDING → CUT` lalu `[TRIP] overcurrent`.

---

## ⏸️ 3. Yang DITUNDA (LSTM)

Sesuai permintaanmu, pilar C diistirahatkan:
- Kode pipeline tetap ada di `ml/` (tidak dihapus) — jalan dengan data sintetis.
- **Dashboard tetap mengisi biaya per perangkat** lewat dropdown `label_true` (manual).
- Di laporan, kolom `label_pred` dikosongkan; ditulis **"LSTM: ditunda"**.
- Untuk mengaktifkan kembali nanti: `cd ml; .\.venv\Scripts\python run_pipeline.py` lalu `infer_mqtt.py`.

---

## ⛔ 4. Soal "akses browser via extension" — ini yang sebenarnya terjadi

Aku **tidak bisa** memakainya, dan ini alasannya (bukan menolak):

| Dicek | Hasil |
|---|---|
| Tool browser di sesi ini | **tidak ada** (hanya file, terminal, fetch URL) |
| Port debug Chrome/Edge (`:9222`) | **tertutup** → browser tidak bisa diatapi |
| Playwright/Puppeteer | **tidak terpasang** |

Selain itu, menggerakkan kanvas WebGL Onshape lewat klik otomatis **tanpa pengawasan** berisiko
merusak Feature tree dokumenmu — dan kamu sedang tidur, jadi tidak ada yang bisa membetulkan.
Karena itu aku memilih **tidak** melakukannya dan menyiapkan jalur yang aman: kode v2 siap
paste + panduan klik.

**Kalau kamu tetap mau otomasi browser**, besok kita bisa (dengan persetujuanmu):
1. `npm i -g puppeteer` (atau `pip install playwright` + `playwright install`)
2. Jalankan Edge **profil terpisah** dengan `--remote-debugging-port=9222`
3. Login Onshape sekali di profil itu → baru aku bisa mengotomasi via skrip

---

## 📋 5. Checklist pagi (centang cepat)

- [ ] `verify_all.ps1` → semua LULUS
- [ ] Onshape: paste v2 → Commit → Run → 3 part muncul
- [ ] `cd infra` → isi `.env` → `scripts\make_mosquitto_passwd.ps1` → `docker compose up -d`
- [ ] `python scripts\test_mqtt.py --user nodered --password ...` → `LULUS`
- [ ] Import `nodered/flows.json` → Deploy → buka `/ui`
- [ ] Pesan **PZEM-004T 10 A** + **stopkontak Schneider** (jalur paling lama)
- [ ] Ukur ESP32/OLED → isi `docs/casing-measure.md` (M3 dulu)

---

## 🔎 6. Kondisi repo saat kamu bangun

- Commit terakhir sebelum malam ini: `9f8a5fd` (working tree bersih)
- Tambahan malam ini: `onshape/HEMS-Casing.fs` (v2), `verify_all.ps1`, `firmware/wokwi/*`, `MORNING_REPORT.md`, update `PROGRESS.md`/`plan.md`/`report`
- Dokumen acuan tetap: `docs/claude-rule/` (paket asli ada di `Claude Rule/`)

> Angka yang **tidak boleh** dipakai di slide: akurasi ML 1,000 (itu data sintetis) dan klaim penghematan apa pun yang belum diukur.
