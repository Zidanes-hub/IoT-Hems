# Smart Plug IoT HEMS — Anak Kos

Rancang bangun smart plug IoT berbasis **ESP32 + PZEM-004T → MQTT → Node-RED → MySQL**, dengan tiga pilar:
**sadar biaya (kWh → Rp)**, **standby cut-off**, dan **pengenalan perangkat (LSTM)**.

- **Pemilik:** Zidane Surya Nugraha (607022400036)
- **Rekan:** Doni Rizky Alberto Purba (607022400081) — D3TK-48-GAB 01
- **Mata kuliah:** Internet of Things & Sistem Tertanam (Embedded)

> ⚠️ **Keselamatan AC:** baca `Claude Rule/02_KESELAMATAN_AC.md` sebelum menyentuh sisi 220 V.
> Aturan itu **batas**, bukan saran. Uji 220 V dilakukan sendirian → aturan diperketat.

## Struktur

```
docs/       panduan (paket Claude Rule disalin ke docs/claude-rule/)
firmware/   PlatformIO: ESP32 (Arduino) + logika murni + tes Unity (env native)
infra/      docker-compose: Mosquitto (auth+ACL), Node-RED (login), MySQL (internal)
nodered/    flows.json + data uji
ml/         pipeline LSTM (data sintetis dulu)
proteus/    netlist, rencana uji, catatan (Cline tidak bisa membuka Proteus)
report/     laporan progres mingguan
PROGRESS.md status pekerjaan, asumsi, [VERIFIKASI], [SEMENTARA]
```

## Cepat mulai

```powershell
# 0) cek semua sekaligus (5 pemeriksaan, tanpa hardware)
powershell -ExecutionPolicy Bypass -File verify_all.ps1

# 1) tes logika murni (tanpa hardware, tanpa compiler host: pakai Docker)
powershell -ExecutionPolicy Bypass -File firmware/test/run_native_tests.ps1

# 2) build firmware ESP32 (Arduino CLI - cepat, tanpa unduh framework)
powershell -ExecutionPolicy Bypass -File firmware/test/build_check_arduino_cli.ps1

# 2b) build via PlatformIO (butuh unduhan framework ~246 MB)
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
& $pio run -d firmware -e esp32

# 3) simulasi logika di Wokwi (online, tanpa hardware)
powershell -ExecutionPolicy Bypass -File firmware/wokwi/bundle.ps1
#    lalu ikuti firmware/wokwi/README.md

# 4) infrastruktur (butuh Docker Desktop + file .env)
cd infra; copy .env.example .env; docker compose up -d

# 5) pipeline ML (data sintetis)
python -m venv ml/.venv; ml\.venv\Scripts\pip install -r ml\requirements.txt
ml\.venv\Scripts\python ml\run_pipeline.py
```

## Status singkat

| Bagian | Status |
|---|---|
| Firmware v3 | ✅ 13 tes lulus · build ESP32 77% flash / 15% RAM |
| Infra (Mosquitto/MySQL/Node-RED) | ✅ siap · ⏳ belum `docker compose up` |
| Node-RED | ✅ 94 node / 8 tab · ⏳ belum diuji ke broker |
| ML (LSTM) | ⏸️ **DITUNDA** · pipeline jalan di data sintetis |
| Proteus | ⏳ netlist siap · skematik belum digambar |
| Onshape casing | ⏳ FeatureScript v2 siap paste (`onshape/HEMS-Casing.fs`) |

> Status terbaru & langkah berikutnya: **`MORNING_REPORT.md`** · riwayat kerja: **`PROGRESS.md`**.

## Prinsip kerja

1. **Jujur soal klaim** — angka belum terukur = *target*, bukan fakta. Tidak ada "<0,5 W" atau ">95%" sebagai hasil.
2. **Fuse = proteksi primer**, firmware = sekunder. Relay OFF saat boot/reset/watchdog.
3. **Rahasia di `.env`** (lihat `.env.example`), tidak pernah masuk git.
4. Setiap sesi kerja memperbarui `PROGRESS.md`.
