# ML — Pengenalan Perangkat (LSTM)

Acuan: `docs/claude-rule/07_LSTM_PENGENALAN_PERANGKAT.md`

> ⚠️ **Aturan kejujuran**
> - Ini **klasifikasi**, **bukan peramalan daya**.
> - Hasil dari data **sintetis** = **BUKAN HASIL NYATA**. Setiap keluaran diberi kolom `sumber`.
> - LSTM **tidak wajib** lebih baik dari baseline. Bila tidak, itu **temuan sah** dan harus dilaporkan apa adanya.
> - Model **tidak** berjalan di ESP32 (inferensi di laptop/server).

## Isi

| Berkas | Fungsi |
|---|---|
| `gen_sintetis.py` | generator data **sintetis** (kolom sama dengan ekspor `energy_log`) |
| `load_data.py` | loader CSV / MySQL + validasi kolom & session_id |
| `windowing.py` | fitur turunan (`S`, `Q`, `dP`) + pembentukan jendela (ukuran = parameter) |
| `split.py` | split **per sesi** + `assert_disjoint()` |
| `baseline.py` | baseline aturan ambang + Random Forest |
| `lstm.py` | LSTM kecil (PyTorch, CPU) |
| `evaluate.py` | akurasi, **macro-F1**, confusion matrix (PNG), CSV ringkas |
| `run_pipeline.py` | pipeline ujung-ke-ujung |
| `infer_mqtt.py` | inferensi sesi berjalan → publish `/device` |
| `tests/test_no_leak.py` | memastikan tidak ada kebocoran antar sesi |

## Instalasi

```powershell
cd ml
python -m venv .venv
.\.venv\Scripts\pip install -r requirements.txt
```

PyTorch (~200 MB, CPU) hanya dibutuhkan untuk bagian LSTM. **Bila tidak dipasang**,
`run_pipeline.py` otomatis melewati LSTM dan tetap menjalankan kedua baseline.

## Menjalankan

```powershell
# 1) tes anti-kebocoran (wajib lulus)
.\.venv\Scripts\python tests\test_no_leak.py

# 2) pipeline pada data sintetis
.\.venv\Scripts\python run_pipeline.py --sessions 40 --win 24 --stride 12 --seed 42

# 3) dengan data nyata hasil ekspor Node-RED
.\.venv\Scripts\python run_pipeline.py --csv ..\data\export.csv --win 24 --stride 12
```

Hasil di `ml/out/`:
- `metrics_ringkas.csv` (akumulasi semua run)
- `metrics_<model>_<sumber>.json`
- `confusion_<model>_<sumber>.png`

## Inferensi ke MQTT

```powershell
# model RandomForest (joblib)
.\.venv\Scripts\python infer_mqtt.py --host localhost --password "***" --model out/rf.joblib

# model LSTM (checkpoint .pt)
.\.venv\Scripts\python infer_mqtt.py --host localhost --password "***" --torch-model out/lstm_sintetis.pt
```

Syarat publish: `conf >= 0.6` (`[SEMENTARA]`). Bila jaringan putus, tidak ada publish →
OLED menampilkan "-".

## Catatan metodologis (untuk laporan)

- **Fitur**: `P, I, V, PF`, `S = V·I`, `Q ≈ √(S²−P²)`, `ΔP`. **Tanpa harmonisa** (PZEM tidak menyediakannya).
- **Split per sesi** — jendela dari satu sesi tidak boleh ada di train dan test (dijaga `tests/test_no_leak.py`).
- **Jendela**: beberapa menit pertama sesi, resolusi ±5 s; ukuran `--win` diputuskan dari data, bukan dikode tetap.
- **Risiko tertukar**: charger HP mendekati penuh vs lampu 5 W (daya mirip) → pembeda utama PF dan tren waktu.
- **Kipas multi-kecepatan**: satu kelas atau dipecah? Belum diputuskan → saat ini satu kelas.
- Konteks berbeda dari Lin et al. (2022): data rumah, 4 minggu, dengan harmonisa.
