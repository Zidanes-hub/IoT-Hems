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
# 1) tes logika murni (tanpa hardware, tanpa compiler host: pakai Docker)
powershell -File firmware/test/run_native_tests.ps1

# 2) build firmware ESP32
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
& $pio run -d firmware -e esp32

# 3) infrastruktur (butuh Docker Desktop)
cd infra; copy .env.example .env; docker compose up -d

# 4) pipeline ML (data sintetis)
python -m venv .venv; .\.venv\Scripts\pip install -r ml\requirements.txt
```

## Prinsip kerja

1. **Jujur soal klaim** — angka belum terukur = *target*, bukan fakta. Tidak ada "<0,5 W" atau ">95%" sebagai hasil.
2. **Fuse = proteksi primer**, firmware = sekunder. Relay OFF saat boot/reset/watchdog.
3. **Rahasia di `.env`** (lihat `.env.example`), tidak pernah masuk git.
4. Setiap sesi kerja memperbarui `PROGRESS.md`.
